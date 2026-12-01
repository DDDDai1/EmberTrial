#pragma once

#include "Abilities/ETGA_LightAttack.h"
#include "ETGA_MeleeEnemyAttack.generated.h"

/** 单段近战能力。继承的 Attack Montage / Attack Damage 对应快击。 */
UCLASS()
class EMBERTRIAL_API UETGA_MeleeEnemyAttack : public UETGA_LightAttack
{
    GENERATED_BODY()

public:
    bool HasValidAttackSet(const UAnimMontage* QuickMontage) const;

protected:
    virtual UAnimMontage* SelectOpeningAttack(const AEmberTrialCharacter& Body, float& OutDamage) const override;
    virtual void OnOpeningAttackStarted(const AEmberTrialCharacter& Body, const UAnimMontage& Montage) override;

private:
    friend class FETMeleeEnemyAttackSelectionTest;

    UPROPERTY(EditDefaultsOnly, Category = "EmberTrial|Melee Enemy Attack")
    TObjectPtr<UAnimMontage> HeavyMontage;

    UPROPERTY(EditDefaultsOnly, Category = "EmberTrial|Melee Enemy Attack", meta = (ClampMin = "1.0"))
    float HeavyDamage = 16.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EmberTrial|Melee Enemy Attack", meta = (ClampMin = "1.0", Units = "cm"))
    float HeavyMaxDistance = 100.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EmberTrial|Melee Enemy Attack", meta = (ClampMin = "0.1", Units = "s"))
    float HeavyCooldown = 2.5f;

    // 每个身体持有自己的出招状态。只在 Montage 成功开始后写入。
    bool bQuickStartedSinceHeavy = false;
    double HeavyReadyAt = 0.0;

    bool CanSelectHeavy(double Distance, double Now) const;
    void RecordAttackStart(bool bHeavy, double Now);
};
