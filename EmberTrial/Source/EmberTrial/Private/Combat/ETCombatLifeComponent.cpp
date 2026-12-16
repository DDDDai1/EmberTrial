#include "Combat/ETCombatLifeComponent.h"
#include "Abilities/ETGA_HitReact.h"
#include "AbilitySystemComponent.h"
#include "Attributes/ETHealthAttributeSet.h"
#include "Characters/EmberTrialCharacter.h"
#include "GameplayAbilitySpec.h"
#include "GameplayEffect.h"
#include "GameplayEffectExtension.h"
#include "Kismet/GameplayStatics.h"
#include "Abilities/ETGameplayTags.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "Combat/ETCombatTraceComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "TimerManager.h"
#include "ETPracticeActionComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogETCombatLife, Log, All);

// ---- 身体生命周期与Ready观察 ----

UETCombatLifeComponent::UETCombatLifeComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    bAutoActivate = true;
}

void UETCombatLifeComponent::BeginPlay()
{
    Super::BeginPlay();
    bEndingPlay = false;
    CharacterOwner = Cast<AEmberTrialCharacter>(GetOwner());
    if (AEmberTrialCharacter* Character = CharacterOwner.Get())
    {
        Character->OnGameplayReadyChanged.AddUniqueDynamic(this, &ThisClass::HandleReadyChanged);
        StartObserving();
    }
}

void UETCombatLifeComponent::HandleReadyChanged(AEmberTrialCharacter* Character, bool bReady)
{
    if (Character != CharacterOwner.Get() || bEndingPlay)
    {
        return;
    }
    if (bReady)
    {
        StartObserving();
    }
    else
    {
        StopObserving();
    }
}

void UETCombatLifeComponent::StartObserving()
{
    AEmberTrialCharacter* Character = CharacterOwner.Get();
    if (bEndingPlay || !IsValid(Character) || !Character->IsGameplayReady())
    {
        return;
    }
    UAbilitySystemComponent* ASC = Character->GetAbilitySystemComponent();
    if (!IsValid(ASC) || !ASC->AbilityActorInfo.IsValid() ||
        ASC->AbilityActorInfo->OwnerActor.Get() != Character ||
        ASC->AbilityActorInfo->AvatarActor.Get() != Character ||
        !ASC->HasAttributeSetForAttribute(UETHealthAttributeSet::GetHealthAttribute()))
    {
        return;
    }
    if (BoundASC.Get() == ASC && HealthHandle.IsValid())
    {
        return;
    }
    // 先订阅再取快照，覆盖组件晚于初始化绑定以及出生即零血的情况。
    StopObserving();
    BoundASC = ASC;
    HealthHandle =
        ASC->GetGameplayAttributeValueChangeDelegate(UETHealthAttributeSet::GetHealthAttribute())
            .AddUObject(this, &ThisClass::HandleHealthChanged);

    float Health = 0.0f;
    float MaxHealth = 0.0f;
    if (Character->GetGameplayHealthSnapshot(Health, MaxHealth) && FMath::IsFinite(Health) &&
        Health <= 0.0f)
    {
        CommitDeath(TEXT("ReadySnapshot"));
    }
    Character = CharacterOwner.Get();
    ASC = BoundASC.Get();
    if (bEndingPlay || !IsValid(Character) || !IsValid(ASC) || !Character->IsGameplayReady())
    {
        return;
    }
    if (!bDead && Character->HasAuthority() && HitReactAbilityClass &&
        !HitReactAbilityClass->HasAnyClassFlags(CLASS_Abstract))
    {
        const FGameplayAbilitySpec Spec(HitReactAbilityClass.Get(), 1, INDEX_NONE, this);
        HitReactHandle = ASC->GiveAbility(Spec);
    }
    UE_LOG(LogETCombatLife, Display,
           TEXT("[M1-04C1] Life observing Character=%s ASC=%s HitClass=%s Granted=%d"),
           *GetNameSafe(Character), *GetNameSafe(ASC), *GetNameSafe(HitReactAbilityClass.Get()),
           HitReactHandle.IsValid() ? 1 : 0);
}

void UETCombatLifeComponent::StopObserving()
{
    UAbilitySystemComponent* ASC = BoundASC.Get();
    const FDelegateHandle OldHealthHandle = HealthHandle;
    const FGameplayAbilitySpecHandle OldHitHandle = HitReactHandle;
    // 取消能力可能重入；先撤销成员归属，再释放旧ASC上的句柄。
    BoundASC.Reset();
    HealthHandle.Reset();
    HitReactHandle = FGameplayAbilitySpecHandle();

    if (IsValid(ASC))
    {
        ASC->GetGameplayAttributeValueChangeDelegate(UETHealthAttributeSet::GetHealthAttribute())
            .Remove(OldHealthHandle);
        if (OldHitHandle.IsValid())
        {
            ASC->CancelAbilityHandle(OldHitHandle);
            ASC->ClearAbility(OldHitHandle);
        }
        UE_LOG(LogETCombatLife, Display, TEXT("[M1-04C1] Life stopped Character=%s"),
               *GetNameSafe(GetOwner()));
    }
}

// ---- 受击请求与真实生命变化分类 ----

bool UETCombatLifeComponent::RequestHitReact()
{
    return RequestHitReactInternal(TEXT("DiagnosticInput"));
}

bool UETCombatLifeComponent::RequestHitReactFromPoiseDamage()
{
    return RequestHitReactInternal(TEXT("PoiseDamage"));
}

bool UETCombatLifeComponent::RequestHitReactInternal(const TCHAR* Reason)
{
    AEmberTrialCharacter* Character = CharacterOwner.Get();
    UAbilitySystemComponent* ASC = BoundASC.Get();
    float Health = 0.0f;
    float MaxHealth = 0.0f;
    if (bEndingPlay || bDead || !IsValid(Character) || !IsValid(ASC) ||
        Character->GetAbilitySystemComponent() != ASC ||
        !Character->GetGameplayHealthSnapshot(Health, MaxHealth) || !FMath::IsFinite(Health) ||
        Health <= 0.0f || UGameplayStatics::IsGamePaused(Character) || !HitReactHandle.IsValid())
    {
        return false;
    }
    const FGameplayAbilitySpec* Spec = ASC->FindAbilitySpecFromHandle(HitReactHandle);
    if (!Spec || Spec->IsActive())
    {
        UE_LOG(LogETCombatLife, Display,
               TEXT("[M1-04C1] Hit request Character=%s Reason=%s Accepted=0 BusyOrMissing=1"),
               *GetNameSafe(Character), Reason);
        return false;
    }
    const FString CharacterName = GetNameSafe(Character);
    const bool bAccepted = ASC->TryActivateAbility(HitReactHandle, false);
    UE_LOG(LogETCombatLife, Display,
           TEXT("[M1-04C1] Hit request Character=%s Reason=%s Accepted=%d"), *CharacterName, Reason,
           bAccepted ? 1 : 0);
    return bAccepted;
}

void UETCombatLifeComponent::HandleHealthChanged(const FOnAttributeChangeData& Change)
{
    AEmberTrialCharacter* Character = CharacterOwner.Get();
    UAbilitySystemComponent* ASC = BoundASC.Get();
    if (bEndingPlay || bDead || !IsValid(Character) || !Character->IsGameplayReady() ||
        !IsValid(ASC) || Character->GetAbilitySystemComponent() != ASC ||
        Change.Attribute != UETHealthAttributeSet::GetHealthAttribute() ||
        !FMath::IsFinite(Change.NewValue))
    {
        return;
    }
    if (Change.NewValue <= 0.0f)
    {
        CommitDeath(TEXT("HealthZero"));
        return;
    }
    if (!FMath::IsFinite(Change.OldValue) || Change.OldValue <= Change.NewValue ||
        !Change.GEModData)
    {
        return;
    }
    // 只有真实负值AddBase生命GE触发受击；上限夹限、治疗和直接写值不冒充命中。
    const FGameplayEffectModCallbackData& Mod = *Change.GEModData;
    if (&Mod.Target != ASC ||
        Mod.EvaluatedData.Attribute != UETHealthAttributeSet::GetHealthAttribute() ||
        Mod.EvaluatedData.ModifierOp != EGameplayModOp::AddBase ||
        !FMath::IsFinite(Mod.EvaluatedData.Magnitude) || Mod.EvaluatedData.Magnitude >= 0.0f)
    {
        return;
    }
    UE_LOG(LogETCombatLife, Display,
           TEXT("[M1-04C1] Health damage Character=%s Before=%.1f After=%.1f Actual=%.1f"),
           *GetNameSafe(Character), Change.OldValue, Change.NewValue,
           Change.OldValue - Change.NewValue);
    RequestHitReactInternal(TEXT("HealthLoss"));
}

// ---- 一次死亡：先锁状态与命中窗口，再取消动作并封锁身体 ----

void UETCombatLifeComponent::CommitDeath(const TCHAR* Reason)
{
    AEmberTrialCharacter* Character = CharacterOwner.Get();
    UAbilitySystemComponent* ASC = BoundASC.Get();
    if (bEndingPlay || bDead || !IsValid(Character) || !Character->HasAuthority() ||
        !Character->IsGameplayReady() || !IsValid(ASC) ||
        Character->GetAbilitySystemComponent() != ASC)
    {
        return;
    }
    float Health = 0.0f;
    float MaxHealth = 0.0f;
    if (!Character->GetGameplayHealthSnapshot(Health, MaxHealth) || !FMath::IsFinite(Health) ||
        Health > 0.0f)
    {
        return;
    }

    // 加Tag与取消动作都可能同步调用外部监听；先置锁，防同一身体重复提交。
    bDead = true;
    DeadTagASC = ASC;
    bOwnsDeadTag = true;
    ASC->AddLooseGameplayTag(ETGameplayTags::State_Dead);
    Character = CharacterOwner.Get();
    ASC = DeadTagASC.Get();
    if (bEndingPlay || !IsValid(Character) || !IsValid(ASC) || !Character->IsGameplayReady())
    {
        return;
    }
    const FString CharacterName = GetNameSafe(Character);
    UE_LOG(LogETCombatLife, Display,
           TEXT("[M1-04C2] Death committed Character=%s Reason=%s Health=%.1f DeadTag=%d"),
           *CharacterName, Reason, Health, ASC->GetTagCount(ETGameplayTags::State_Dead));

    UETCombatTraceComponent* Trace = Character->FindComponentByClass<UETCombatTraceComponent>();
    if (IsValid(Trace))
    {
        Trace->CancelActiveAttack();
    }
    ASC->CancelAllAbilities();
    // Ability cancellation can invoke other callbacks; reacquire the weak owner.
    Character = CharacterOwner.Get();
    if (bEndingPlay || !IsValid(Character) || !Character->IsGameplayReady())
    {
        return;
    }
    UETPracticeActionComponent* Practice =
        Character->FindComponentByClass<UETPracticeActionComponent>();
    if (IsValid(Practice))
    {
        Practice->CancelPracticeAction();
    }
    Character = CharacterOwner.Get();
    if (bEndingPlay || !IsValid(Character) || !Character->IsGameplayReady())
    {
        return;
    }
    Character->StopJumping();
    Character->ConsumeMovementInputVector();
    UCharacterMovementComponent* Movement = Character->GetCharacterMovement();
    // DisableMovement 会清除 CurrentFloor。留住死亡前已确认的可行走坡面。
    FHitResult LastFloor;
    if (IsValid(Movement))
    {
        if (Movement->IsMovingOnGround() && Movement->CurrentFloor.IsWalkableFloor())
        {
            LastFloor = Movement->CurrentFloor.HitResult;
        }
        Movement->StopMovementImmediately();
        Movement->DisableMovement();
    }
    USkeletalMeshComponent* Mesh = Character->GetMesh();
    bool bPlayedDeathMontage = false;
    if (IsValid(Mesh))
    {
        if (UAnimInstance* Anim = Mesh->GetAnimInstance())
        {
            Anim->StopAllMontages(0.0f);
        }
        if (bEndingPlay || !CharacterOwner.IsValid())
        {
            return;
        }
        Mesh = CharacterOwner->GetMesh();
        if (IsValid(Mesh) && IsValid(DeathMontage) &&
            !DeathMontage->HasRootMotion() && !DeathMontage->bEnableAutoBlendOut)
        {
            if (UAnimInstance* Anim = Mesh->GetAnimInstance())
            {
                // 死亡状态已提交。倒地动画不延迟清场、锁定解除或失败事件。
                bPlayedDeathMontage = Anim->Montage_Play(DeathMontage) > 0.0f;
            }
        }
    }
    Character = CharacterOwner.Get();
    if (bEndingPlay || !IsValid(Character))
    {
        return;
    }
    Trace = Character->FindComponentByClass<UETCombatTraceComponent>();
    Practice = Character->FindComponentByClass<UETPracticeActionComponent>();
    Movement = Character->GetCharacterMovement();
    Mesh = Character->GetMesh();
    if (IsValid(Mesh))
    {
        Mesh->bPauseAnims = !bPlayedDeathMontage;
    }
    UE_LOG(LogETCombatLife, Display,
           TEXT("[M1-04C2] Death sealed Character=%s TraceTick=%d PracticeIdle=%d MoveMode=%d "
                "AnimPaused=%d DeathMontage=%d"),
           *CharacterName, IsValid(Trace) && Trace->IsComponentTickEnabled() ? 1 : 0,
           !IsValid(Practice) || Practice->IsPracticeActionIdle() ? 1 : 0,
           IsValid(Movement) ? static_cast<int32>(Movement->MovementMode) : -1,
           IsValid(Mesh) && Mesh->bPauseAnims ? 1 : 0, bPlayedDeathMontage ? 1 : 0);

    // 先登记倒地后的清理。死亡广播仍在同帧清点敌人，绝不等特效或依赖渲染。
    TWeakObjectPtr<AEmberTrialCharacter> FallenEnemy;
    if (Character->GetCombatTeam() == EETCombatTeam::Enemy)
    {
#if WITH_EDITOR
        // PIE 首次使用时，父材质可能尚未编完。利用倒地时间异步准备，避免第一帧显示默认灰材质。
        if (FApp::CanEverRender() && Character->GetNetMode() != NM_DedicatedServer && IsValid(DeathDissolveMaterial))
        {
            UMaterial* Base = DeathDissolveMaterial->GetMaterial();
            if (Base && !Base->IsComplete() && !Base->IsCompiling())
            {
                Base->CacheShaders(EMaterialShaderPrecompileMode::Background);
            }
        }
#endif
        constexpr float RestOnGround = 0.42f;
        FallenEnemy = Character;
        const float Duration = GetDeathPresentationDelay();
        AlignFallenMesh(LastFloor, Duration);
        Character->GetWorldTimerManager().SetTimer(EnemyDissolveTimer, this,
            &ThisClass::BeginEnemyDissolve, Duration + RestOnGround, false);
    }
    OnDeathSealed.Broadcast(this);
    // 广播可能触发销毁；只经弱引用释放阻挡，不让倒地后的胶囊堵住玩家。
    if (AEmberTrialCharacter* Enemy = FallenEnemy.Get())
    {
        Enemy->SetActorEnableCollision(false);
    }
}

float UETCombatLifeComponent::GetDeathPresentationDelay() const
{
    const AEmberTrialCharacter* Character = CharacterOwner.Get();
    const USkeletalMeshComponent* Mesh = Character ? Character->GetMesh() : nullptr;
    const UAnimInstance* Anim = Mesh ? Mesh->GetAnimInstance() : nullptr;
    if (!bDead || !IsValid(DeathMontage) || !IsValid(Anim) ||
        !Anim->Montage_IsPlaying(DeathMontage))
    {
        return 0.0f;
    }

    const float Rate = Anim->Montage_GetPlayRate(DeathMontage) * DeathMontage->RateScale;
    const float Remaining = DeathMontage->GetPlayLength() - Anim->Montage_GetPosition(DeathMontage);
    return Rate > UE_SMALL_NUMBER && Remaining > 0.0f ? Remaining / Rate : 0.0f;
}

void UETCombatLifeComponent::AlignFallenMesh(const FHitResult& Floor, float Duration)
{
    // 平地继续用原有落脚 IK。坡上只在倒地期间转显示网格，不改根胶囊或玩法朝向。
    const FVector Normal = Floor.ImpactNormal;
    if (!Floor.IsValidBlockingHit() || Normal.Z > 0.997 || Normal.Z < 0.85 ||
        Duration <= 0.f || !FApp::CanEverRender() || GetWorld()->IsNetMode(NM_DedicatedServer))
    {
        return;
    }

    USkeletalMeshComponent* Body = CharacterOwner->GetMesh();
    UAnimSequence* Clip = Cast<UAnimSequence>(DeathMontage->GetFirstAnimReference());
    if (!IsValid(Body) || !IsValid(Clip) || !IsValid(Clip->GetSkeleton()) ||
        !FMath::IsNearlyEqual(Clip->GetPlayLength(), DeathMontage->GetPlayLength()))
    {
        return;
    }
    static const FName Hip(TEXT("pelvis"));
    const int32 Index = Clip->GetSkeleton()->GetReferenceSkeleton().FindBoneIndex(Hip);
    if (Index == INDEX_NONE || !Body->DoesSocketExist(Hip))
    {
        return;
    }

    const FTransform Start = Body->GetComponentTransform();
    const FQuat End = FQuat::FindBetweenNormals(FVector::UpVector, Normal) * Start.GetRotation();
    const double Drop = FVector::DotProduct(Floor.ImpactPoint - Start.GetLocation(), Normal) / Normal.Z;
    const double Began = GetWorld()->GetTimeSeconds();
    FTimerDelegate Step = FTimerDelegate::CreateWeakLambda(this,
        [this, Visual = TWeakObjectPtr<USkeletalMeshComponent>(Body), Source = TWeakObjectPtr<UAnimSequence>(Clip),
         Start, End, Drop, Began, Duration, Index]()
        {
            USkeletalMeshComponent* Mesh = Visual.Get();
            UAnimInstance* Anim = Mesh ? Mesh->GetAnimInstance() : nullptr;
            const float Phase = static_cast<float>((GetWorld()->GetTimeSeconds() - Began) / Duration);
            if (Phase >= 1.f || !Anim || !Source.IsValid() || !Anim->Montage_IsActive(DeathMontage))
            {
                GetWorld()->GetTimerManager().ClearTimer(SlopePoseTimer);
                return;
            }

            // 比较骨盆原轨和姿态，扣除动画蓝图已经做过的脚底修正。
            FTransform Raw = FTransform::Identity;
            Source->GetBoneTransform(Raw, FSkeletonPoseBoneIndex(Index),
                FAnimExtractContext(Anim->Montage_GetPosition(DeathMontage)), false);
            const double IkZ = Mesh->GetSocketTransform(Hip, RTS_Component).GetLocation().Z - Raw.GetLocation().Z;
            const float Alpha = FMath::SmoothStep(0.35f, 0.81f, Phase);
            FVector Location = Start.GetLocation();
            const double Target = Location.Z + Alpha * FMath::Clamp(Drop - IkZ, -16.0, 16.0);
            Location.Z = FMath::FInterpTo(Mesh->GetComponentLocation().Z, Target, GetWorld()->GetDeltaSeconds(), 18.0);
            Mesh->SetWorldLocationAndRotation(Location, FQuat::Slerp(Start.GetRotation(), End, Alpha));
        });
    FTimerManagerTimerParameters Params;
    Params.bLoop = true;
    Params.bMaxOncePerFrame = true;
    Params.FirstDelay = Duration * .35f;
    GetWorld()->GetTimerManager().SetTimer(SlopePoseTimer, Step, 1.f / 60.f, Params);
}

void UETCombatLifeComponent::BeginEnemyDissolve()
{
    EnemyDissolveTimer.Invalidate();
    AEmberTrialCharacter* Enemy = CharacterOwner.Get();
    UWorld* World = GetWorld();
    if (bEndingPlay || !bDead || !Enemy || Enemy->GetCombatTeam() != EETCombatTeam::Enemy ||
        !World || World->bIsTearingDown)
    {
        return;
    }

    // 寿命、材质和 Niagara 都用游戏时间。暂停时同步冻结，不增加常驻 Tick。
    constexpr float DissolveSeconds = 0.86f;
    Enemy->SetLifeSpan(DissolveSeconds);
    USkeletalMeshComponent* Mesh = Enemy->GetMesh();
    if (!FApp::CanEverRender() || World->IsNetMode(NM_DedicatedServer) ||
        !IsValid(Mesh) || !Mesh->GetSkeletalMeshAsset())
    {
        return;
    }

    // 三种正式敌人的身体均为单槽。附着道具不能复用身体 UV，先隐藏以免悬空。
    if (IsValid(DeathDissolveMaterial) && Mesh->GetNumMaterials() == 1)
    {
        // 先配好这一具身体的时间和高度，再一次替换。避免父材质及默认参数短暂上屏。
        if (UMaterialInstanceDynamic* Ash = UMaterialInstanceDynamic::Create(DeathDissolveMaterial, Mesh))
        {
            Ash->SetScalarParameterValue(TEXT("AshStart"), static_cast<float>(World->GetTimeSeconds()));
            Ash->SetScalarParameterValue(TEXT("AshDuration"), DissolveSeconds);
            Ash->SetScalarParameterValue(TEXT("AshBaseZ"), static_cast<float>(Mesh->GetComponentLocation().Z));
            Mesh->SetMaterial(0, Ash);

            for (USceneComponent* Child : Mesh->GetAttachChildren())
            {
                if (IsValid(Child) && Child->IsA<UStaticMeshComponent>())
                {
                    Child->SetHiddenInGame(true, true);
                }
            }
        }
    }

    if (IsValid(DeathEmbers))
    {
        // 按倒地终帧取发射点，兼容侧倒和跪倒。短时发射器独立于身体，自行收尾。
        static const FName AshBones[] = {TEXT("calf_l"), TEXT("pelvis"), TEXT("neck_01")};
        for (const FName Bone : AshBones)
        {
            if (Mesh->DoesSocketExist(Bone))
            {
                const FVector Origin = Mesh->GetSocketLocation(Bone) + FVector(0, 0, 8);
                UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, DeathEmbers, Origin);
            }
        }
    }
}

// ---- EndPlay资源释放；保留其他来源的State.Dead计数 ----

void UETCombatLifeComponent::ClearOwnedDeadTag()
{
    UAbilitySystemComponent* ASC = DeadTagASC.Get();
    const bool bRemoveOwnCount = bOwnsDeadTag;
    bOwnsDeadTag = false;
    DeadTagASC.Reset();
    if (bRemoveOwnCount && IsValid(ASC))
    {
        if (ASC->GetTagCount(ETGameplayTags::State_Dead) > 0)
        {
            ASC->RemoveLooseGameplayTag(ETGameplayTags::State_Dead);
        }
        UE_LOG(LogETCombatLife, Display,
               TEXT("[M1-04C2] Death tag released Character=%s Remaining=%d"),
               *GetNameSafe(GetOwner()), ASC->GetTagCount(ETGameplayTags::State_Dead));
    }
}

void UETCombatLifeComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    bEndingPlay = true;
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(EnemyDissolveTimer);
        World->GetTimerManager().ClearTimer(SlopePoseTimer);
    }
    OnDeathSealed.Clear();
    if (AEmberTrialCharacter* Character = CharacterOwner.Get())
    {
        Character->OnGameplayReadyChanged.RemoveDynamic(this, &ThisClass::HandleReadyChanged);
    }
    StopObserving();
    ClearOwnedDeadTag();
    CharacterOwner.Reset();
    Super::EndPlay(EndPlayReason);
}
