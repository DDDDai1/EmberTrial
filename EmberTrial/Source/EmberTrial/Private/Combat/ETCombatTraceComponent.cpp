#include "Combat/ETCombatTraceComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshSocket.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/RootMotionSource.h"
#include "Kismet/GameplayStatics.h"
#include "Movement/ETGroundBurst.h"

DEFINE_LOG_CATEGORY_STATIC(LogETCombatTrace, Log, All);

// ---- 组件生命周期与采样顺序 ----

UETCombatTraceComponent::UETCombatTraceComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bStartWithTickEnabled = false;
    PrimaryComponentTick.bTickEvenWhenPaused = false;
    // 只在窗口内启用；同时依赖SourceMesh，避免用到上帧骨骼姿势。
    PrimaryComponentTick.TickGroup = TG_PostPhysics;
    bAutoActivate = true;
}

void UETCombatTraceComponent::BeginPlay()
{
    Super::BeginPlay();
    if (ACharacter* Character = Cast<ACharacter>(GetOwner()))
    {
        SourceMesh = Character->GetMesh();
        if (SourceMesh.IsValid())
        {
            AddTickPrerequisiteComponent(SourceMesh.Get());
        }
    }
    SetComponentTickEnabled(false);
}

// ---- 准入与准确Montage实例身份 ----

bool UETCombatTraceComponent::CanStartAttack() const
{
    const USkeletalMeshComponent* Mesh = SourceMesh.Get();
    if (!IsActive() || !IsValid(GetOwner()) || !IsValid(Mesh) || ActiveSerial != 0 ||
        Mesh->GetBoneIndex(TraceBoneName) == INDEX_NONE ||
        !FMath::IsFinite(MaxSampleTravel) || MaxSampleTravel < 1.0f)
    {
        return false;
    }
    if (BladeComponentName.IsNone())
    {
        return !TraceLocalOffset.ContainsNaN() && FMath::IsFinite(TraceRadius) && TraceRadius >= 1.0f;
    }
    FVector Start, Tip;
    return ReadBlade(FindBlade(), Start, Tip);
}

UStaticMeshComponent* UETCombatTraceComponent::FindBlade() const
{
    if (!BladeComponentName.IsNone())
    {
        TInlineComponentArray<UStaticMeshComponent*> Components(GetOwner());
        for (UStaticMeshComponent* Component : Components)
        {
            if (IsValid(Component) && Component->GetFName() == BladeComponentName)
            {
                return Component;
            }
        }
    }
    return nullptr;
}

bool UETCombatTraceComponent::ReadBlade(const UStaticMeshComponent* Blade, FVector& Start, FVector& Tip) const
{
    const USkeletalMeshComponent* Mesh = SourceMesh.Get();
    if (!IsValid(Mesh) || !Mesh->IsRegistered() || Mesh->GetBoneIndex(TraceBoneName) == INDEX_NONE ||
        !IsValid(Blade) || !Blade->IsRegistered() || Blade->GetAttachParent() != Mesh ||
        Blade->GetAttachSocketName() != TraceBoneName || !IsValid(Blade->GetStaticMesh()) ||
        Blade->IsUsingAbsoluteLocation() || Blade->IsUsingAbsoluteRotation() || Blade->IsUsingAbsoluteScale() ||
        !FMath::IsFinite(BladeTraceRadius) || BladeTraceRadius < 1.0f)
    {
        return false;
    }
    static const FName StartSocket(TEXT("ET_EdgeStart"));
    static const FName TipSocket(TEXT("ET_EdgeTip"));
    const UStaticMeshSocket* A = Blade->GetSocketByName(StartSocket);
    const UStaticMeshSocket* B = Blade->GetSocketByName(TipSocket);
    if (!IsValid(A) || !IsValid(B))
    {
        return false;
    }

    // 手骨已在本帧更新。直接组合相对变换，避免子组件的缓存姿势滞后一帧。
    const FTransform Pose = Blade->GetRelativeTransform() * Mesh->GetSocketTransform(TraceBoneName);
    Start = Pose.TransformPosition(A->RelativeLocation);
    Tip = Pose.TransformPosition(B->RelativeLocation);
    return !Start.ContainsNaN() && !Tip.ContainsNaN() && !Start.Equals(Tip, KINDA_SMALL_NUMBER);
}

bool UETCombatTraceComponent::IsExpectedMontageActive() const
{
    const USkeletalMeshComponent* Mesh = SourceMesh.Get();
    const UAnimInstance* Anim = IsValid(Mesh) ? Mesh->GetAnimInstance() : nullptr;
    const FAnimMontageInstance* Instance =
        IsValid(Anim) && ExpectedMontage.IsValid()
            ? Anim->GetActiveInstanceForMontage(ExpectedMontage.Get())
            : nullptr;
    return Instance && Instance->GetInstanceID() == ActiveMontageInstanceID;
}

// ---- 每次登记与Notify窗口；去重集合跨本次所有窗口保持 ----

uint32 UETCombatTraceComponent::BeginAttack(UAnimMontage* Montage, int32 MontageInstanceID)
{
    if (!CanStartAttack() || !IsValid(Montage) || MontageInstanceID == INDEX_NONE)
    {
        return 0;
    }
    ExpectedMontage = Montage;
    ActiveMontageInstanceID = MontageInstanceID;
    if (!IsExpectedMontageActive())
    {
        ExpectedMontage.Reset();
        ActiveMontageInstanceID = INDEX_NONE;
        return 0;
    }
    ++SerialCounter;
    if (SerialCounter == 0)
    {
        ++SerialCounter;
    }
    ActiveSerial = SerialCounter;
    ActiveBlade = FindBlade();
    ActiveBladeAsset = ActiveBlade.IsValid() ? ActiveBlade->GetStaticMesh().Get() : nullptr;
    SeenTargets.Reset();
    WindowCount = 0;
    SweepCount = 0;
    bBlockedByWorld = false;
    bHasPreviousPoint = false;
    bWindowOpen = false;
    ActiveWindow.Reset();
    SetComponentTickEnabled(false);
    UE_LOG(LogETCombatTrace, Display, TEXT("[M1-04B1] Arm Owner=%s Serial=%u MontageID=%d Source=%s"),
           *GetNameSafe(GetOwner()), ActiveSerial, ActiveMontageInstanceID,
           ActiveBlade.IsValid() ? *ActiveBlade->GetName() : *TraceBoneName.ToString());
    return ActiveSerial;
}

void UETCombatTraceComponent::SetAttackWindow(USkeletalMeshComponent* Mesh,
                                              UAnimSequenceBase* Animation, int32 MontageInstanceID,
                                              UAnimNotifyState* WindowToken, bool bOpen,
                                              const FETAttackSector* Sector, const FETAttackCharge* Charge)
{
    if (ActiveSerial == 0 || Mesh != SourceMesh.Get() || Animation != ExpectedMontage.Get() ||
        MontageInstanceID != ActiveMontageInstanceID || !IsValid(WindowToken))
    {
        return;
    }
    if (!bOpen)
    {
        if (bWindowOpen && ActiveWindow.Get() == WindowToken)
        {
            CloseWindow(TEXT("NotifyEnd"));
        }
        return;
    }
    if (!IsActive() || bBlockedByWorld || !IsExpectedMontageActive())
    {
        return;
    }
    if (bWindowOpen)
    {
        UE_LOG(LogETCombatTrace, Warning,
               TEXT("[M1-04B1] Overlapping window ignored Owner=%s Serial=%u"),
               *GetNameSafe(GetOwner()), ActiveSerial);
        return;
    }
    if (Sector && !Sector->IsValid())
    {
        UE_LOG(LogETCombatTrace, Warning, TEXT("Invalid sector window Owner=%s Serial=%u"),
               *GetNameSafe(GetOwner()), ActiveSerial);
        return;
    }
    if (Charge && !StartCharge(*Charge))
    {
        UE_LOG(LogETCombatTrace, Display, TEXT("Charge window rejected Owner=%s Serial=%u"),
               *GetNameSafe(GetOwner()), ActiveSerial);
        return;
    }
    ActiveWindow = WindowToken;
    if (Sector)
    {
        ActiveSector = *Sector;
    }
    bWindowOpen = true;
    bHasPreviousPoint = false;
    ++WindowCount;
    SetComponentTickEnabled(true);
    UE_LOG(LogETCombatTrace, Display,
           TEXT("[M1-04B1] WindowOpen Owner=%s Serial=%u MontageID=%d Window=%d"),
           *GetNameSafe(GetOwner()), ActiveSerial, ActiveMontageInstanceID, WindowCount);
}

void UETCombatTraceComponent::CloseWindow(const TCHAR* Reason)
{
    StopCharge(Reason);
    if (bWindowOpen)
    {
        UE_LOG(LogETCombatTrace, Display,
               TEXT("[M1-04B1] WindowClose Owner=%s Serial=%u Reason=%s"), *GetNameSafe(GetOwner()),
               ActiveSerial, Reason);
    }
    bWindowOpen = false;
    bHasPreviousPoint = false;
    ActiveWindow.Reset();
    ActiveSector.Reset();
    SetComponentTickEnabled(false);
}

void UETCombatTraceComponent::BlockAttack(const FHitResult& Hit, const TCHAR* Reason)
{
    bBlockedByWorld = true;
    UE_LOG(LogETCombatTrace, Display,
           TEXT("[M1-04B1] Blocked Owner=%s Serial=%u Actor=%s Reason=%s"),
           *GetNameSafe(GetOwner()), ActiveSerial, *GetNameSafe(Hit.GetActor()), Reason);
#if ENABLE_DRAW_DEBUG
    if (bDrawDebug)
    {
        DrawDebugSphere(GetWorld(), Hit.ImpactPoint, 8.0f, 8, FColor::Red, false, 0.35f);
    }
#endif
    CloseWindow(Reason);
}

// ---- 在动画窗口内按类型采样，未指定道具的角色沿用原单点轨迹 ----

void UETCombatTraceComponent::TickComponent(float DeltaTime, ELevelTick TickType,
                                            FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    if (!bWindowOpen || ActiveSerial == 0 || UGameplayStatics::IsGamePaused(this))
    {
        return;
    }
    UWorld* World = GetWorld();
    USkeletalMeshComponent* Mesh = SourceMesh.Get();
    if (!IsValid(World) || !IsValid(Mesh) || !IsValid(GetOwner()) || !IsExpectedMontageActive())
    {
        CloseWindow(TEXT("SourceLost"));
        return;
    }
    if (ActiveSector.IsSet())
    {
        SampleSector(*World);
        return;
    }
    if (ChargeSource.IsValid())
    {
        SampleCharge(*World);
        return;
    }
    if (Mesh->GetBoneIndex(TraceBoneName) == INDEX_NONE)
    {
        CloseWindow(TEXT("SourceLost"));
        return;
    }
    if (!BladeComponentName.IsNone())
    {
        SampleBlade(*World);
        return;
    }

    const FVector Point =
        Mesh->GetSocketTransform(TraceBoneName, RTS_World).TransformPosition(TraceLocalOffset);
    if (Point.ContainsNaN())
    {
        CloseWindow(TEXT("InvalidPoint"));
        return;
    }
    if (bHasPreviousPoint &&
        FVector::DistSquared(PreviousPoint, Point) > FMath::Square(MaxSampleTravel))
    {
        CloseWindow(TEXT("SampleJump"));
        return;
    }

    FCollisionQueryParams Params(SCENE_QUERY_STAT(ETAttackTrace), false, GetOwner());
    Params.bFindInitialOverlaps = true;
    FHitResult OcclusionHit;
    if (World->LineTraceSingleByChannel(OcclusionHit, GetOwner()->GetActorLocation(), Point,
                                        ECC_Visibility, Params))
    {
        BlockAttack(OcclusionHit, TEXT("BodyToHandBlocked"));
        return;
    }

    const FVector Start = bHasPreviousPoint ? PreviousPoint : Point;
    PreviousPoint = Point;
    bHasPreviousPoint = true;
    TArray<FHitResult> Hits;
    // 返回false也可能含Overlap候选，始终遍历OutHits。
    World->SweepMultiByChannel(Hits, Start, Point, FQuat::Identity, ECC_Visibility,
                               FCollisionShape::MakeSphere(TraceRadius), Params);
    ++SweepCount;
#if ENABLE_DRAW_DEBUG
    if (bDrawDebug)
    {
        DrawDebugLine(World, Start, Point, FColor::Yellow, false, 0.12f, 0, 1.0f);
        DrawDebugSphere(World, Start, TraceRadius, 12, FColor::Yellow, false, 0.12f);
        DrawDebugSphere(World, Point, TraceRadius, 12, FColor::Yellow, false, 0.12f);
    }
#endif

    ProcessHitResults(Hits);
}

void UETCombatTraceComponent::SampleBlade(const UWorld& World)
{
    UStaticMeshComponent* Blade = ActiveBlade.Get();
    FVector Start, Tip;
    if (!ReadBlade(Blade, Start, Tip) || Blade->GetStaticMesh() != ActiveBladeAsset.Get())
    {
        CloseWindow(TEXT("BladeLost"));
        return;
    }

    const FVector Body = GetOwner()->GetActorLocation();
    if (!bHasPreviousPoint)
    {
        // 开窗首帧覆盖整条可见线段，不从上一段或预备姿势起扫。
        PreviousPoint = Start;
        PreviousTip = Tip;
        PreviousBody = Body;
        bHasPreviousPoint = true;
    }
    else if (FVector::DistSquared(PreviousPoint, Start) > FMath::Square(MaxSampleTravel) ||
             FVector::DistSquared(PreviousTip, Tip) > FMath::Square(MaxSampleTravel) ||
             FVector::DistSquared(PreviousBody, Body) > FMath::Square(MaxSampleTravel))
    {
        CloseWindow(TEXT("SampleJump"));
        return;
    }

    // 按两帧的方向做球面插值。直接插值两端会在大转角时缩短中间帧，漏掉外沿。
    const FVector OldEdge = PreviousTip - PreviousPoint;
    const FVector NewEdge = Tip - Start;
    const double OldLength = OldEdge.Size();
    const double NewLength = NewEdge.Size();
    const FQuat Rotation = FQuat::FindBetweenNormals(OldEdge / OldLength, NewEdge / NewLength);
    const double Travel = FVector::Distance(PreviousPoint, Start) +
        FMath::Max(OldLength, NewLength) * Rotation.GetAngle() + FMath::Abs(NewLength - OldLength);
    constexpr int32 MaxSteps = 96;
    if (!FMath::IsFinite(Travel) || Travel > MaxSteps * BladeTraceRadius)
    {
        CloseWindow(TEXT("SampleJump"));
        return;
    }
    const int32 Steps = FMath::Max(1, FMath::CeilToInt(Travel / BladeTraceRadius));
    const uint32 Serial = ActiveSerial;
    const TWeakObjectPtr<UAnimNotifyState> Token = ActiveWindow;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(ETBladeSweep), false, GetOwner());
    Params.bFindInitialOverlaps = true;
    const FCollisionShape Shape = FCollisionShape::MakeSphere(BladeTraceRadius);
    TArray<FHitResult> Hits;
    for (int32 Step = 1; Step <= Steps; ++Step)
    {
        const double Alpha = static_cast<double>(Step) / Steps;
        const FVector A = FMath::Lerp(PreviousPoint, Start, Alpha);
        const FVector B = Step == Steps ? Tip : A +
            FQuat::Slerp(FQuat::Identity, Rotation, Alpha).RotateVector(OldEdge / OldLength) *
            FMath::Lerp(OldLength, NewLength, Alpha);
        FHitResult Blocker;
        if (World.LineTraceSingleByChannel(Blocker, FMath::Lerp(PreviousBody, Body, Alpha), A,
                                           ECC_Visibility, Params))
        {
            BlockAttack(Blocker, TEXT("BodyToBladeBlocked"));
            return;
        }

        // 每段从近端到远端查询，物体阻挡后立即终止，不能在掩体后方再起一条独立射线。
        Hits.Reset();
        World.SweepMultiByChannel(Hits, A, B, FQuat::Identity, ECC_Visibility, Shape, Params);
        ++SweepCount;
#if ENABLE_DRAW_DEBUG
        if (bDrawDebug)
        {
            DrawDebugLine(&World, A, B, Step == Steps ? FColor::Cyan : FColor::Yellow, false, .12f, 0, 1.f);
            if (Step == Steps)
            {
                DrawDebugCapsule(&World, (A + B) * .5, FVector::Distance(A, B) * .5 + BladeTraceRadius,
                                 BladeTraceRadius, FQuat::FindBetweenNormals(FVector::UpVector, (B - A).GetSafeNormal()),
                                 FColor::Cyan, false, .12f);
            }
        }
#endif
        ProcessHitResults(Hits, Blade);
        if (ActiveSerial != Serial || !bWindowOpen || ActiveWindow != Token || !IsValid(GetOwner()))
        {
            return;
        }
    }
    PreviousPoint = Start;
    PreviousTip = Tip;
    PreviousBody = Body;
}

void UETCombatTraceComponent::SampleSector(const UWorld& World)
{
    const uint32 SampleSerial = ActiveSerial;
    const TWeakObjectPtr<UAnimNotifyState> SampleWindow = ActiveWindow;
    const FETAttackSector Sector = ActiveSector.GetValue();
    TArray<FHitResult> Hits;
    ETAttackSector::GatherHits(World, *GetOwner(), Sector, Hits);
    ++SweepCount;
    UE_LOG(LogETCombatTrace, Display,
           TEXT("Sector sample Owner=%s Serial=%u Range=%.1f HalfAngle=%.1f Height=%.1f Candidates=%d FullCircle=%d"),
           *GetNameSafe(GetOwner()), SampleSerial, Sector.Range, Sector.HalfAngle,
           Sector.HeightTolerance, Hits.Num(), Sector.bFullCircle ? 1 : 0);
    ProcessHitResults(Hits);
    // Damage may have closed the window or cancelled this attack while dispatching candidates.
    if (ActiveSerial == SampleSerial && bWindowOpen && ActiveWindow == SampleWindow)
    {
        CloseWindow(TEXT("SectorSampled"));
    }
}

bool FETAttackCharge::IsValid() const
{
    return ETGroundBurst::IsConfigurationValid(TravelDistance, TravelDuration) &&
           FMath::IsFinite(ContactRadius) && ContactRadius >= 1.0f &&
           FMath::IsFinite(ContactLead) && ContactLead >= 0.0f;
}

bool UETCombatTraceComponent::StartCharge(const FETAttackCharge& Charge)
{
    const ACharacter* Character = Cast<ACharacter>(GetOwner());
    UCharacterMovementComponent* Move = IsValid(Character) ? Character->GetCharacterMovement() : nullptr;
    if (!IsValid(Move) || !Character->HasAuthority() || UGameplayStatics::IsGamePaused(Character) ||
        !Charge.IsValid())
    {
        return false;
    }

    const FVector Direction = Character->GetActorForwardVector().GetSafeNormal2D();
    ChargeSource = ETGroundBurst::Start(*Move, FName(TEXT("ETAttackCharge")), Direction,
                                        Charge.TravelDistance, Charge.TravelDuration);
    if (!ChargeSource.IsValid())
    {
        return false;
    }

    ActiveCharge = Charge;
    ChargeDirection = Direction;
    ChargeOrigin = Character->GetActorLocation();
    ChargePreviousPoint = ChargeOrigin;
    UE_LOG(LogETCombatTrace, Display,
           TEXT("Charge begin Owner=%s Serial=%u Distance=%.1f Duration=%.3f Direction=%s"),
           *GetNameSafe(Character), ActiveSerial, Charge.TravelDistance, Charge.TravelDuration,
           *Direction.ToCompactString());
    return true;
}

void UETCombatTraceComponent::SampleCharge(const UWorld& World)
{
    const ACharacter* Character = Cast<ACharacter>(GetOwner());
    UCharacterMovementComponent* Move = IsValid(Character) ? Character->GetCharacterMovement() : nullptr;
    const bool bFinished = ChargeSource->Status.HasFlag(ERootMotionSourceStatusFlags::Finished);
    if (!IsValid(Move) || !Move->IsMovingOnGround() ||
        (!bFinished && (ChargeSource->Status.HasFlag(ERootMotionSourceStatusFlags::MarkedForRemoval) ||
                        Move->GetRootMotionSourceByID(ChargeSource->LocalID) != ChargeSource)))
    {
        CloseWindow(TEXT("ChargeMovementLost"));
        return;
    }

    const uint32 SampleSerial = ActiveSerial;
    const FVector Origin = Character->GetActorLocation();
    FCollisionQueryParams Params(SCENE_QUERY_STAT(ETAttackCharge), false, Character);
    Params.bFindInitialOverlaps = true;
    TArray<FHitResult> Hits;
    World.SweepMultiByChannel(Hits, ChargePreviousPoint, Origin + ChargeDirection * ActiveCharge.ContactLead,
                              FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(ActiveCharge.ContactRadius),
                              Params);
    ChargePreviousPoint = Origin;
    ++SweepCount;
    ProcessHitResults(Hits);

    // A synchronous hit callback can already have cancelled and cleared our movement source.
    if (bFinished && ActiveSerial == SampleSerial && bWindowOpen && ChargeSource.IsValid())
    {
        CloseWindow(TEXT("ChargeCompleted"));
    }
}

void UETCombatTraceComponent::StopCharge(const TCHAR* Reason)
{
    if (!ChargeSource.IsValid())
    {
        return;
    }

    const ACharacter* Character = Cast<ACharacter>(GetOwner());
    UCharacterMovementComponent* Move = IsValid(Character) ? Character->GetCharacterMovement() : nullptr;
    if (IsValid(Move))
    {
        ETGroundBurst::Release(*Move, ChargeSource);
    }
    const double Travel = IsValid(Character) ? FVector::Dist2D(ChargeOrigin, Character->GetActorLocation()) : 0.0;
    ChargeSource.Reset();
    UE_LOG(LogETCombatTrace, Display, TEXT("Charge end Owner=%s Serial=%u Reason=%s Travel2D=%.1f"),
           *GetNameSafe(Character), ActiveSerial, Reason, Travel);
}

// 保留碰撞返回顺序，按本次攻击去重。伤害由订阅方处理。
void UETCombatTraceComponent::ProcessHitResults(const TArray<FHitResult>& Hits, const UStaticMeshComponent* Blade)
{
    const uint32 SampleSerial = ActiveSerial;
    const TWeakObjectPtr<UAnimNotifyState> SampleWindow = ActiveWindow;
    // UE 同 Time 将触碰排在阻挡之前。双点轨迹只允许严格早于墙体的候选，含起点重叠。
    const FHitResult* Wall = Blade ? Hits.FindByPredicate([](const FHitResult& Hit)
    {
        return Hit.bBlockingHit && !Cast<APawn>(Hit.GetActor());
    }) : nullptr;
    for (const FHitResult& Hit : Hits)
    {
        if (Wall && Hit.Time >= Wall->Time)
        {
            BlockAttack(*Wall, TEXT("SweepBlocked"));
            return;
        }
        APawn* Target = Cast<APawn>(Hit.GetActor());
        if (IsValid(Target) && Target != GetOwner())
        {
            const TWeakObjectPtr<APawn> Key(Target);
            if (!SeenTargets.Contains(Key))
            {
                SeenTargets.Add(Key);
#if ENABLE_DRAW_DEBUG
                if (bDrawDebug)
                {
                    DrawDebugPoint(GetWorld(), Hit.ImpactPoint, 14.f, FColor::Green, false, .35f);
                }
#endif
                UE_LOG(LogETCombatTrace, Display,
                       TEXT("[M1-04B1] Candidate Owner=%s Serial=%u Target=%s"),
                       *GetNameSafe(GetOwner()), SampleSerial, *GetNameSafe(Target));
                OnTraceHit.Broadcast(SampleSerial, Hit);
                // 真实伤害回调可能同步取消当前攻击、开启新Serial或销毁身体。
                if (ActiveSerial != SampleSerial || !bWindowOpen || ActiveWindow != SampleWindow ||
                    !IsValid(GetOwner()))
                {
                    return;
                }
                // 同一批命中之间也可能卸下或销毁道具，不能等到下一次扫掠才检查。
                if (Blade)
                {
                    FVector Start, Tip;
                    if (ActiveBlade.Get() != Blade || !ReadBlade(Blade, Start, Tip) ||
                        Blade->GetStaticMesh() != ActiveBladeAsset.Get())
                    {
                        CloseWindow(TEXT("BladeLost"));
                        return;
                    }
                }
            }
        }
        if (Hit.bBlockingHit)
        {
            BlockAttack(Hit, TEXT("SweepBlocked"));
            return;
        }
    }
}

// ---- 撤销与EndPlay；关闭窗口是幂等的停Tick兜底 ----

void UETCombatTraceComponent::Deactivate()
{
    CancelActiveAttack();
    Super::Deactivate();
}

void UETCombatTraceComponent::CancelActiveAttack()
{
    EndAttack(ActiveSerial);
    // EndAttack拒绝0 / 旧Serial；无有效登记时也确保窗口关闭、Tick停止。
    CloseWindow(TEXT("OwnerCancelled"));
}

void UETCombatTraceComponent::EndAttack(uint32 Serial)
{
    if (Serial == 0 || Serial != ActiveSerial)
    {
        return;
    }
    CloseWindow(TEXT("AttackEnd"));
    UE_LOG(
        LogETCombatTrace, Display,
        TEXT(
            "[M1-04B1] Disarm Owner=%s Serial=%u Windows=%d Sweeps=%d Unique=%d Blocked=%d Tick=0"),
        *GetNameSafe(GetOwner()), ActiveSerial, WindowCount, SweepCount, SeenTargets.Num(),
        bBlockedByWorld ? 1 : 0);
    ActiveSerial = 0;
    ActiveMontageInstanceID = INDEX_NONE;
    ExpectedMontage.Reset();
    ActiveBlade.Reset();
    ActiveBladeAsset.Reset();
    SeenTargets.Reset();
}

void UETCombatTraceComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    EndAttack(ActiveSerial);
    OnTraceHit.Clear();
    SetComponentTickEnabled(false);
    if (SourceMesh.IsValid())
    {
        RemoveTickPrerequisiteComponent(SourceMesh.Get());
    }
    SourceMesh.Reset();
    Super::EndPlay(EndPlayReason);
}
