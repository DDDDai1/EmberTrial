#include "Combat/ETRangedShot.h"

#include "Characters/EmberTrialCharacter.h"
#include "CollisionQueryParams.h"
#include "Combat/ETCombatDamage.h"
#include "Combat/ETCombatProjectile.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameplayEffect.h"

DEFINE_LOG_CATEGORY_STATIC(LogETRangedShot, Log, All);

namespace
{
    bool IsReadyRangedShotBody(const AEmberTrialCharacter* Body)
    {
        float Health = 0.0f;
        float MaxHealth = 0.0f;
        return IsValid(Body) && !Body->IsActorBeingDestroyed() && !Body->IsCombatDead() &&
               Body->GetGameplayHealthSnapshot(Health, MaxHealth) &&
               FMath::IsFinite(Health) && FMath::IsFinite(MaxHealth) &&
               Health > 0.0f && MaxHealth >= 1.0f && Health <= MaxHealth;
    }
}

bool ETRangedShot::CanAimAt(const AEmberTrialCharacter& Source, const AEmberTrialCharacter& Target,
                            const FETRangedShotConfig& Config)
{
    const UWorld* World = Source.GetWorld();
    const FVector Origin = Source.GetActorLocation();
    const FVector Aim = Target.GetActorLocation();
    const double DistanceSquared = FVector::DistSquared(Origin, Aim);
    if (!World || World != Target.GetWorld() || !FMath::IsFinite(DistanceSquared) ||
        !FMath::IsFinite(Config.MinRange) || !FMath::IsFinite(Config.MaxRange) ||
        Config.MinRange < 1.0f || Config.MaxRange < Config.MinRange ||
        DistanceSquared < FMath::Square(static_cast<double>(Config.MinRange)) ||
        DistanceSquared > FMath::Square(static_cast<double>(Config.MaxRange)))
    {
        return false;
    }

    FCollisionQueryParams Query(SCENE_QUERY_STAT(ETRangedShotSight), false, &Source);
    Query.AddIgnoredActor(&Target);
    return !World->LineTraceTestByChannel(Origin, Aim, ECC_Visibility, Query);
}

AETCombatProjectile* ETRangedShot::TryFire(
    AEmberTrialCharacter* Source, AEmberTrialCharacter* Target,
    const FETRangedShotConfig& Config, float AbilityLevel)
{
    if (!IsReadyRangedShotBody(Source) || !IsReadyRangedShotBody(Target) ||
        !Source->HasAuthority() || Source->GetCombatTeam() != EETCombatTeam::Enemy ||
        !Source->CanDealCombatDamageTo(Target))
    {
        return nullptr;
    }

    UWorld* World = Source->GetWorld();
    UClass* ProjectileClass = Config.ProjectileClass.Get();
    if (!World || World != Target->GetWorld() || !World->HasBegunPlay() || World->IsPaused() ||
        !IsValid(ProjectileClass) || ProjectileClass->HasAnyClassFlags(CLASS_Abstract) ||
        !ETCombatDamage::IsValidConfiguration(Config.DamageEffectClass, Config.Damage) ||
        !FMath::IsFinite(AbilityLevel) || AbilityLevel <= 0.0f)
    {
        return nullptr;
    }

    if (!CanAimAt(*Source, *Target, Config))
    {
        return nullptr;
    }

    const FName LaunchSocket = Config.LaunchSocket;
    FVector Origin = Source->GetActorLocation();
    if (!LaunchSocket.IsNone())
    {
        const USkeletalMeshComponent* Mesh = Source->GetMesh();
        if (!IsValid(Mesh) || !Mesh->DoesSocketExist(LaunchSocket))
        {
            return nullptr;
        }

        Origin = Mesh->GetSocketLocation(LaunchSocket);
        // A focus may project beyond the palm. Sample it once at release, before either
        // visibility test. Other outfits, unrelated sockets and bare hands stay compatible.
        static const FName CastOriginTag(TEXT("ET.CastOrigin"));
        for (const USceneComponent* Child : Mesh->GetAttachChildren())
        {
            if (IsValid(Child) && Child->IsRegistered() && Child->GetOwner() == Source &&
                Child->GetAttachSocketName() == LaunchSocket && Child->ComponentHasTag(CastOriginTag))
            {
                Origin = Child->GetComponentLocation();
                break;
            }
        }
        FCollisionQueryParams Query(SCENE_QUERY_STAT(ETRangedShotSocketSight), false, Source);
        Query.AddIgnoredActor(Target);
        // 挂点可能在模型前方，防止手部穿过遮挡物时越墙发射。
        if (Origin.ContainsNaN() ||
            World->LineTraceTestByChannel(Source->GetActorLocation(), Origin, ECC_Visibility, Query) ||
            World->LineTraceTestByChannel(Origin, Target->GetActorLocation(), ECC_Visibility, Query))
        {
            return nullptr;
        }
    }

    // SpawnActor会执行BeginPlay。先快照发射参数，避免同步回调修改配置。
    const TSubclassOf<UGameplayEffect> DamageEffectClass = Config.DamageEffectClass;
    const float Damage = Config.Damage;
    const FVector Delta = Target->GetActorLocation() - Origin;
    const FVector Direction = Delta.GetSafeNormal();
    if (Direction.IsNearlyZero())
    {
        return nullptr;
    }
    const TWeakObjectPtr<AEmberTrialCharacter> WeakSource(Source);
    const TWeakObjectPtr<AEmberTrialCharacter> WeakTarget(Target);

    FActorSpawnParameters Spawn;
    Spawn.Owner = Source;
    Spawn.Instigator = Source;
    Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    AETCombatProjectile* Shot = World->SpawnActor<AETCombatProjectile>(
        ProjectileClass, Origin, Direction.Rotation(), Spawn);
    if (!IsValid(Shot))
    {
        return nullptr;
    }

    AEmberTrialCharacter* LiveSource = WeakSource.Get();
    AEmberTrialCharacter* LiveTarget = WeakTarget.Get();
    if (!IsReadyRangedShotBody(LiveSource) || !IsReadyRangedShotBody(LiveTarget) ||
        !LiveSource->CanDealCombatDamageTo(LiveTarget) ||
        !Shot->TryLaunchDamage(LiveSource, Direction, DamageEffectClass, Damage, AbilityLevel) ||
        !IsValid(Shot) || Shot->IsActorBeingDestroyed())
    {
        if (IsValid(Shot) && !Shot->IsActorBeingDestroyed())
        {
            Shot->Destroy();
        }
        return nullptr;
    }

    UE_LOG(LogETRangedShot, Display,
           TEXT("[M4-01C1] Fired Source=%s Target=%s Projectile=%s Distance=%.1f Damage=%.1f Socket=%s Origin=%s"),
           *GetNameSafe(LiveSource), *GetNameSafe(LiveTarget), *GetNameSafe(Shot),
           Delta.Size(), Damage, *LaunchSocket.ToString(), *Origin.ToCompactString());
    return Shot;
}
