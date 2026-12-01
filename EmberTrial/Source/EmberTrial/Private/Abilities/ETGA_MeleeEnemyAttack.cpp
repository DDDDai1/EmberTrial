#include "Abilities/ETGA_MeleeEnemyAttack.h"

#include "AI/ETAIController.h"
#include "Animation/AnimMontage.h"
#include "Animation/ETANS_AttackWindow.h"
#include "Animation/ETANS_ComboWindow.h"
#include "Animation/Skeleton.h"
#include "Characters/EmberTrialCharacter.h"
#include "Engine/World.h"

DEFINE_LOG_CATEGORY_STATIC(LogETMeleeEnemyAttack, Log, All);

namespace ETMeleeEnemyAttack
{
bool IsSingleStrikeMontage(const UAnimMontage& Montage)
{
    static const FName DefaultSlot(TEXT("DefaultSlot"));
    const float Length = Montage.GetPlayLength();
    if (Montage.HasRootMotion() || !FMath::IsFinite(Length) || Length <= 0.0f ||
        !FMath::IsNearlyEqual(Montage.RateScale, 1.0f) || !Montage.bEnableAutoBlendOut ||
        Montage.SlotAnimTracks.Num() != 1 || Montage.SlotAnimTracks[0].SlotName != DefaultSlot ||
        Montage.SlotAnimTracks[0].AnimTrack.AnimSegments.Num() != 1 ||
        Montage.CompositeSections.Num() != 1 || !Montage.CompositeSections[0].NextSectionName.IsNone())
    {
        return false;
    }

    const FAnimSegment& Segment = Montage.SlotAnimTracks[0].AnimTrack.AnimSegments[0];
    const UAnimSequenceBase* Clip = Segment.GetAnimReference();
    if (!IsValid(Clip) || Clip->GetSkeleton() != Montage.GetSkeleton() || !Clip->Notifies.IsEmpty() ||
        Segment.LoopingCount != 1 || !FMath::IsNearlyEqual(Segment.AnimPlayRate, 1.0f) ||
        !FMath::IsNearlyEqual(Clip->RateScale, 1.0f))
    {
        return false;
    }

    const float BlendIn = Montage.BlendIn.GetBlendTime();
    const float BlendOutLead = Montage.BlendOutTriggerTime >= 0.0f
        ? Montage.BlendOutTriggerTime
        : Montage.BlendOut.GetBlendTime();
    const UETANS_AttackWindow* AttackWindow = nullptr;
    for (const FAnimNotifyEvent& Event : Montage.Notifies)
    {
        const UAnimNotifyState* State = Event.NotifyStateClass;
        if (!IsValid(State))
        {
            continue;
        }
        if (State->IsA<UETANS_ComboWindow>())
        {
            return false;
        }
        if (const UETANS_AttackWindow* Window = Cast<UETANS_AttackWindow>(State))
        {
            const float Begin = Event.GetTime();
            const float Duration = Event.GetDuration();
            if (AttackWindow || Window->GetClass() != UETANS_AttackWindow::StaticClass() ||
                !Event.IsBranchingPoint() || !FMath::IsNearlyEqual(Event.NotifyTriggerChance, 1.0f) ||
                Event.NotifyFilterType != ENotifyFilterType::NoFiltering ||
                !FMath::IsFinite(Begin) || !FMath::IsFinite(Duration) || !(Begin > BlendIn) ||
                Duration <= 0.0f || !(Begin + Duration < Length - BlendOutLead))
            {
                return false;
            }
            AttackWindow = Window;
        }
    }
    return AttackWindow != nullptr;
}
}

bool UETGA_MeleeEnemyAttack::HasValidAttackSet(const UAnimMontage* QuickMontage) const
{
    return !IsComboEnabled() && IsValid(QuickMontage) && IsValid(HeavyMontage) &&
           QuickMontage != HeavyMontage.Get() && IsValid(QuickMontage->GetSkeleton()) &&
           QuickMontage->GetSkeleton() == HeavyMontage->GetSkeleton() &&
           FMath::IsFinite(HeavyDamage) && HeavyDamage >= 1.0f &&
           FMath::IsFinite(HeavyMaxDistance) && HeavyMaxDistance >= 1.0f &&
           FMath::IsFinite(HeavyCooldown) && HeavyCooldown >= 0.1f &&
           ETMeleeEnemyAttack::IsSingleStrikeMontage(*QuickMontage) &&
           ETMeleeEnemyAttack::IsSingleStrikeMontage(*HeavyMontage);
}

bool UETGA_MeleeEnemyAttack::CanSelectHeavy(double Distance, double Now) const
{
    return bQuickStartedSinceHeavy && Now >= HeavyReadyAt &&
           FMath::IsFinite(Distance) && Distance >= 0.0 && Distance <= HeavyMaxDistance;
}

UAnimMontage* UETGA_MeleeEnemyAttack::SelectOpeningAttack(const AEmberTrialCharacter& Body, float& OutDamage) const
{
    UAnimMontage* QuickMontage = Super::SelectOpeningAttack(Body, OutDamage);
    if (IsComboEnabled())
    {
        return nullptr;
    }
    if (!bQuickStartedSinceHeavy)
    {
        return QuickMontage;
    }

    const UWorld* World = Body.GetWorld();
    const AETAIController* AI = Cast<AETAIController>(Body.GetController());
    const AEmberTrialCharacter* Target = IsValid(AI) ? AI->GetSensedPlayer() : nullptr;
    if (!IsValid(World) || !IsValid(Target) || !Body.CanDealCombatDamageTo(Target))
    {
        return QuickMontage;
    }

    const double Distance = FVector::Dist2D(Body.GetActorLocation(), Target->GetActorLocation());
    if (!CanSelectHeavy(Distance, World->GetTimeSeconds()) || !HasValidAttackSet(QuickMontage))
    {
        return QuickMontage;
    }

    OutDamage = HeavyDamage;
    return HeavyMontage;
}

void UETGA_MeleeEnemyAttack::RecordAttackStart(bool bHeavy, double Now)
{
    bQuickStartedSinceHeavy = !bHeavy;
    if (bHeavy)
    {
        // 世界时间在暂停期间停止。已开始的重击即使被打断，也保留冷却。
        HeavyReadyAt = Now + HeavyCooldown;
    }
}

void UETGA_MeleeEnemyAttack::OnOpeningAttackStarted(const AEmberTrialCharacter& Body, const UAnimMontage& Montage)
{
    const UWorld* World = Body.GetWorld();
    if (!IsValid(World))
    {
        return;
    }

    float QuickDamage = 0.0f;
    const bool bHeavy = &Montage == HeavyMontage.Get() && &Montage != Super::SelectOpeningAttack(Body, QuickDamage);
    RecordAttackStart(bHeavy, World->GetTimeSeconds());
    UE_LOG(LogETMeleeEnemyAttack, Display, TEXT("[M8-01E] Strike Body=%s Move=%s Montage=%s"),
           *GetNameSafe(&Body), bHeavy ? TEXT("Heavy") : TEXT("Quick"), *Montage.GetName());
}
