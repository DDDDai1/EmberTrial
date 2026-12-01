#if WITH_DEV_AUTOMATION_TESTS
#include "Abilities/ETGA_Heal.h"
#include "Abilities/ETGA_HitReact.h"
#include "Abilities/ETGA_Dodge.h"
#include "Abilities/ETGA_LightAttack.h"
#include "Abilities/ETGameplayTags.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "AbilitySystemComponent.h"
#include "Attributes/ETCombatAttributeSet.h"
#include "Attributes/ETHealthAttributeSet.h"
#include "GameplayEffect.h"
#include "Attributes/ETStaminaAttributeSet.h"
#include "Characters/EmberTrialCharacter.h"
#include "Combat/ETCombatLifeComponent.h"
#include "Resources/ETHealingResourceComponent.h"
#include "Resources/ETStaminaRecoveryComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/WorldSettings.h"
#include "GameplayAbilitySpec.h"
#include "InputActionValue.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "UObject/StrongObjectPtr.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FETHealingAbilityTest, "EmberTrial.M2.Healing.Ability",
                                 EAutomationTestFlags::EditorContext |
                                     EAutomationTestFlags::EngineFilter)

bool FETHealingAbilityTest::RunTest(const FString& Parameters)
{
    (void)Parameters;
    // 原13个场景保留；追加加成快照 / 非法加成，不新增自动化入口。
    enum class EHealingTestScenario : uint8
    {
        NormalAndStaleCallbacks,
        CancelBeforeCommit,
        CancelAfterCommit,
        PauseBeforeCommit,
        ExhaustedCharges,
        EffectRejectedAtCommit,
        DeathBeforeCommit,
        DeathAfterCommit,
        EndPlayBeforeCommit,
        EndPlayAfterCommit,
        CancelFromHealthCallback,
        UnpossessBeforeCommit,
        FullHealthBeforeCommit,
        BonusSnapshot,
        InvalidBonus,
        MovingUpperBody,
    };
    constexpr EHealingTestScenario Scenarios[] = {
        EHealingTestScenario::NormalAndStaleCallbacks,
        EHealingTestScenario::CancelBeforeCommit,
        EHealingTestScenario::CancelAfterCommit,
        EHealingTestScenario::PauseBeforeCommit,
        EHealingTestScenario::ExhaustedCharges,
        EHealingTestScenario::EffectRejectedAtCommit,
        EHealingTestScenario::DeathBeforeCommit,
        EHealingTestScenario::DeathAfterCommit,
        EHealingTestScenario::EndPlayBeforeCommit,
        EHealingTestScenario::EndPlayAfterCommit,
        EHealingTestScenario::CancelFromHealthCallback,
        EHealingTestScenario::UnpossessBeforeCommit,
        EHealingTestScenario::FullHealthBeforeCommit,
        EHealingTestScenario::BonusSnapshot,
        EHealingTestScenario::InvalidBonus,
        EHealingTestScenario::MovingUpperBody,
    };
    // ---- 保存的GA / Montage / Notify契约；每个场景创建独立瞬态世界 ----
    UClass* HealClass =
        LoadClass<UETGA_Heal>(nullptr, TEXT("/Game/EmberTrial/Abilities/GA_ET_Heal.GA_ET_Heal_C"));
    UClass* HitClass = LoadClass<UETGA_HitReact>(
        nullptr, TEXT("/Game/EmberTrial/Abilities/GA_ET_HitReact.GA_ET_HitReact_C"));
    UClass* AttackClass = LoadClass<UETGA_LightAttack>(
        nullptr, TEXT("/Game/EmberTrial/Abilities/GA_ET_LightAttack.GA_ET_LightAttack_C"));
    UClass* DodgeClass = LoadClass<UETGA_Dodge>(
        nullptr, TEXT("/Game/EmberTrial/Abilities/GA_ET_Dodge.GA_ET_Dodge_C"));
    USkeletalMesh* Quinn = LoadObject<USkeletalMesh>(
        nullptr, TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple"));
    if (!TestNotNull(TEXT("Saved heal GA"), HealClass) ||
        !TestNotNull(TEXT("Saved hit GA"), HitClass) ||
        !TestNotNull(TEXT("Attack GA"), AttackClass) ||
        !TestNotNull(TEXT("Dodge GA"), DodgeClass) || !TestNotNull(TEXT("Quinn"), Quinn))
    {
        return false;
    }
    if (!TestTrue(TEXT("Saved heal config"),
                  HealClass->GetDefaultObject<UETGA_Heal>()->HasValidConfiguration()) ||
        !TestTrue(TEXT("Saved hit cancels Healing"),
                  HitClass->GetDefaultObject<UETGA_HitReact>()->HasValidHealingCancelPolicy()))
    {
        return false;
    }
    for (const EHealingTestScenario Scenario : Scenarios)
    {
        FTestWorldWrapper Fixture;
        if (!Fixture.CreateTestWorld(EWorldType::Game))
        {
            Fixture.ForwardErrorMessages(this);
            return false;
        }
        UWorld* World = Fixture.GetTestWorld();
        AActor* Floor = World->SpawnActor<AActor>();
        if (!TestNotNull(TEXT("Floor"), Floor))
        {
            return false;
        }
        UBoxComponent* Box = NewObject<UBoxComponent>(Floor);
        Floor->AddInstanceComponent(Box);
        Floor->SetRootComponent(Box);
        Box->SetMobility(EComponentMobility::Static);
        Box->SetBoxExtent(FVector(2000, 2000, 50));
        Box->SetRelativeLocation(FVector(0, 0, -50));
        Box->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        Box->SetCollisionObjectType(ECC_WorldStatic);
        Box->SetCollisionResponseToAllChannels(ECR_Block);
        Box->RegisterComponent();
        FActorSpawnParameters Spawn;
        Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        AEmberTrialCharacter* Body = World->SpawnActor<AEmberTrialCharacter>(
            FVector(0, 0, 200), FRotator::ZeroRotator, Spawn);
        APlayerController* PC = World->SpawnActor<APlayerController>();
        if (!TestNotNull(TEXT("Body"), Body) || !TestNotNull(TEXT("Controller"), PC))
        {
            return false;
        }
        Body->CombatTeam = EETCombatTeam::Player;
        Body->HealAbilityClass = HealClass;
        Body->LightAttackAbilityClass = AttackClass;
        Body->DodgeAbilityClass = DodgeClass;
        Body->CombatLifeComponent->HitReactAbilityClass = HitClass;
        Body->GetMesh()->SetSkeletalMeshAsset(Quinn);
        Body->GetMesh()->SetAnimInstanceClass(UAnimInstance::StaticClass());
        Body->GetMesh()->SetRelativeLocation(FVector(0, 0, -90));
        Body->GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Body->GetMesh()->VisibilityBasedAnimTickOption =
            EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
        Body->GetCharacterMovement()->bRunPhysicsWithNoController = true;
        PC->SetAsLocalPlayerController();
        PC->Possess(Body);
        if (!Fixture.BeginPlayInTestWorld())
        {
            Fixture.ForwardErrorMessages(this);
            return false;
        }
        // 固定.01秒推进及CeilToInt保持；Until等待真实条件，不注入成功提交。
        auto Advance = [&Fixture](float Seconds)
        {
            for (int32 I = 0; I < FMath::CeilToInt(Seconds / .01f); ++I)
            {
                if (!Fixture.TickTestWorld(.01f))
                {
                    return false;
                }
            }
            return true;
        };
        auto Until = [&Fixture](auto Predicate, float Limit)
        {
            for (int32 I = 0; I < FMath::CeilToInt(Limit / .01f) && !Predicate(); ++I)
            {
                if (!Fixture.TickTestWorld(.01f))
                {
                    return false;
                }
            }
            return Predicate();
        };
        Body->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
        if (!Advance(1.0f) ||
            !TestTrue(TEXT("Grounded"), Body->GetCharacterMovement()->IsMovingOnGround()))
        {
            return false;
        }
        UAbilitySystemComponent* ASC = Body->GetAbilitySystemComponent();
        if (!TestNotNull(TEXT("Initialized ASC"), ASC))
        {
            return false;
        }
        FGameplayAbilitySpec* Spec = ASC->FindAbilitySpecFromHandle(Body->HealAbilityHandle);
        UETGA_Heal* Heal = Spec ? Cast<UETGA_Heal>(Spec->GetPrimaryInstance()) : nullptr;
        UETHealingResourceComponent* Resource =
            Body->FindComponentByClass<UETHealingResourceComponent>();
        UETStaminaRecoveryComponent* Recovery =
            Body->FindComponentByClass<UETStaminaRecoveryComponent>();
        if (!TestNotNull(TEXT("Heal instance"), Heal) ||
            !TestNotNull(TEXT("Healing resource"), Resource) ||
            !TestNotNull(TEXT("Recovery"), Recovery))
        {
            return false;
        }
        UCharacterMovementComponent* Movement = Body->GetCharacterMovement();
        const float WalkSpeed = Movement->GetMaxSpeed();
        if (Scenario == EHealingTestScenario::MovingUpperBody)
        {
            Heal->HealMontage = DuplicateObject(Heal->HealMontage.Get(), Heal);
            Heal->HealMontage->SlotAnimTracks[0].SlotName = TEXT("ETHealUpperBody");
            TestTrue(TEXT("Upper-body montage retains the heal commit contract"), Heal->HasValidConfiguration());
            Movement->Velocity = FVector(200.0, 0.0, 0.0);
        }
        UAnimMontage* Montage = Heal->HealMontage;
        UAnimInstance* Anim = Body->GetMesh()->GetAnimInstance();
        const FGameplayAttribute Health = UETHealthAttributeSet::GetHealthAttribute();
        const FGameplayAttribute Stamina = UETStaminaAttributeSet::GetStaminaAttribute();
        const FGameplayAttribute HealingBonus = UETCombatAttributeSet::GetHealingBonusAttribute();
        if (!TestNotNull(TEXT("Combat attribute set"), ASC->GetSet<UETCombatAttributeSet>()) ||
            !TestEqual(TEXT("Initial healing bonus Base"),
                       ASC->GetNumericAttributeBase(HealingBonus), 0.0f) ||
            !TestEqual(TEXT("Initial healing bonus Current"),
                       ASC->GetNumericAttribute(HealingBonus), 0.0f))
        {
            return false;
        }
        // 在出生装备恢复之后受伤；40→80或90，避免满血夹限掩盖真实治疗量。
        ASC->SetNumericAttributeBase(Health, 40.0f);
        if (!TestEqual(TEXT("Wounded baseline Current"), ASC->GetNumericAttribute(Health), 40.0f) ||
            !TestEqual(TEXT("Wounded baseline Base"), ASC->GetNumericAttributeBase(Health), 40.0f))
        {
            return false;
        }
        auto Charges = [Resource]()
        {
            int32 C = 0, M = 0;
            return Resource->GetHealingSnapshot(C, M) ? C : INDEX_NONE;
        };
        // 生命Current / Base与次数同时验证；失败时不可只看单项HUD值。
        auto Check = [this, ASC, Health, &Charges](const TCHAR* Label, float Value, int32 Count)
        {
            TestEqual(FString::Printf(TEXT("%s Health Current"), Label),
                      ASC->GetNumericAttribute(Health), Value);
            TestEqual(FString::Printf(TEXT("%s Health Base"), Label),
                      ASC->GetNumericAttributeBase(Health), Value);
            TestEqual(FString::Printf(TEXT("%s charges"), Label), Charges(), Count);
        };
        auto Idle = [&Until, &Advance, Body]()
        { return Until([Body]() { return Body->IsFormalActionIdle(); }, 3.0f) && Advance(.25f); };
        FActiveGameplayEffectHandle BonusHandle;
        if (Scenario == EHealingTestScenario::BonusSnapshot)
        {
            // 真实活动GE负责聚合；不是直接改能力快照制造通过。
            UGameplayEffect* BonusEffect = NewObject<UGameplayEffect>(GetTransientPackage());
            BonusEffect->DurationPolicy = EGameplayEffectDurationType::Infinite;
            FGameplayModifierInfo& Modifier = BonusEffect->Modifiers.AddDefaulted_GetRef();
            Modifier.Attribute = HealingBonus;
            Modifier.ModifierOp = EGameplayModOp::AddBase;
            Modifier.ModifierMagnitude = FScalableFloat(10.0f);
            BonusHandle = ASC->ApplyGameplayEffectToSelf(BonusEffect, 1.0f, ASC->MakeEffectContext());
            if (!TestTrue(TEXT("Bonus GE active"), BonusHandle.IsValid()) ||
                !TestEqual(TEXT("GE leaves bonus Base zero"),
                           ASC->GetNumericAttributeBase(HealingBonus), 0.0f) ||
                !TestEqual(TEXT("GE aggregates bonus Current ten"),
                           ASC->GetNumericAttribute(HealingBonus), 10.0f))
            {
                return false;
            }
        }
        else if (Scenario == EHealingTestScenario::InvalidBonus)
        {
            ASC->SetNumericAttributeBase(HealingBonus, -40.0f);
            TestEqual(TEXT("Finite signed bonus preserved"),
                      ASC->GetNumericAttribute(HealingBonus), -40.0f);
            TestFalse(TEXT("Nonpositive total rejects before montage"), Body->RequestHeal());
            Check(TEXT("Zero total has no side effect"), 40.0f, 3);
            ASC->SetNumericAttributeBase(HealingBonus, 1000.0f);
            TestFalse(TEXT("Total above resource limit rejects"), Body->RequestHeal());
            Check(TEXT("Excess total has no side effect"), 40.0f, 3);
            TestFalse(TEXT("Invalid total owns no Healing tag"),
                      ASC->HasMatchingGameplayTag(ETGameplayTags::State_Healing));

            float Amount = -1.0f;
            ASC->SetNumericAttributeBase(HealingBonus, -39.0f);
            TestTrue(TEXT("Total one accepted by calculation"),
                     Heal->TryGetEffectiveHealAmount(ASC, Amount));
            TestEqual(TEXT("Lower inclusive limit"), Amount, 1.0f);
            ASC->SetNumericAttributeBase(HealingBonus, 960.0f);
            TestTrue(TEXT("Total thousand accepted by calculation"),
                     Heal->TryGetEffectiveHealAmount(ASC, Amount));
            TestEqual(TEXT("Upper inclusive limit"), Amount, 1000.0f);
            TestFalse(TEXT("Missing ASC rejects"), Heal->TryGetEffectiveHealAmount(nullptr, Amount));
            TestEqual(TEXT("Rejected amount cleared"), Amount, 0.0f);
            ASC->SetNumericAttributeBase(HealingBonus, 0.0f);
            // 以下仍走正式Request / Montage / Notify，证明拒绝后可正常恢复。
        }
        if (Scenario == EHealingTestScenario::NormalAndStaleCallbacks)
        {
            Heal->HealMontage = nullptr;
            TestFalse(TEXT("None montage rejects"), Body->RequestHeal());
            Heal->HealMontage = Montage;
            ASC->SetNumericAttributeBase(Health, 100.0f);
            TestFalse(TEXT("Full health rejects"), Body->RequestHeal());
            ASC->SetNumericAttributeBase(Health, 40.0f);
            Body->GetCharacterMovement()->Velocity = FVector(10, 0, 0);
            TestFalse(TEXT("Moving rejects"), Body->RequestHeal());
            Body->GetCharacterMovement()->Velocity = FVector::ZeroVector;
            Body->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
            TestFalse(TEXT("Air rejects"), Body->RequestHeal());
            Body->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
            Check(TEXT("Prechecks"), 40.0f, 3);
            ASC->SetNumericAttributeBase(Stamina, 75.0f);
        }
        if (Scenario == EHealingTestScenario::ExhaustedCharges)
        {
            for (int32 I = 0; I < 3; ++I)
            {
                if (!TestTrue(TEXT("Arrange consumed charge with real GE"),
                              Resource->TryApplyHealing(40.0f)))
                {
                    return false;
                }
                ASC->SetNumericAttributeBase(Health, 40.0f);
            }
            TestFalse(TEXT("Zero charges rejects activation"), Body->RequestHeal());
            Check(TEXT("Exhausted"), 40.0f, 0);
        }
        else
        {
            if (!TestTrue(TEXT("Start heal"), Body->RequestHeal()) ||
                !TestTrue(TEXT("Healing tag owned"),
                          ASC->HasMatchingGameplayTag(ETGameplayTags::State_Healing)))
            {
                return false;
            }
            const int32 FirstID = Heal->ActiveMontageInstanceID;
            // 强持有旧Task与通知身份，仅用于迟到回调负向注入，不替代真实Notify。
            UAnimNotify* Token = Heal->ActiveCommitToken.Get();
            const TStrongObjectPtr<UAbilityTask_PlayMontageAndWait> FirstTask(Heal->MontageTask);
            if (!TestNotNull(TEXT("Started montage task"), FirstTask.Get()) ||
                !TestTrue(TEXT("Actual montage instance"), FirstID != INDEX_NONE))
            {
                return false;
            }
            if (Scenario == EHealingTestScenario::BonusSnapshot)
            {
                TestEqual(TEXT("Accepted cast snapshots fifty"), Heal->ActiveHealAmount, 50.0f);
                TestTrue(TEXT("Remove only owned bonus GE"), ASC->RemoveActiveGameplayEffect(BonusHandle));
                TestEqual(TEXT("Bonus Current restored before notify"),
                          ASC->GetNumericAttribute(HealingBonus), 0.0f);
                TestEqual(TEXT("In-flight snapshot unchanged"), Heal->ActiveHealAmount, 50.0f);
            }
            if (!TestFalse(TEXT("Busy repeat refuses"), Body->RequestHeal()))
            {
                return false;
            }
            TestFalse(TEXT("Attack blocked while Healing"), Body->RequestLightAttack());
            TestFalse(TEXT("Dodge blocked while Healing"), Body->RequestDodge());
            TestFalse(TEXT("Healing is still a busy action"), Body->IsFormalActionIdle());
            if (Scenario == EHealingTestScenario::MovingUpperBody)
            {
                TestTrue(TEXT("Upper-body healing accepts grounded movement"), Body->CanAcceptMovementInput());
                TestFalse(TEXT("Healing still blocks jump and sprint"), Body->CanAcceptLocomotionInput());
                TestEqual(TEXT("Upper-body healing halves maximum walking speed"),
                          Movement->GetMaxSpeed(), WalkSpeed * .5f);
                const FVector Start = Body->GetActorLocation();
                for (int32 Frame = 0; Frame < 18; ++Frame)
                {
                    Body->Move(FInputActionValue(FVector2D(0.0, 1.0)));
                    if (!Fixture.TickTestWorld(.01f))
                    {
                        return false;
                    }
                }
                TestTrue(TEXT("The capsule keeps moving during upper-body healing"),
                         FVector::DistSquared2D(Start, Body->GetActorLocation()) > FMath::Square(10.0));
            }
            else
            {
                TestFalse(TEXT("Legacy full-body healing still blocks move"), Body->CanAcceptMovementInput());
            }
            Heal->HandleHealCommit(Body->GetMesh(), Montage, FirstID,
                                   Token); // Negative early-notify injection.
            Check(TEXT("Before genuine notify"), 40.0f, 3);
            if (Scenario == EHealingTestScenario::CancelBeforeCommit)
            {
                if (!Advance(.20f) ||
                    !TestTrue(TEXT("Precommit hit accepted"), Body->RequestHitReact()) || !Idle())
                {
                    return false;
                }
                Check(TEXT("Precommit cancel"), 40.0f, 3);
            }
            else if (Scenario == EHealingTestScenario::DeathBeforeCommit ||
                     Scenario == EHealingTestScenario::DeathAfterCommit)
            {
                if (Scenario == EHealingTestScenario::DeathAfterCommit &&
                    !Until([Heal]() { return Heal->bCommitAttempted; }, 2.0f))
                {
                    return false;
                }
                const int32 ExpectedCharges =
                    Scenario == EHealingTestScenario::DeathAfterCommit ? 2 : 3;
                ASC->SetNumericAttributeBase(Health, 0.0f);
                TestTrue(TEXT("Death sealed"), Body->IsCombatDead());
                TestFalse(TEXT("Death cancels heal"), Heal->IsActive());
                if (!Advance(1.2f))
                {
                    return false;
                }
                Check(TEXT("Death no late heal or refund"), 0.0f, ExpectedCharges);
            }
            else if (Scenario == EHealingTestScenario::EndPlayBeforeCommit ||
                     Scenario == EHealingTestScenario::EndPlayAfterCommit)
            {
                if (Scenario == EHealingTestScenario::EndPlayAfterCommit &&
                    !Until([Heal]() { return Heal->bCommitAttempted; }, 2.0f))
                {
                    return false;
                }
                Check(TEXT("Before EndPlay"),
                      Scenario == EHealingTestScenario::EndPlayAfterCommit ? 80.0f : 40.0f,
                      Scenario == EHealingTestScenario::EndPlayAfterCommit ? 2 : 3);
                if (!Fixture.EndPlayInTestWorld())
                {
                    Fixture.ForwardErrorMessages(this);
                    return false;
                }
                FirstTask->OnMontageBlendingOut(Montage, false);
                FirstTask->OnMontageEnded(Montage, false);
                TestFalse(TEXT("EndPlay cannot resurrect ability"), Heal->IsActive());
                TestFalse(TEXT("EndPlay clears Healing tag"),
                          ASC->HasMatchingGameplayTag(ETGameplayTags::State_Healing));
                TestTrue(TEXT("Retired task detached"), FirstTask->Ability == nullptr);
                Fixture.ForwardErrorMessages(this);
                if (HasAnyErrors())
                {
                    return false;
                }
                continue;
            }
            else
            {
                // ---- 提交瞬间的拒绝 / 失控 / 满血，以及GE回调同步取消 ----
                FDelegateHandle CancelOnHealth;
                if (Scenario == EHealingTestScenario::PauseBeforeCommit)
                {
                    if (!Advance(.20f))
                    {
                        return false;
                    }
                    APlayerState* Pauser = World->SpawnActor<APlayerState>();
                    if (!TestNotNull(TEXT("Pauser"), Pauser))
                    {
                        return false;
                    }
                    World->GetWorldSettings()->SetPauserPlayerState(Pauser);
                    const double FrozenTime = World->GetTimeSeconds();
                    const float FrozenPosition = Anim->Montage_GetPosition(Montage);
                    // 先完成暂停观测，再恢复World；不吞掉暂停推进失败。
                    const bool bPausedAdvance = Advance(.60f);
                    TestFalse(TEXT("Pause rejects request"), Body->RequestHeal());
                    Heal->HandleHealCommit(Body->GetMesh(), Montage, FirstID, Token);
                    TestEqual(TEXT("Paused clock frozen"), World->GetTimeSeconds(), FrozenTime);
                    TestEqual(TEXT("Paused montage frozen"), Anim->Montage_GetPosition(Montage),
                              FrozenPosition);
                    Check(TEXT("Paused"), 40.0f, 3);
                    World->GetWorldSettings()->SetPauserPlayerState(nullptr);
                    if (!bPausedAdvance)
                    {
                        return false;
                    }
                }
                if (Scenario == EHealingTestScenario::EffectRejectedAtCommit)
                {
                    ASC->GameplayEffectApplicationQueries.Add(
                        FGameplayEffectApplicationQuery::CreateLambda(
                            [](const FActiveGameplayEffectsContainer&, const FGameplayEffectSpec&)
                            { return false; }));
                }
                if (Scenario == EHealingTestScenario::CancelFromHealthCallback)
                {
                    const FGameplayAbilitySpecHandle HealHandle = Body->HealAbilityHandle;
                    CancelOnHealth = ASC->GetGameplayAttributeValueChangeDelegate(Health).AddLambda(
                        [ASC, HealHandle](const FOnAttributeChangeData& Change)
                        {
                            if (Change.NewValue > Change.OldValue)
                            {
                                ASC->CancelAbilityHandle(HealHandle);
                            }
                        });
                }
                if (Scenario == EHealingTestScenario::UnpossessBeforeCommit)
                {
                    PC->UnPossess();
                }
                if (Scenario == EHealingTestScenario::FullHealthBeforeCommit)
                {
                    ASC->SetNumericAttributeBase(Health, 100.0f);
                }
                if (!Until([Heal]() { return Heal->bCommitAttempted || !Heal->IsActive(); }, 2.0f))
                {
                    return false;
                }
                if (Scenario == EHealingTestScenario::EffectRejectedAtCommit ||
                    Scenario == EHealingTestScenario::UnpossessBeforeCommit ||
                    Scenario == EHealingTestScenario::FullHealthBeforeCommit)
                {
                    ASC->GameplayEffectApplicationQueries.Reset();
                    if (!Idle())
                    {
                        return false;
                    }
                    Check(TEXT("Rejected at commit"),
                          Scenario == EHealingTestScenario::FullHealthBeforeCommit ? 100.0f : 40.0f,
                          3);
                }
                else
                {
                    // ---- 真正Montage分支点已提交；重复 / 旧通知不得再次治疗或影响新激活 ----
                    const float ExpectedAfterCommit =
                        Scenario == EHealingTestScenario::BonusSnapshot ? 90.0f : 80.0f;
                    Check(TEXT("One real notify commit"), ExpectedAfterCommit, 2);
                    Heal->HandleHealCommit(Body->GetMesh(), Montage, FirstID, Token);
                    Check(TEXT("Duplicate ignored"), ExpectedAfterCommit, 2);
                    if (Scenario == EHealingTestScenario::NormalAndStaleCallbacks)
                    {
                        TestEqual(TEXT("No Stamina regeneration during Healing"),
                                  ASC->GetNumericAttribute(Stamina), 75.0f);
                        TestFalse(TEXT("No recovery timer during Healing"),
                                  Recovery->IsRecoveryScheduled());
                    }
                    if (Scenario == EHealingTestScenario::CancelAfterCommit &&
                        !TestTrue(TEXT("Postcommit hit accepted"), Body->RequestHitReact()))
                    {
                        return false;
                    }
                    if (Scenario == EHealingTestScenario::CancelFromHealthCallback)
                    {
                        ASC->GetGameplayAttributeValueChangeDelegate(Health).Remove(CancelOnHealth);
                        TestFalse(TEXT("GE callback cancelled action"), Heal->IsActive());
                    }
                    if (!Idle())
                    {
                        return false;
                    }
                    Check(TEXT("Completion or cancel no refund"), ExpectedAfterCommit, 2);
                    if (Scenario == EHealingTestScenario::MovingUpperBody)
                    {
                        TestEqual(TEXT("Normal walking speed resumes after healing"),
                                  Movement->GetMaxSpeed(), WalkSpeed);
                    }
                    TestTrue(TEXT("Ended heal releases ASC montage ownership"),
                             ASC->GetAnimatingAbility() != Heal);
                    if (Scenario == EHealingTestScenario::NormalAndStaleCallbacks ||
                        Scenario == EHealingTestScenario::BonusSnapshot)
                    {
                        ASC->SetNumericAttributeBase(Health, 40.0f);
                        if (!TestTrue(TEXT("A later independent heal can start"),
                                      Body->RequestHeal()))
                        {
                            return false;
                        }
                        TestEqual(TEXT("Next cast reads current bonus"), Heal->ActiveHealAmount, 40.0f);
                        TestTrue(TEXT("New montage instance"),
                                 Heal->ActiveMontageInstanceID != FirstID);
                        Heal->HandleHealCommit(Body->GetMesh(), Montage, FirstID, Token);
                        FirstTask->OnMontageBlendingOut(Montage, false);
                        FirstTask->OnMontageEnded(Montage, false);
                        Check(TEXT("Old notify / task cannot affect new activation"), 40.0f, 2);
                        TestTrue(TEXT("New activation keeps montage ownership"),
                                 Heal->IsActive() && ASC->GetAnimatingAbility() == Heal);
                        if (!Idle())
                        {
                            return false;
                        }
                        Check(TEXT("New actual notify commits independently"), 80.0f, 1);
                    }
                }
            }
        }
        if (!Fixture.EndPlayInTestWorld())
        {
            Fixture.ForwardErrorMessages(this);
            return false;
        }
        // ---- 每个场景结束独立封口，旧Task / Tag不能留给下一次世界 ----
        TestFalse(TEXT("Final no Healing tag"),
                  ASC->HasMatchingGameplayTag(ETGameplayTags::State_Healing));
        TestFalse(TEXT("Final inactive / task released"),
                  Heal->IsActive() || Heal->MontageTask != nullptr);
        Fixture.ForwardErrorMessages(this);
        if (HasAnyErrors())
        {
            return false;
        }
    }
    AddInfo(TEXT("[M2-04B2] Healing.Ability: actual saved montage / notify / GE; pre/post cancel, "
                 "duplicate/old callbacks, pause, rejection, death, EndPlay, possession, "
                 "synchronous cancel, additive bonus snapshot, removal and invalid totals checked."));
    return !HasAnyErrors();
}
#endif
