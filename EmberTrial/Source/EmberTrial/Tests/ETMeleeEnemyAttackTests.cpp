#if WITH_DEV_AUTOMATION_TESTS

#include "Abilities/ETGA_MeleeEnemyAttack.h"

#include "Misc/AutomationTest.h"
#include <limits>

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FETMeleeEnemyAttackSelectionTest, "EmberTrial.M8.MeleeEnemy.AttackSelection",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FETMeleeEnemyAttackSelectionTest::RunTest(const FString& Parameters)
{
    UETGA_MeleeEnemyAttack* Attack = NewObject<UETGA_MeleeEnemyAttack>();
    UETGA_MeleeEnemyAttack* OtherEnemy = NewObject<UETGA_MeleeEnemyAttack>();
    const double Range = Attack->HeavyMaxDistance;
    const double NaN = std::numeric_limits<double>::quiet_NaN();

    TestFalse(TEXT("First successful start must be quick"), Attack->CanSelectHeavy(Range, 10.0));
    TestFalse(TEXT("Missing montages cannot pass validation"), Attack->HasValidAttackSet(nullptr));

    Attack->RecordAttackStart(false, 10.0);
    TestTrue(TEXT("Quick start unlocks heavy at the distance boundary"), Attack->CanSelectHeavy(Range, 10.0));
    TestFalse(TEXT("Out of range falls back to quick"), Attack->CanSelectHeavy(Range + 0.1, 10.0));
    TestFalse(TEXT("Non-finite distance is rejected"), Attack->CanSelectHeavy(NaN, 10.0));
    TestTrue(TEXT("Repeated preflight does not consume heavy"), Attack->CanSelectHeavy(Range, 10.0));
    TestFalse(TEXT("Another enemy keeps its own opening order"), OtherEnemy->CanSelectHeavy(Range, 10.0));

    Attack->RecordAttackStart(true, 10.0);
    const double ReadyAt = 10.0 + Attack->HeavyCooldown;
    TestFalse(TEXT("Heavy still requires a quick start after cooldown"), Attack->CanSelectHeavy(Range, ReadyAt));
    Attack->RecordAttackStart(false, 11.0);
    TestFalse(TEXT("Quick does not clear active heavy cooldown"), Attack->CanSelectHeavy(Range, ReadyAt - 0.01));
    TestTrue(TEXT("Heavy is eligible at the cooldown boundary"), Attack->CanSelectHeavy(Range, ReadyAt));
    return !HasAnyErrors();
}

#endif
