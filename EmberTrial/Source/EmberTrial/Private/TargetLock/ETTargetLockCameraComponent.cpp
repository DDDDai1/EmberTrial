#include "TargetLock/ETTargetLockCameraComponent.h"
#include "TargetLock/ETTargetLockComponent.h"
#include "AI/ETAIController.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Characters/EmberTrialCharacter.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"

UETTargetLockCameraComponent::UETTargetLockCameraComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    bAutoActivate = true;
}

// ---- 只观察换身体，不复制锁定目标；退出先归还旧臂，再解除观察 ----
void UETTargetLockCameraComponent::BeginPlay()
{
    Super::BeginPlay();
    if (APlayerController* PC = Cast<APlayerController>(GetOwner()))
    {
        PC->OnPossessedPawnChanged.AddUniqueDynamic(this, &ThisClass::HandlePossessedPawnChanged);
    }
}

void UETTargetLockCameraComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    bEndingPlay = true;
    RestoreShoulderOffset();
    if (APlayerController* PC = Cast<APlayerController>(GetOwner()))
    {
        PC->OnPossessedPawnChanged.RemoveDynamic(this, &ThisClass::HandlePossessedPawnChanged);
    }
    Super::EndPlay(EndPlayReason);
}

void UETTargetLockCameraComponent::Deactivate()
{
    Super::Deactivate();
    RestoreShoulderOffset();
}

void UETTargetLockCameraComponent::HandlePossessedPawnChanged(APawn* PreviousPawn,
                                                              APawn* CurrentPawn)
{
    (void)PreviousPawn;
    (void)CurrentPawn;
    RestoreShoulderOffset();
}

bool UETTargetLockCameraComponent::HasValidSettings() const
{
    return FMath::IsFinite(FollowSpeed) && FollowSpeed >= .1f && FollowSpeed <= 30.0f &&
           FMath::IsFinite(MinPitch) && FMath::IsFinite(MaxPitch) && MinPitch >= -80.0f &&
           MaxPitch <= 80.0f && MinPitch < MaxPitch && FMath::IsFinite(PitchOffset) &&
           FMath::Abs(PitchOffset) <= 30.0f && FMath::IsFinite(YawOffset) &&
           FMath::Abs(YawOffset) <= 35.0f && FMath::IsFinite(MaxShoulderYaw) &&
           MaxShoulderYaw >= 0.0f && MaxShoulderYaw <= 30.0f && !ShoulderOffset.ContainsNaN() &&
           ShoulderOffset.GetAbsMax() <= 150.0 && FMath::IsFinite(TargetFocusHeight) &&
           TargetFocusHeight >= 0.0f && TargetFocusHeight <= 100.0f;
}

// 把施法者投影到玩家所在的深度，按头肩轮廓（厘米）判断，无需读取屏幕或依赖分辨率。
int32 UETTargetLockCameraComponent::ChooseCastingSide(const FVector& Player, const FVector& Caster,
                                                      int32 Previous)
{
    if (Player.X <= 0. || Caster.X < Player.X + 180. || Caster.X > Player.X + 1100.) return 0;
    const FVector Offset = Caster * (Player.X / Caster.X) - Player;
    // 迟滞只适用于同侧。跨越中线后强留原肩位，远处目标会被玩家再次遮住。
    const bool bKeepSide = Previous && Previous * Offset.Y >= -16.;
    const double Clearance = bKeepSide ? 18. : 0.;
    if (FMath::Abs(Offset.Y) > 42. + Clearance || FMath::Abs(Offset.Z) > 72. + Clearance) return 0;
    // 以右肩为主。目标已露出左半身时从另一侧让位，避免把前兆重新挡住。
    return bKeepSide ? Previous : (Offset.Y < -8. ? -1 : 1);
}

int32 UETTargetLockCameraComponent::FindCoveredCaster(const AEmberTrialCharacter& Player,
                                                      const USpringArmComponent& Boom,
                                                      const FRotator& View) const
{
    if (FreeCastOffset.ContainsNaN() || FreeCastOffset.GetAbsMax() > 150. || FreeCastOffset.Y <= 0.)
        return 0;
    // 始终按未偏移的视线判断，避免镜头刚让开就又回到身后。
    const FVector Base = ShoulderBoom.Get() == &Boom ? SavedSocketOffset : Boom.SocketOffset;
    const FVector Eye = Boom.GetComponentLocation() + Boom.TargetOffset +
        View.RotateVector(Base - FVector::ForwardVector * Boom.TargetArmLength);
    const FVector Focus = Player.GetActorLocation() + FVector::UpVector * TargetFocusHeight;
    const FVector PlayerView = View.UnrotateVector(Focus - Eye);
    const UWorld* World = Player.GetWorld();
    for (auto It = World->GetControllerIterator(); It; ++It)
    {
        const auto* AI = Cast<AETAIController>(It->Get());
        if (!IsValid(AI) || AI->GetSensedPlayer() != &Player) continue;
        const auto* Enemy = Cast<AEmberTrialCharacter>(AI->GetPawn());
        if (!IsValid(Enemy) || Enemy->IsCombatDead() || !Enemy->GetRangedShotSpecHandle().IsValid()) continue;
        const FVector Point = Enemy->GetActorLocation() + FVector::UpVector * TargetFocusHeight;
        const int32 Side = ChooseCastingSide(PlayerView, View.UnrotateVector(Point - Eye), FreeViewSide);
        if (!Side) continue;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(CastingView), false, &Player);
        Query.AddIgnoredActor(Enemy);
        if (!World->LineTraceTestByChannel(Focus, Point, ECC_Visibility, Query)) return Side;
    }
    return 0;
}

// ---- 沿Controller已有的UpdateRotation工作，无新增Tick / Timer / 目标缓存 ----
bool UETTargetLockCameraComponent::TryMakeRotationDelta(const UETTargetLockComponent* Lock,
                                                        float DeltaSeconds, FRotator& OutDelta)
{
    OutDelta = FRotator::ZeroRotator;
    const UWorld* World = GetWorld();
    const APlayerController* PC = Cast<APlayerController>(GetOwner());
    if (bEndingPlay || !HasBegunPlay() || !IsActive() || !IsValid(World) || World->bIsTearingDown ||
        !HasValidSettings() || !FMath::IsFinite(DeltaSeconds) || DeltaSeconds <= 0.0f)
    {
        RestoreShoulderOffset();
        return false;
    }
    if (World->IsPaused())
    {
        // 暂停保留当前取景，既不追目标，也不推进解锁后的回正。
        return false;
    }
    if (!IsValid(PC) || !PC->IsLocalController() || !PC->GetLocalPlayer() ||
        PC->IsLookInputIgnored() || !IsValid(PC->PlayerCameraManager.Get()))
    {
        RestoreShoulderOffset();
        return false;
    }
    const AEmberTrialCharacter* Body = Cast<AEmberTrialCharacter>(PC->GetPawn());
    if (!IsValid(Body) || !Body->IsGameplayReady() || Body->IsCombatDead() ||
        PC->GetViewTarget() != Body)
    {
        RestoreShoulderOffset();
        return false;
    }
    USpringArmComponent* Boom = Body->GetCameraBoom();
    const UCameraComponent* Camera = Body->GetFollowCamera();
    if (!IsValid(Boom) || !Boom->bUsePawnControlRotation || !IsValid(Camera) || !Camera->IsActive())
    {
        RestoreShoulderOffset();
        return false;
    }
    const AEmberTrialCharacter* Target =
        IsValid(Lock) && Lock->GetOwner() == PC && Lock->HasBegunPlay() && Lock->IsActive()
            ? Lock->GetLockedTarget()
            : nullptr;
    if (!IsValid(Target) || Target == Body || Target->GetWorld() != World)
    {
        // 不接管自由视角的输入。只低频检查已进入战斗的 AI，沿用弹簧臂自身的墙面碰撞。
        FreeViewReviewIn -= DeltaSeconds;
        if (FreeViewReviewIn <= 0.f)
        {
            FreeViewSide = FindCoveredCaster(*Body, *Boom, PC->GetControlRotation());
            FreeViewReviewIn = FreeViewSide ? .22f : .10f;
        }
        if (FreeViewSide) UpdateShoulderOffset(Boom, DeltaSeconds);
        else ReturnShoulderOffset(DeltaSeconds);
        return false;
    }

    FreeViewSide = 0;
    FreeViewReviewIn = 0.f;
    UpdateShoulderOffset(Boom, DeltaSeconds);
    const FVector Pivot = Boom->GetComponentLocation() + Boom->TargetOffset;
    const FVector Focus = Target->GetActorLocation() + FVector::UpVector * TargetFocusHeight;
    if (!CalculateRotationDelta(PC->GetControlRotation(), Pivot, Focus, Boom->SocketOffset,
                                DeltaSeconds, OutDelta))
    {
        RestoreShoulderOffset();
        return false;
    }
    return true;
}

// ---- 临时Socket所有权：按原值叠加一次，解锁缓回，硬退出精确还原 ----
void UETTargetLockCameraComponent::UpdateShoulderOffset(USpringArmComponent* Boom,
                                                        float DeltaSeconds)
{
    if (ShoulderBoom.Get() != Boom)
    {
        if (ShoulderBoom.IsValid()) RestoreShoulderOffset();
        ShoulderBoom = Boom;
        SavedSocketOffset = Boom->SocketOffset;
    }
    const double Alpha = 1.0 - FMath::Exp(-static_cast<double>(FollowSpeed) * DeltaSeconds);
    FVector Offset = FreeViewSide ? FreeCastOffset : ShoulderOffset;
    if (FreeViewSide) Offset.Y *= FreeViewSide;
    Boom->SocketOffset = FMath::Lerp(Boom->SocketOffset, SavedSocketOffset + Offset, Alpha);
}

void UETTargetLockCameraComponent::ReturnShoulderOffset(float DeltaSeconds)
{
    USpringArmComponent* Boom = ShoulderBoom.Get();
    if (!IsValid(Boom))
    {
        return;
    }
    const double Alpha = 1.0 - FMath::Exp(-static_cast<double>(FollowSpeed) * DeltaSeconds);
    Boom->SocketOffset = FMath::Lerp(Boom->SocketOffset, SavedSocketOffset, Alpha);
    if (Boom->SocketOffset.Equals(SavedSocketOffset, .05))
    {
        RestoreShoulderOffset();
    }
}

void UETTargetLockCameraComponent::RestoreShoulderOffset()
{
    FreeViewSide = 0;
    FreeViewReviewIn = 0.f;
    USpringArmComponent* Boom = ShoulderBoom.Get();
    ShoulderBoom.Reset();
    if (IsValid(Boom))
    {
        Boom->SocketOffset = SavedSocketOffset;
    }
    SavedSocketOffset = FVector::ZeroVector;
}

// ---- 先解侧移 / 抬高后的目标视线，再沿最短角路径插值；不使用上一帧相机坐标 ----
bool UETTargetLockCameraComponent::CalculateRotationDelta(
    const FRotator& Current, const FVector& SourceLocation, const FVector& TargetLocation,
    const FVector& SocketOffset, float DeltaSeconds, FRotator& OutDelta) const
{
    OutDelta = FRotator::ZeroRotator;
    if (!HasValidSettings() || Current.ContainsNaN() || SourceLocation.ContainsNaN() ||
        TargetLocation.ContainsNaN() || SocketOffset.ContainsNaN() ||
        !FMath::IsFinite(DeltaSeconds) || DeltaSeconds <= 0.0f)
    {
        return false;
    }
    const FVector Direction = TargetLocation - SourceLocation;
    const double Distance2D = Direction.Size2D();
    if (Direction.ContainsNaN() || !FMath::IsFinite(Distance2D) || Distance2D <= UE_SMALL_NUMBER)
    {
        return false;
    }
    // 接近肩位半径时限制反三角输入，防止数值越界及贴身180度翻转。
    constexpr double MaxOffsetRatio = .95;
    const double GeometricSideAngle = FMath::RadiansToDegrees(
        FMath::Asin(FMath::Clamp(SocketOffset.Y / Distance2D, -MaxOffsetRatio, MaxOffsetRatio)));
    // 近战优先保持交战轴与背后视角，允许目标略离中心；不能用完整反正弦补偿追求居中。
    const double SideAngle = FMath::Clamp(GeometricSideAngle, -static_cast<double>(MaxShoulderYaw),
                                          static_cast<double>(MaxShoulderYaw));
    const double DesiredYaw = Direction.Rotation().Yaw - SideAngle + YawOffset;
    const FVector Forward2D = FRotator(0.0, DesiredYaw, 0.0).Vector();
    const double ForwardDistance = FMath::Max(FVector::DotProduct(Direction, Forward2D), 1.0);
    const double FocusDistance =
        FMath::Sqrt(FMath::Square(ForwardDistance) + FMath::Square(Direction.Z));
    const double LiftAngle = FMath::RadiansToDegrees(
        FMath::Asin(FMath::Clamp(SocketOffset.Z / FocusDistance, -MaxOffsetRatio, MaxOffsetRatio)));
    const double DesiredPitch =
        FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Direction.Z, ForwardDistance)) -
                         LiftAngle + PitchOffset,
                     static_cast<double>(MinPitch), static_cast<double>(MaxPitch));
    const FRotator NormalizedCurrent = Current.GetNormalized();
    const double Alpha = 1.0 - FMath::Exp(-static_cast<double>(FollowSpeed) * DeltaSeconds);
    OutDelta.Pitch = FRotator::NormalizeAxis(DesiredPitch - NormalizedCurrent.Pitch) * Alpha;
    OutDelta.Yaw = FRotator::NormalizeAxis(DesiredYaw - NormalizedCurrent.Yaw) * Alpha;
    return !OutDelta.ContainsNaN();
}
