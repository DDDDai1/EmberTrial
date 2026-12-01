#include "Abilities/ETGA_Dodge.h"
#include "Abilities/ETGA_LightAttack.h"
#include "Abilities/ETGameplayTags.h"
#include "Abilities/Effects/ETDodgeInvulnerabilityEffect.h"
#include "UObject/UObjectGlobals.h"
#include "Abilities/GameplayAbilityTypes.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Abilities/Tasks/ETAbilityTask_DodgeMove.h"
#include "AbilitySystemComponent.h"
#include "Algo/AllOf.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Attributes/ETStaminaAttributeSet.h"
#include "Characters/EmberTrialCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "ETPracticeActionComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameplayEffect.h"
#include "Kismet/GameplayStatics.h"
#include "Framework/ETPlayerController.h"
#include "TargetLock/ETTargetLockComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogETDodge, Log, All);

// ---- 默认Tag与配置契约 ----

UETGA_Dodge::UETGA_Dodge()
{
    InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
    NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;
    ReplicationPolicy = EGameplayAbilityReplicationPolicy::ReplicateNo;
    bRetriggerInstancedAbility = false;
    FGameplayTagContainer AssetTags;
    AssetTags.AddTag(ETGameplayTags::Ability_Dodge);
    SetAssetTags(AssetTags);
    ActivationOwnedTags.AddTag(ETGameplayTags::State_Dodging);
    ActivationBlockedTags.AddTag(ETGameplayTags::State_Dodging);
    // The native CanActivateAbility gate permits only our player's recovery window.
    // GAS executes this cancellation only after all activation prechecks pass.
    CancelAbilitiesWithTag.AddTag(ETGameplayTags::Ability_Attack_Light);
    ActivationBlockedTags.AddTag(ETGameplayTags::State_HitReact);
    ActivationBlockedTags.AddTag(ETGameplayTags::State_Dead);
    ActivationBlockedTags.AddTag(ETGameplayTags::State_Healing);
}

bool UETGA_Dodge::ReadCostAmount(const UGameplayEffect* Effect, float Level, float& OutCost)
{
    // Cost GE只接受单个Instant固定负值；拒绝夹限后看似支付成功的部分扣费。
    OutCost = 0.0f;
    if (!IsValid(Effect) || !FMath::IsFinite(Level) || Level < 1.0f ||
        Effect->DurationPolicy != EGameplayEffectDurationType::Instant ||
        Effect->Modifiers.Num() != 1 || Effect->Executions.Num() != 0)
    {
        return false;
    }
    const FGameplayModifierInfo& Modifier = Effect->Modifiers[0];
    float Magnitude = 0.0f;
    if (Modifier.Attribute != UETStaminaAttributeSet::GetStaminaAttribute() ||
        Modifier.ModifierOp != EGameplayModOp::AddBase ||
        Modifier.ModifierMagnitude.GetMagnitudeCalculationType() !=
            EGameplayEffectMagnitudeCalculation::ScalableFloat ||
        !Modifier.ModifierMagnitude.GetStaticMagnitudeIfPossible(Level, Magnitude) ||
        !FMath::IsFinite(Magnitude) || Magnitude > -1.0f || Magnitude < -100.0f)
    {
        return false;
    }
    OutCost = -Magnitude;
    return true;
}

bool UETGA_Dodge::HasValidMovementConfiguration() const
{
    const auto IsPlayable = [this](const UAnimMontage* Montage, bool bRootMotion)
    {
        return IsValid(Montage) && Montage->HasRootMotion() == bRootMotion &&
               FMath::IsFinite(Montage->GetPlayLength()) && Montage->GetPlayLength() > DodgeDuration;
    };
    if (!UETAbilityTask_DodgeMove::IsConfigurationValid(DodgeDistance, DodgeDuration) ||
        !IsPlayable(DodgeMontage, false))
    {
        return false;
    }
    if (DirectionalDodgeMontages.IsEmpty())
    {
        return true;
    }
    const bool bRootMotion = DirectionalDodgeMontages.Num() == 8;
    if ((!bRootMotion && DirectionalDodgeMontages.Num() != 4) ||
        !IsPlayable(DirectionalDodgeMontages[0], bRootMotion))
    {
        return false;
    }
    const UAnimMontage* First = DirectionalDodgeMontages[0];
    return Algo::AllOf(DirectionalDodgeMontages, [&](const UAnimMontage* Montage)
    {
        return IsPlayable(Montage, bRootMotion) && Montage->GetSkeleton() == DodgeMontage->GetSkeleton() &&
               FMath::IsNearlyEqual(Montage->GetPlayLength(), First->GetPlayLength()) &&
               FMath::IsNearlyEqual(Montage->BlendIn.GetBlendTime(), First->BlendIn.GetBlendTime()) &&
               FMath::IsNearlyEqual(Montage->BlendOut.GetBlendTime(), First->BlendOut.GetBlendTime()) &&
               Montage->SlotAnimTracks.Num() == 1 &&
               Montage->SlotAnimTracks[0].SlotName == TEXT("DefaultSlot");
    });
}

UAnimMontage* UETGA_Dodge::SelectDodgeMontage(const FVector& Direction, float BodyYaw) const
{
    if (DirectionalDodgeMontages.IsEmpty())
    {
        return DodgeMontage;
    }
    if (DirectionalDodgeMontages.Num() == 8)
    {
        // Face-sector boundaries are halfway between the eight authored directions.
        static constexpr int32 AngleToMontage[] = {0, 5, 3, 7, 1, 6, 2, 4};
        const float Angle = FMath::FindDeltaAngleDegrees(BodyYaw, Direction.Rotation().Yaw);
        return DirectionalDodgeMontages[AngleToMontage[(FMath::RoundToInt(Angle / 45.0f) + 8) % 8]];
    }
    const FVector Local = FRotator(0.0, BodyYaw, 0.0).UnrotateVector(Direction);
    // Use fore/aft at the diagonal seam, including after a yaw transform.
    const bool bForeAft = FMath::Abs(Local.X) + UE_KINDA_SMALL_NUMBER >= FMath::Abs(Local.Y);
    if (bForeAft)
    {
        return DirectionalDodgeMontages[Local.X >= 0.0 ? 0 : 1];
    }
    return DirectionalDodgeMontages[Local.Y < 0.0 ? 2 : 3];
}

bool UETGA_Dodge::HasValidInvulnerabilityConfiguration() const
{
    const UGameplayEffect* Effect = GetDefault<UETDodgeInvulnerabilityEffect>();
    return FMath::IsFinite(InvulnerabilityDuration) && InvulnerabilityDuration >= 0.01f &&
           InvulnerabilityDuration <= DodgeDuration && IsValid(Effect) &&
           Effect->DurationPolicy == EGameplayEffectDurationType::HasDuration &&
           Effect->StackingType == EGameplayEffectStackingType::None &&
           Effect->Modifiers.Num() == 0 && Effect->Executions.Num() == 0 &&
           Effect->GetGrantedTags().Num() == 1 &&
           Effect->GetGrantedTags().HasTagExact(ETGameplayTags::State_Invulnerable);
}

// ---- 本次无敌窗口：应用结果可能触发同步取消 ----

bool UETGA_Dodge::StartInvulnerabilityWindow(UAbilitySystemComponent* ASC, uint32 Serial)
{
    if (!IsValid(ASC) || !HasValidInvulnerabilityConfiguration())
    {
        return false;
    }
    FGameplayEffectContextHandle Context = ASC->MakeEffectContext();
    if (!Context.IsValid())
    {
        return false;
    }
    Context.AddSourceObject(this);
    FGameplayEffectSpecHandle Spec = ASC->MakeOutgoingSpec(
        UETDodgeInvulnerabilityEffect::StaticClass(), GetAbilityLevel(), Context);
    if (!Spec.IsValid())
    {
        return false;
    }
    Spec.Data->SetDuration(InvulnerabilityDuration, true);
    const TWeakObjectPtr<UAbilitySystemComponent> WeakASC(ASC);
    const FActiveGameplayEffectHandle Applied =
        ASC->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
    ASC = WeakASC.Get();
    // Granting a tag can synchronously cancel/end this activation before Apply returns.
    if (Serial != ActivationSerial || !IsActive() || !IsValid(ASC))
    {
        if (IsValid(ASC) && Applied.IsValid())
        {
            ASC->RemoveActiveGameplayEffect(Applied);
        }
        return false;
    }
    if (!Applied.IsValid() || !ASC->GetActiveGameplayEffect(Applied) ||
        !ASC->HasMatchingGameplayTag(ETGameplayTags::State_Invulnerable))
    {
        if (Applied.IsValid())
        {
            ASC->RemoveActiveGameplayEffect(Applied);
        }
        return false;
    }
    InvulnerabilityASC = ASC;
    InvulnerabilityHandle = Applied;
    UE_LOG(LogETDodge, Display,
           TEXT("[M2-02C] Window begin Body=%s Serial=%u Duration=%.3f TagCount=%d"),
           *GetNameSafe(ASC->GetAvatarActor()), Serial, InvulnerabilityDuration,
           ASC->GetTagCount(ETGameplayTags::State_Invulnerable));
    return true;
}

// ---- 激活预检与单次成本提交 ----

bool UETGA_Dodge::CheckCost(const FGameplayAbilitySpecHandle Handle,
                            const FGameplayAbilityActorInfo* ActorInfo,
                            FGameplayTagContainer* OptionalRelevantTags) const
{
    UAbilitySystemComponent* ASC = ActorInfo ? ActorInfo->AbilitySystemComponent.Get() : nullptr;
    AEmberTrialCharacter* Body =
        ActorInfo ? Cast<AEmberTrialCharacter>(ActorInfo->AvatarActor.Get()) : nullptr;
    float Stamina = 0.0f;
    float MaxStamina = 0.0f;
    float Cost = 0.0f;
    if (!IsValid(ASC) || !IsValid(Body) || Body->IsActorBeingDestroyed() || !Body->HasAuthority() ||
        Body->IsCombatDead() || ActorInfo->OwnerActor.Get() != Body ||
        Body->GetAbilitySystemComponent() != ASC || !Body->GetWorld() ||
        Body->GetWorld()->GetNetMode() != NM_Standalone || UGameplayStatics::IsGamePaused(Body) ||
        !Body->GetGameplayStaminaSnapshot(Stamina, MaxStamina) || !FMath::IsFinite(Stamina) ||
        !FMath::IsFinite(MaxStamina) || MaxStamina < 1.0f || Stamina < 0.0f ||
        Stamina > MaxStamina ||
        !ReadCostAmount(GetCostGameplayEffect(), GetAbilityLevel(Handle, ActorInfo), Cost) ||
        Stamina < Cost)
    {
        return false;
    }
    return Super::CheckCost(Handle, ActorInfo, OptionalRelevantTags);
}

void UETGA_Dodge::ApplyCost(const FGameplayAbilitySpecHandle Handle,
                            const FGameplayAbilityActorInfo* ActorInfo,
                            const FGameplayAbilityActivationInfo ActivationInfo) const
{
    if (bCostSubmitted || !CheckCost(Handle, ActorInfo, nullptr))
    {
        return;
    }
    bCostSubmitted = true; // Guard BEFORE the GE can synchronously notify observers.
    Super::ApplyCost(Handle, ActorInfo, ActivationInfo);
}

bool UETGA_Dodge::HasValidRecoveryCancelPolicy() const
{
    return CancelAbilitiesWithTag.Num() == 1 &&
           CancelAbilitiesWithTag.HasTagExact(ETGameplayTags::Ability_Attack_Light) &&
           !ActivationBlockedTags.HasTagExact(ETGameplayTags::State_Attacking) &&
           ActivationBlockedTags.HasTagExact(ETGameplayTags::State_Dodging) &&
           ActivationBlockedTags.HasTagExact(ETGameplayTags::State_HitReact) &&
           ActivationBlockedTags.HasTagExact(ETGameplayTags::State_Dead) &&
           ActivationBlockedTags.HasTagExact(ETGameplayTags::State_Healing);
}

bool UETGA_Dodge::CanActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                     const FGameplayAbilityActorInfo* ActorInfo,
                                     const FGameplayTagContainer* SourceTags,
                                     const FGameplayTagContainer* TargetTags,
                                     FGameplayTagContainer* OptionalRelevantTags) const
{
    if (!ActorInfo || !HasValidRecoveryCancelPolicy() ||
        !CheckCost(Handle, ActorInfo, OptionalRelevantTags) ||
        !Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
    {
        return false;
    }
    AEmberTrialCharacter* Body = Cast<AEmberTrialCharacter>(ActorInfo->AvatarActor.Get());
    APlayerController* PC =
        IsValid(Body) ? Cast<APlayerController>(Body->GetController()) : nullptr;
    UCharacterMovementComponent* Movement = IsValid(Body) ? Body->GetCharacterMovement() : nullptr;
    const UETPracticeActionComponent* Practice =
        IsValid(Body) ? Body->FindComponentByClass<UETPracticeActionComponent>() : nullptr;
    UAbilitySystemComponent* ASC = ActorInfo->AbilitySystemComponent.Get();
    const FGameplayAbilitySpec* AttackSpec =
        IsValid(Body) && IsValid(ASC)
            ? ASC->FindAbilitySpecFromHandle(Body->GetLightAttackSpecHandle())
            : nullptr;
    const UETGA_LightAttack* Attack =
        AttackSpec && AttackSpec->IsActive()
            ? Cast<UETGA_LightAttack>(AttackSpec->GetPrimaryInstance())
            : nullptr;
    const bool bRecovery = IsValid(Attack) && Attack->CanCancelIntoDodge();
    UAnimInstance* Anim = ActorInfo->GetAnimInstance();
    // HasRootMotionSources includes montage root motion. Only the recovery stage's
    // own montage may hand off; an active gameplay movement source always blocks.
    const bool bCanTakeOverMovement =
        IsValid(Movement) &&
        (!Movement->HasRootMotionSources() ||
         (bRecovery && IsValid(Anim) && !Movement->CurrentRootMotion.HasActiveRootMotionSources() &&
          Attack->OwnsActiveStageRootMotion(*Anim)));
    return IsValid(Body) && Body->GetCombatTeam() == EETCombatTeam::Player && IsValid(PC) &&
           PC->IsLocalController() && PC->GetPawn() == Body && !PC->IsMoveInputIgnored() &&
           (Body->IsFormalActionIdle() || bRecovery) &&
           (!Practice || Practice->IsPracticeActionIdle()) && bCanTakeOverMovement &&
           Movement->IsMovingOnGround() &&
           !Body->GetVelocity().ContainsNaN() && HasValidMovementConfiguration() &&
           HasValidInvulnerabilityConfiguration() &&
           !Body->GetDodgeWorldDirection().IsNearlyZero() && IsValid(Anim) &&
           (DirectionalDodgeMontages.Num() != 8 ||
            Anim->RootMotionMode == ERootMotionMode::RootMotionFromMontagesOnly) &&
           (!Anim->GetCurrentActiveMontage() || bRecovery);
}

// ---- 激活事务：动画 -> 位移准备 -> 扣费 -> 无敌 ----
// ReadyForActivation / Commit / GE应用均可能同步结束能力；各步后的序号检查不可合并。

void UETGA_Dodge::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                  const FGameplayAbilityActorInfo* ActorInfo,
                                  const FGameplayAbilityActivationInfo ActivationInfo,
                                  const FGameplayEventData* TriggerEventData)
{
    (void)TriggerEventData;
    if (!IsActive())
    {
        return;
    } // PreActivate cancellation may synchronously end us.
    const uint32 Serial = ++ActivationSerial;
    bCostSubmitted = false;
    bRollRecovering = false;
    AEmberTrialCharacter* Body =
        ActorInfo ? Cast<AEmberTrialCharacter>(ActorInfo->AvatarActor.Get()) : nullptr;
    UAbilitySystemComponent* ASC = ActorInfo ? ActorInfo->AbilitySystemComponent.Get() : nullptr;
    float Before = 0.0f;
    float MaxStamina = 0.0f;
    float Cost = 0.0f;
    bool bHasDirectionalInput = false;
    const FVector Direction = IsValid(Body) ?
        Body->GetDodgeWorldDirection(&bHasDirectionalInput) : FVector::ZeroVector;
    UCharacterMovementComponent* Movement = IsValid(Body) ? Body->GetCharacterMovement() : nullptr;
    // GAS PreActivate already attempted cancellation. Do not overwrite an uncancelled action.
    if (!IsValid(Body) || !IsValid(ASC) || !HasValidMovementConfiguration() ||
        !HasValidInvulnerabilityConfiguration() || !HasValidRecoveryCancelPolicy() ||
        Body->IsCombatDead() || UGameplayStatics::IsGamePaused(Body) ||
        ASC->HasMatchingGameplayTag(ETGameplayTags::State_Attacking) ||
        ASC->HasMatchingGameplayTag(ETGameplayTags::State_HitReact) ||
        ASC->HasMatchingGameplayTag(ETGameplayTags::State_Dead) ||
        ASC->GetAnimatingAbility() != nullptr || Direction.IsNearlyZero() || !IsValid(Movement) ||
        !Movement->IsMovingOnGround() || Movement->HasRootMotionSources() ||
        !Body->GetGameplayStaminaSnapshot(Before, MaxStamina) ||
        !ReadCostAmount(GetCostGameplayEffect(), GetAbilityLevel(Handle, ActorInfo), Cost))
    {
        EndAbility(Handle, ActorInfo, ActivationInfo, false, true);
        return;
    }
    const bool bRootMotion = DirectionalDodgeMontages.Num() == 8;
    float ReferenceYaw = Body->GetActorRotation().Yaw;
    if (bRootMotion && bHasDirectionalInput)
    {
        const APlayerController* PC = Cast<APlayerController>(Body->GetController());
        const AETPlayerController* ETPC = Cast<AETPlayerController>(PC);
        const UETTargetLockComponent* Lock = ETPC ? ETPC->GetTargetLockComponent() : nullptr;
        if (PC && (!Lock || !Lock->GetLockedTarget()))
        {
            ReferenceYaw = PC->GetControlRotation().Yaw;
        }
    }
    UAnimMontage* const SelectedMontage = SelectDodgeMontage(Direction, ReferenceYaw);
    FRotator RollRotation = Body->GetActorRotation();
    if (bRootMotion)
    {
        const FVector LocalTravel = SelectedMontage->ExtractRootMotionFromTrackRange(
            0.0f, SelectedMontage->GetPlayLength(), FAnimExtractContext()).GetTranslation();
        const FVector WorldTravel = Body->GetMesh()->GetComponentTransform().TransformVectorNoScale(LocalTravel);
        if (WorldTravel.ContainsNaN() || WorldTravel.SizeSquared2D() < FMath::Square(1.0f))
        {
            EndAbility(Handle, ActorInfo, ActivationInfo, false, true);
            return;
        }
        RollRotation.Yaw += FMath::FindDeltaAngleDegrees(WorldTravel.Rotation().Yaw, Direction.Rotation().Yaw);
    }
    Body->StopJumping();
    Body->ConsumeMovementInputVector();
    if (!bRootMotion)
    {
        Movement->StopMovementImmediately();
    }
    MontageTask = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(
        this, NAME_None, SelectedMontage, 1.0f, NAME_None, true, bRootMotion ? 1.0f : 0.0f, 0.0f, true);
    if (!MontageTask)
    {
        EndAbility(Handle, ActorInfo, ActivationInfo, false, true);
        return;
    }
    MontageTask->OnCompleted.AddDynamic(this, &ThisClass::HandleMontageCompleted);
    if (bRootMotion)
    {
        MontageTask->OnBlendOut.AddDynamic(this, &ThisClass::HandleRollBlendOut);
    }
    MontageTask->OnInterrupted.AddDynamic(this, &ThisClass::HandleMontageAborted);
    MontageTask->OnCancelled.AddDynamic(this, &ThisClass::HandleMontageAborted);
    MontageTask->ReadyForActivation();
    if (Serial != ActivationSerial || !IsActive())
    {
        return;
    }
    UAnimInstance* Anim = ActorInfo->GetAnimInstance();
    if (!IsValid(Anim) || !Anim->GetActiveInstanceForMontage(SelectedMontage) ||
        ASC->GetAnimatingAbility() != this || !Anim->Montage_IsPlaying(SelectedMontage))
    {
        EndAbility(Handle, ActorInfo, ActivationInfo, false, true);
        return;
    }
    if (!bRootMotion)
    {
        // In-place assets retain the existing collision-swept displacement source.
        MoveTask = UETAbilityTask_DodgeMove::CreateDodgeMove(this, Direction, DodgeDistance, DodgeDuration);
        if (!MoveTask)
        {
            EndAbility(Handle, ActorInfo, ActivationInfo, false, true);
            return;
        }
        MoveTask->OnCompleted.AddDynamic(this, &ThisClass::HandleMoveCompleted);
        MoveTask->OnAborted.AddDynamic(this, &ThisClass::HandleMoveAborted);
        MoveTask->ReadyForActivation();
        if (Serial != ActivationSerial || !IsActive())
        {
            return;
        }
        if (!IsValid(MoveTask) || !MoveTask->IsMovementReady())
        {
            EndAbility(Handle, ActorInfo, ActivationInfo, false, true);
            return;
        }
    }
    // Commit once after the montage and any separate movement source are ready.
    const bool bCommitted = CommitAbility(Handle, ActorInfo, ActivationInfo);
    if (Serial != ActivationSerial || !IsActive())
    {
        return;
    }
    float After = 0.0f;
    if (!bCommitted || !bCostSubmitted || Body->IsCombatDead() ||
        !Body->GetGameplayStaminaSnapshot(After, MaxStamina) ||
        !FMath::IsNearlyEqual(Before - After, Cost, 0.001f))
    {
        UE_LOG(LogETDodge, Warning, TEXT("[M2-02A] Commit failed Body=%s Submitted=%d"),
               *GetNameSafe(Body), bCostSubmitted ? 1 : 0);
        EndAbility(Handle, ActorInfo, ActivationInfo, false, true);
        return;
    }
    const bool bWindowStarted = StartInvulnerabilityWindow(ASC, Serial);
    if (Serial != ActivationSerial || !IsActive())
    {
        return;
    }
    if (!bWindowStarted)
    {
        UE_LOG(LogETDodge, Warning,
               TEXT("[M2-02C] Window application failed after payment Body=%s"),
               *GetNameSafe(Body));
        EndAbility(Handle, ActorInfo, ActivationInfo, false, true);
        return;
    }
    if (bRootMotion)
    {
        Body->SetActorRotation(RollRotation);
    }
    UE_LOG(LogETDodge, Display,
           TEXT("[M2-02A] Begin Body=%s Serial=%u Before=%.1f After=%.1f Cost=%.1f Dodging=%d"),
           *GetNameSafe(Body), Serial, Before, After, Cost,
           ASC->GetTagCount(ETGameplayTags::State_Dodging));
}

// ---- 任务信号与统一收尾 ----

void UETGA_Dodge::HandleRollBlendOut()
{
    // Keep the dodge owned until completion; only the grounded locomotion gate opens here.
    bRollRecovering = IsActive() && bCostSubmitted;
}

void UETGA_Dodge::HandleMontageCompleted()
{
    EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, false, false);
}

void UETGA_Dodge::HandleMontageAborted()
{
    EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, false, true);
}

void UETGA_Dodge::HandleMoveCompleted()
{
    MoveTask = nullptr; // Montage still owns action lifetime and State.Dodging.
}

void UETGA_Dodge::HandleMoveAborted()
{
    MoveTask = nullptr;
    EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, false, true);
}

void UETGA_Dodge::EndAbility(const FGameplayAbilitySpecHandle Handle,
                             const FGameplayAbilityActorInfo* ActorInfo,
                             const FGameplayAbilityActivationInfo ActivationInfo,
                             bool bReplicateEndAbility, bool bWasCancelled)
{
    if (!IsEndAbilityValid(Handle, ActorInfo))
    {
        return;
    }
    // GAS仍持有ScopeLock时交由父类排队；实际结束前不能提前拆除本次资源。
    if (ScopeLockCount > 0)
    {
        Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
        return;
    }
    // 先使旧激活失效并解绑信号，再让父类结束Task，防销毁回调重复进入。
    ++ActivationSerial;
    const bool bFinishedRecovery = bRollRecovering && !bWasCancelled;
    bRollRecovering = false;
    if (ActorInfo && DirectionalDodgeMontages.Num() == 8 && bCostSubmitted && IsValid(MontageTask))
    {
        if (AEmberTrialCharacter* Body = Cast<AEmberTrialCharacter>(ActorInfo->AvatarActor.Get()))
        {
            UCharacterMovementComponent* Movement = Body->GetCharacterMovement();
            const APlayerController* PC = Cast<APlayerController>(Body->GetController());
            bool bHasDirection = false;
            const FVector Intent = Body->GetDodgeWorldDirection(&bHasDirection);
            // Transfer only the part of the current velocity that serves the live movement input.
            const bool bContinue = bFinishedRecovery && !Body->IsCombatDead() && Movement->IsMovingOnGround() &&
                IsValid(PC) && !PC->IsMoveInputIgnored() && bHasDirection;
            const FVector ResumeVelocity = bContinue ?
                Intent * FMath::Clamp(FVector::DotProduct(Movement->Velocity, Intent), 0.0,
                                      static_cast<double>(Movement->GetMaxSpeed())) : FVector::ZeroVector;
            Movement->Velocity.X = ResumeVelocity.X;
            Movement->Velocity.Y = ResumeVelocity.Y;
        }
    }
    if (IsValid(MontageTask))
    {
        MontageTask->OnCompleted.RemoveAll(this);
        MontageTask->OnBlendOut.RemoveAll(this);
        MontageTask->OnInterrupted.RemoveAll(this);
        MontageTask->OnCancelled.RemoveAll(this);
    }
    MontageTask = nullptr;
    if (IsValid(MoveTask))
    {
        MoveTask->OnCompleted.RemoveAll(this);
        MoveTask->OnAborted.RemoveAll(this);
    }
    MoveTask = nullptr; // Super ends active tasks; their OnDestroy releases their own source.
    const FString BodyName = GetNameSafe(ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr);
    const TWeakObjectPtr<UAbilitySystemComponent> ASC =
        ActorInfo ? ActorInfo->AbilitySystemComponent : TWeakObjectPtr<UAbilitySystemComponent>();
    const bool bSubmitted = bCostSubmitted;
    // 父类结束可触发外部监听：先快照并清空成员，后续只移除旧Handle。
    // 不按Tag批量清理，也不改写回调中可能建立的新激活状态。
    const TWeakObjectPtr<UAbilitySystemComponent> WindowOwner = InvulnerabilityASC;
    const FActiveGameplayEffectHandle WindowToRemove = InvulnerabilityHandle;
    InvulnerabilityASC.Reset();
    InvulnerabilityHandle = FActiveGameplayEffectHandle();
    Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
    if (WindowOwner.IsValid() && WindowToRemove.IsValid())
    {
        const bool bRemoved = WindowOwner->RemoveActiveGameplayEffect(WindowToRemove);
        UAbilitySystemComponent* RemainingASC = WindowOwner.Get();
        UE_LOG(LogETDodge, Display,
               TEXT("[M2-02C] Window cleanup Body=%s Removed=%d RemainingTag=%d"), *BodyName,
               bRemoved ? 1 : 0,
               IsValid(RemainingASC) ? RemainingASC->GetTagCount(ETGameplayTags::State_Invulnerable)
                                     : 0);
    }
    UE_LOG(LogETDodge, Display,
           TEXT("[M2-02A] End Body=%s Cancelled=%d CostSubmitted=%d Dodging=%d"), *BodyName,
           bWasCancelled ? 1 : 0, bSubmitted ? 1 : 0,
           ASC.IsValid() ? ASC->GetTagCount(ETGameplayTags::State_Dodging) : 0);
}
