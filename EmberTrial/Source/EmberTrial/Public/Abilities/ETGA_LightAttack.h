#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "TimerManager.h"
#include "ETGA_LightAttack.generated.h"

class AEmberTrialCharacter;
class UAnimInstance;
class UAnimMontage;
class UAnimNotifyState;
class UAnimSequenceBase;
class USkeletalMeshComponent;
class UETCombatTraceComponent;
class UAbilityTask_PlayMontageAndWait;
class UGameplayEffect;
class USoundBase;
struct FHitResult;
struct FAnimMontageInstance;

// 后续段只配置Montage和倍率；第一段沿用AttackMontage，避免两处配置首段。
USTRUCT(BlueprintType)
struct EMBERTRIAL_API FETLightAttackStage
{
    GENERATED_BODY()

    UPROPERTY(EditDefaultsOnly, Category = "Combo")
    TObjectPtr<UAnimMontage> Montage = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "Combo", meta = (ClampMin = "0.01"))
    float DamageMultiplier = 1.0f;
};

// 同一Ability拥有整条攻击链，段间不释放Attacking；敌人复用单段路径。
UCLASS(Blueprintable)
class EMBERTRIAL_API UETGA_LightAttack : public UGameplayAbility
{
    GENERATED_BODY()

public:
    // 只读配置供装备预检；不授予能力、不改变当前连段的已捕获快照。
    float GetBaseAttackDamage() const { return AttackDamage; }
    bool IsDamageBonusValid(float Bonus) const;

    UETGA_LightAttack();
    bool IsComboEnabled() const
    {
        return bEnableCombo;
    }
    bool HasValidComboConfiguration() const;
    // 同时供真实段启动和数值专项使用，结果必须有限且为正。
    static bool TryCalculateStageDamage(float BaseDamage, float Bonus, float Multiplier,
                                        float& OutDamage);
    // 输入只更新一个有世界时间期限的槽位，不为连点建立队列。
    bool TryBufferComboInput();
    bool CanCancelIntoDodge() const;
    // Only the current, ASC-owned stage instance can hand off animation root motion.
    bool OwnsActiveStageRootMotion(const UAnimInstance& Anim) const;
    void HandleComboWindow(USkeletalMeshComponent* Mesh, UAnimSequenceBase* Animation,
                           int32 MontageInstanceID, UAnimNotifyState* WindowToken, bool bOpen);

protected:
    // The selected montage and damage are captured once for the current activation.
    virtual UAnimMontage* SelectOpeningAttack(const AEmberTrialCharacter& Body, float& OutDamage) const;
    virtual void OnOpeningAttackStarted(const AEmberTrialCharacter&, const UAnimMontage&) {}

    virtual bool CanActivateAbility(
        const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
        const FGameplayTagContainer* SourceTags = nullptr,
        const FGameplayTagContainer* TargetTags = nullptr,
        FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;
    virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                 const FGameplayAbilityActorInfo* ActorInfo,
                                 const FGameplayAbilityActivationInfo ActivationInfo,
                                 const FGameplayEventData* TriggerEventData) override;
    virtual void EndAbility(const FGameplayAbilitySpecHandle Handle,
                            const FGameplayAbilityActorInfo* ActorInfo,
                            const FGameplayAbilityActivationInfo ActivationInfo,
                            bool bReplicateEndAbility, bool bWasCancelled) override;

private:
    friend class FETLightComboFlowTest;
    friend class FETLightComboCancelTest;

    // 静态配置：动作 / 伤害契约与玩家三段开关。
    UPROPERTY(EditDefaultsOnly, Category = "EmberTrial|Attack")
    TObjectPtr<UAnimMontage> AttackMontage;
    /** Maximum approach speed for AI attacks. Grounded player attacks take over locomotion. */
    UPROPERTY(EditDefaultsOnly, Category = "EmberTrial|Attack",
              meta = (ClampMin = "0.0", Units = "cm/s"))
    float AttackMaxHorizontalSpeed = 3.0f;
    UPROPERTY(EditDefaultsOnly, Category = "EmberTrial|Attack")
    TSubclassOf<UGameplayEffect> DamageEffectClass;
    UPROPERTY(EditDefaultsOnly, Category = "EmberTrial|Attack", meta = (ClampMin = "0.0"))
    float AttackDamage = 25.0f;

    // Optional presentation for confirmed damage in any stage of this ability.
    UPROPERTY(EditDefaultsOnly, Category = "EmberTrial|Audio")
    TObjectPtr<USoundBase> ConfirmedHitSound;

    UPROPERTY(EditDefaultsOnly, Category = "EmberTrial|Combo")
    bool bEnableCombo = false;
    // Exactly two follow-ups when enabled. AttackMontage remains stage one.
    UPROPERTY(EditDefaultsOnly, Category = "EmberTrial|Combo",
              meta = (EditCondition = "bEnableCombo"))
    TArray<FETLightAttackStage> ComboFollowUps;
    UPROPERTY(EditDefaultsOnly, Category = "EmberTrial|Combo",
              meta = (EditCondition = "bEnableCombo", ClampMin = "0.05", ClampMax = "0.50",
                      Units = "s"))
    float ComboBufferSeconds = 0.25f;

    // 激活快照和当前段资源；结束不回写蓝图默认值。
    UPROPERTY(Transient)
    TArray<FETLightAttackStage> RuntimeStages;
    UPROPERTY(Transient)
    TObjectPtr<UAbilityTask_PlayMontageAndWait> MontageTask;
    UPROPERTY(Transient)
    TObjectPtr<UAnimMontage> ActiveMontage;

    TWeakObjectPtr<UETCombatTraceComponent> ActiveTrace;
    TWeakObjectPtr<UAnimNotifyState> ActiveComboWindow;
    FDelegateHandle TraceHitHandle;
    FTimerHandle TransitionTimer;
    // A brief, montage-local contact accent, once per stage even against a group.
    FTimerHandle ContactTimer;
    float PreContactRate = 0.0f;
    bool bContactPlayed = false;
    // 三层身份分别拒绝旧命中、旧激活与旧段回调，不可合为一个序号。
    uint32 ActiveTraceSerial = 0;
    uint32 ActivationSerial = 0;
    uint32 StageSerial = 0;
    int32 ActiveStageIndex = INDEX_NONE;
    int32 ActiveMontageInstanceID = INDEX_NONE;
    float ActiveStageDamage = 0.0f;
    // 仅本次整链的快照；ClearStageResources不清，EndAbility在Super前清。
    float ActiveBaseAttackDamage = 0.0f;
    float ActiveLightAttackBonus = 0.0f;
    // 输入 / 窗口状态与推进重入保护，只在当前激活内有效。
    // In montage seconds. A confirmed impact must not consume the player's combo buffer.
    float BufferedUntilPosition = 0.0f;
    bool bHasBufferedInput = false;
    bool bComboWindowOpen = false;
    bool bComboWindowPassed = false;
    bool bTransitionPending = false;
    bool bStartingStage = false;
    bool bEndingAttack = false;

    // 查询与推进不对外暴露内部状态；两个玩家请求共用同一身份门控。
    const FAnimMontageInstance* FindPlayerStageMontageInstance() const;
    bool HasValidDamageConfiguration() const;
    bool TryCaptureDamageBonus(const AEmberTrialCharacter* Body, float& OutBonus) const;
    bool HasNextStage() const;
    bool CanAcceptComboInput(float* OutPosition = nullptr) const;
    bool StartStage(int32 Index);
    void ClearBufferedInput();
    void ClearStageResources();
    void TryConsumeBufferedInput();
    void HandleQueuedTransition(uint32 ExpectedActivation, uint32 ExpectedStage);
    void HandleTraceHit(uint32 Serial, const FHitResult& Hit);
    void AccentContact(AEmberTrialCharacter& Source);
    void RestoreContactRate();
    UFUNCTION()
    void HandleMontageCompleted();
    UFUNCTION()
    void HandleMontageAborted();
};
