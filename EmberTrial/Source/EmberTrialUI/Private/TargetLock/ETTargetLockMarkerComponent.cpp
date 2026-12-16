#include "TargetLock/ETTargetLockMarkerComponent.h"
#include "TargetLock/ETTargetMarkerRules.h"
#include "TargetLock/ETTargetLockComponent.h"
#include "Widgets/ETTargetLockMarkerWidget.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Characters/EmberTrialCharacter.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Layout/Geometry.h"

DEFINE_LOG_CATEGORY_STATIC(LogETTargetMarker, Log, All);

namespace ETEnemyMarkers
{
    FBox2D ProjectPlayerHead(APlayerController* PC, const AEmberTrialCharacter& Player)
    {
        const USkeletalMeshComponent* Mesh = Player.GetMesh();
        static const FName HeadBone(TEXT("head"));
        static const FName ChestBone(TEXT("spine_05"));
        if (!IsValid(Mesh) || !Mesh->IsVisible() || !Mesh->DoesSocketExist(HeadBone) ||
            !Mesh->DoesSocketExist(ChestBone)) return FBox2D(ForceInit);

        const FVector Head = Mesh->GetSocketLocation(HeadBone);
        const FVector Chest = Mesh->GetSocketLocation(ChestBone);
        FVector Eye;
        FRotator Rotation;
        PC->GetPlayerViewPoint(Eye, Rotation);
        // 沿相机右向取 1 米作标尺，避免俯视时头颈投影缩短。Pilgrim 兜帽高出头骨约 19.4 cm。
        const FVector Ruler = Head + FRotationMatrix(Rotation).GetUnitAxis(EAxis::Y) * 100.;
        FVector2D HeadScreen, ChestScreen, RulerScreen;
        const auto Project = [PC](const FVector& Point, FVector2D& Screen)
        {
            return !Point.ContainsNaN() &&
                UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(PC, Point, Screen, true) &&
                !Screen.ContainsNaN();
        };
        if (!Project(Head, HeadScreen) || !Project(Chest, ChestScreen) || !Project(Ruler, RulerScreen))
        {
            return FBox2D(ForceInit);
        }
        const double Radius = (RulerScreen - HeadScreen).Size() * .21;
        if (Radius <= 0. || !FMath::IsFinite(Radius)) return FBox2D(ForceInit);
        return ETTargetMarkerRules::HeadBounds(HeadScreen, ChestScreen, Radius);
    }

    bool IsLive(const AEmberTrialCharacter* Body, EETCombatTeam Team)
    {
        return IsValid(Body) && Body->GetCombatTeam() == Team && Body->IsGameplayReady() &&
               !Body->IsCombatDead() && !Body->IsHidden() && !Body->GetActorLocation().ContainsNaN();
    }

    bool HasSight(const UWorld& World, const FVector& Eye, AEmberTrialCharacter* Player,
                  AEmberTrialCharacter* Enemy)
    {
        // A low parapet may hide the centre of a visible enemy. Never trace to a point above the head.
        FCollisionQueryParams Query(SCENE_QUERY_STAT(ETEnemyMarkerSight), false, Player);
        Query.AddIgnoredActor(Enemy);
        const FVector Center = Enemy->GetActorLocation();
        if (!World.LineTraceTestByChannel(Eye, Center, ECC_Visibility, Query)) return true;
        const UCapsuleComponent* Capsule = Enemy->GetCapsuleComponent();
        if (!Capsule) return false;
        const FVector High = Center + FVector::UpVector * (.75 * Capsule->GetScaledCapsuleHalfHeight());
        return !World.LineTraceTestByChannel(Eye, High, ECC_Visibility, Query);
    }
} // namespace ETEnemyMarkers

UETTargetLockMarkerComponent::UETTargetLockMarkerComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bStartWithTickEnabled = false;
    PrimaryComponentTick.bTickEvenWhenPaused = false;
    PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
    bAutoActivate = true;
}

// ---- Controller / Core来源绑定；不修改锁定、不订阅输入、不创建第二份目标身份 ----
void UETTargetLockMarkerComponent::BeginPlay()
{
    Super::BeginPlay();
    APlayerController* PC = Cast<APlayerController>(GetOwner());
    if (!IsValid(PC) || !PC->IsLocalController() || !PC->GetLocalPlayer())
    {
        SetRefreshEnabled(false);
        return;
    }
    BoundController = PC;
    UETTargetLockComponent* Lock = PC->FindComponentByClass<UETTargetLockComponent>();
    if (!IsValid(Lock))
    {
        UE_LOG(LogETTargetMarker, Warning, TEXT("[M2-06B1] Missing Core TargetLock Owner=%s"),
               *GetNameSafe(PC));
        return;
    }
    BoundLock = Lock;
    TargetChangedHandle = Lock->OnTargetChanged.AddUObject(this, &ThisClass::HandleTargetChanged);
    RebuildMarkerWidget();
}

void UETTargetLockMarkerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    bEndingPlay = true;
    ArenaTarget.Reset();
    if (UETTargetLockComponent* Lock = BoundLock.Get())
    {
        Lock->OnTargetChanged.Remove(TargetChangedHandle);
    }
    TargetChangedHandle.Reset();
    BoundLock.Reset();
    RemoveMarkerWidget();
    BoundController.Reset();
    Super::EndPlay(EndPlayReason);
}

void UETTargetLockMarkerComponent::Activate(bool bReset)
{
    Super::Activate(bReset);
    RefreshPresentation();
}

void UETTargetLockMarkerComponent::Deactivate()
{
    Super::Deactivate();
    RefreshPresentation();
}

void UETTargetLockMarkerComponent::SetHUDSuppressed(bool bSuppressed)
{
    if (bHUDSuppressed == bSuppressed) return;
    bHUDSuppressed = bSuppressed;
    RefreshPresentation();
}

void UETTargetLockMarkerComponent::SetArenaTarget(AEmberTrialCharacter* Target)
{
    ArenaTarget = Target;
    RefreshPresentation();
}

// ---- View重建只释放显示资源；Core目标 / 维持Timer不受影响 ----
void UETTargetLockMarkerComponent::RebuildMarkerWidget()
{
    if (!HasBegunPlay() || bEndingPlay)
    {
        return;
    }
    RemoveMarkerWidget();
    APlayerController* PC = BoundController.Get();
    if (!IsValid(PC) || !PC->GetLocalPlayer() || !BoundLock.IsValid() || !MarkerWidgetClass)
    {
        UE_LOG(LogETTargetMarker, Warning,
               TEXT("[M2-06B1] Cannot create marker: local source or MarkerWidgetClass missing"));
        return;
    }
    MarkerWidget = CreateWidget<UETTargetLockMarkerWidget>(PC, MarkerWidgetClass);
    if (!MarkerWidget || !MarkerWidget->AddToPlayerScreen(0))
    {
        UE_LOG(LogETTargetMarker, Warning, TEXT("[M2-06B1] Marker AddToPlayerScreen failed"));
        RemoveMarkerWidget();
        return;
    }
    if (!MarkerWidget->HasValidMarkerLayout())
    {
        UE_LOG(LogETTargetMarker, Warning,
               TEXT("[M2-06B1] LockMarker must be a Border directly inside the root Canvas"));
        RemoveMarkerWidget();
        return;
    }
    bViewAttached = true;
    VisibilityChangedHandle = MarkerWidget->OnNativeVisibilityChanged.AddUObject(
        this, &ThisClass::HandleWidgetVisibility);
    DestructHandle =
        MarkerWidget->OnNativeDestruct.AddUObject(this, &ThisClass::HandleWidgetDestruct);
    UE_LOG(LogETTargetMarker, Display, TEXT("[M2-06B1] View created Widget=%s"),
           *GetNameSafe(MarkerWidget.Get()));
    RefreshPresentation();
}

void UETTargetLockMarkerComponent::RemoveMarkerWidget()
{
    bViewAttached = false;
    StopPresentation();
    UETTargetLockMarkerWidget* Previous = MarkerWidget.Get();
    MarkerWidget = nullptr;
    if (IsValid(Previous))
    {
        Previous->OnNativeVisibilityChanged.Remove(VisibilityChangedHandle);
        Previous->OnNativeDestruct.Remove(DestructHandle);
        UE_LOG(LogETTargetMarker, Display, TEXT("[M2-06B1] View removed Widget=%s"),
               *GetNameSafe(Previous));
        Previous->RemoveFromParent();
    }
    VisibilityChangedHandle.Reset();
    DestructHandle.Reset();
}

// ---- 投影更新资格；屏幕外只隐藏子控件，仍需更新才能在转回镜头后重新出现 ----
bool UETTargetLockMarkerComponent::HasValidSettings() const
{
    return FMath::IsFinite(HeightOffset) && HeightOffset >= 0.0f && HeightOffset <= 200.0f &&
           FMath::IsFinite(ScreenInset) && ScreenInset >= 12.0f && ScreenInset <= 200.0f;
}

bool UETTargetLockMarkerComponent::CanRefresh() const
{
    APlayerController* PC = BoundController.Get();
    UETTargetLockComponent* Lock = BoundLock.Get();
    UWorld* World = GetWorld();
    return HasBegunPlay() && !bEndingPlay && IsActive() && HasValidSettings() && IsValid(World) &&
           !World->bIsTearingDown && IsValid(PC) && PC->IsLocalController() &&
           PC->GetLocalPlayer() && IsValid(Lock) && Lock->GetOwner() == PC &&
           !bHUDSuppressed && bViewAttached &&
           IsValid(MarkerWidget.Get()) && MarkerWidget->IsInViewport() && MarkerWidget->IsVisible();
}

void UETTargetLockMarkerComponent::SetRefreshEnabled(bool bEnabled)
{
    if (IsComponentTickEnabled() != bEnabled)
    {
        SetComponentTickEnabled(bEnabled);
        UE_LOG(LogETTargetMarker, Verbose, TEXT("[M2-06B1] Projection refresh Owner=%s Active=%d"),
               *GetNameSafe(GetOwner()), bEnabled ? 1 : 0);
    }
}

void UETTargetLockMarkerComponent::RefreshPresentation()
{
    if (!CanRefresh())
    {
        StopPresentation();
        return;
    }
    FTimerManager& Timers = GetWorld()->GetTimerManager();
    if (!Timers.IsTimerActive(ScanTimer))
    {
        FTimerManagerTimerParameters Options;
        Options.bLoop = true;
        Options.bMaxOncePerFrame = true;
        Timers.SetTimer(ScanTimer, this, &ThisClass::ScanNearby, ETTargetMarkerRules::ScanInterval,
                        Options);
    }
    ScanNearby();
    if (IsComponentTickEnabled()) UpdateMarkerFrame();
}

void UETTargetLockMarkerComponent::StopPresentation()
{
    if (UWorld* World = GetWorld()) World->GetTimerManager().ClearTimer(ScanTimer);
    SetRefreshEnabled(false);
    // A pause at 9.5 m must not erase the distance hysteresis of an already visible enemy.
    if (!bHUDSuppressed || bEndingPlay || !IsActive())
    {
        ScannedPlayer.Reset();
        Nearby.Reset();
    }
    VisibleTargets.Reset();
    if (IsValid(MarkerWidget.Get()))
    {
        MarkerWidget->ApplyMarkerFrame(false, FVector2D::ZeroVector);
    }
}

// 只在游戏时间的低频查询中找敌人和验证遮挡。近战与远程可同时显示，但不抢 Core 锁定。
void UETTargetLockMarkerComponent::ScanNearby()
{
    if (!CanRefresh())
    {
        StopPresentation();
        return;
    }
    VisibleTargets.Reset();
    APlayerController* PC = BoundController.Get();
    AEmberTrialCharacter* Player = Cast<AEmberTrialCharacter>(PC->GetPawn());
    if (!ETEnemyMarkers::IsLive(Player, EETCombatTeam::Player))
    {
        ScannedPlayer.Reset();
        Nearby.Reset();
        SetRefreshEnabled(false);
        MarkerWidget->ApplyMarkerFrame(false, FVector2D::ZeroVector);
        return;
    }
    if (ScannedPlayer.Get() != Player)
    {
        Nearby.Reset();
        ScannedPlayer = Player;
    }
    FVector Eye;
    FRotator EyeRotation;
    PC->GetPlayerViewPoint(Eye, EyeRotation);
    UWorld* World = GetWorld();
    AEmberTrialCharacter* Locked = BoundLock->GetLockedTarget();
    const FVector Origin = Player->GetActorLocation();
    TArray<FOverlapResult> Hits;
    World->OverlapMultiByObjectType(Hits, Origin, FQuat::Identity,
        FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(ETTargetMarkerRules::ExitDistance),
        FCollisionQueryParams(SCENE_QUERY_STAT(ETEnemyMarkerNearby), false, Player));

    TArray<AEmberTrialCharacter*, TInlineAllocator<4>> Found;
    for (const FOverlapResult& Hit : Hits)
    {
        AEmberTrialCharacter* Enemy = Cast<AEmberTrialCharacter>(Hit.GetActor());
        if (!ETEnemyMarkers::IsLive(Enemy, EETCombatTeam::Enemy) || Enemy == ArenaTarget.Get()) continue;
        const double DistanceSq = FVector::DistSquared(Origin, Enemy->GetActorLocation());
        if (ETTargetMarkerRules::IsNearby(DistanceSq, Nearby.Contains(Enemy)))
        {
            Found.AddUnique(Enemy);
        }
    }
    // Reserve the diamond and its bar before laying out the rest. A distant lock never raises the
    // enter radius after unlocking. Actor order is stable even if physics reports shapes in reverse.
    auto AddVisible = [&](AEmberTrialCharacter* Enemy)
    {
        if (!Eye.ContainsNaN() && ETEnemyMarkers::HasSight(*World, Eye, Player, Enemy))
        {
            VisibleTargets.Add(Enemy);
        }
    };
    if (ETEnemyMarkers::IsLive(Locked, EETCombatTeam::Enemy)) AddVisible(Locked);
    Found.Sort([](const AEmberTrialCharacter& A, const AEmberTrialCharacter& B)
    {
        return A.GetUniqueID() < B.GetUniqueID();
    });
    Nearby.Reset(Found.Num());
    for (AEmberTrialCharacter* Enemy : Found)
    {
        Nearby.Add(Enemy);
        if (Enemy != Locked) AddVisible(Enemy);
    }
    SetRefreshEnabled(!VisibleTargets.IsEmpty());
    if (VisibleTargets.IsEmpty()) MarkerWidget->ApplyMarkerFrame(false, FVector2D::ZeroVector);
}

void UETTargetLockMarkerComponent::TickComponent(float DeltaTime, ELevelTick TickType,
                                                 FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    UpdateMarkerFrame();
}

void UETTargetLockMarkerComponent::UpdateMarkerFrame()
{
    if (!CanRefresh())
    {
        StopPresentation();
        return;
    }
    APlayerController* PC = BoundController.Get();
    if (VisibleTargets.IsEmpty() || ScannedPlayer.Get() != PC->GetPawn() ||
        !ETEnemyMarkers::IsLive(ScannedPlayer.Get(), EETCombatTeam::Player))
    {
        MarkerWidget->ApplyMarkerFrame(false, FVector2D::ZeroVector);
        SetRefreshEnabled(false);
        return;
    }
    const AEmberTrialCharacter* Locked = BoundLock->GetLockedTarget();
    const FVector2D Size = UWidgetLayoutLibrary::GetPlayerScreenWidgetGeometry(PC).GetLocalSize();
    // Only project the foreground if there is a bar to draw. Share it for all enemies this frame.
    FBox2D PlayerHead(ForceInit);
    bool bProjectedHead = false;
    bool bShowLock = false;
    FVector2D LockPosition = FVector2D::ZeroVector;
    TArray<FBox2D, TInlineAllocator<4>> Occupied;
    TArray<FETEnemyVitalBar, TInlineAllocator<4>> Bars;
    for (const auto& WeakEnemy : VisibleTargets)
    {
        const AEmberTrialCharacter* Enemy = WeakEnemy.Get();
        if (!ETEnemyMarkers::IsLive(Enemy, EETCombatTeam::Enemy)) continue;
        const UCapsuleComponent* Capsule = Enemy->GetCapsuleComponent();
        const float HalfHeight = Capsule ? Capsule->GetScaledCapsuleHalfHeight() : 0.f;
        const FVector Anchor = Enemy->GetActorLocation() + FVector::UpVector * (HalfHeight + HeightOffset);
        FVector2D Position = FVector2D::ZeroVector;
        const bool bProjected = !Anchor.ContainsNaN() &&
            UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(PC, Anchor, Position, true);
        if (!ETTargetMarkerRules::ShouldShow(bProjected, Position, Size, ScreenInset)) continue;
        const bool bLocked = Enemy == Locked;
        if (bLocked)
        {
            bShowLock = true;
            LockPosition = Position;
            Occupied.Emplace(Position - FVector2D(13., 13.), Position + FVector2D(13., 13.));
        }
        if (Enemy == ArenaTarget.Get()) continue;
        float Health, MaxHealth;
        FBox2D Rect;
        if (!Enemy->GetGameplayHealthSnapshot(Health, MaxHealth) ||
            !FMath::IsFinite(Health) || !FMath::IsFinite(MaxHealth) || Health <= 0.f || MaxHealth <= 0.f)
        {
            continue;
        }
        if (!bProjectedHead)
        {
            bProjectedHead = true;
            PlayerHead = ETEnemyMarkers::ProjectPlayerHead(PC, *ScannedPlayer.Get());
        }
        if (!ETTargetMarkerRules::PlaceBar(Position, Size, bLocked, Occupied, Rect,
                                           PlayerHead.bIsValid ? &PlayerHead : nullptr)) continue;
        float Poise, MaxPoise;
        const bool bHasPoise = Enemy->GetGameplayPoiseSnapshot(Poise, MaxPoise) &&
            FMath::IsFinite(Poise) && FMath::IsFinite(MaxPoise) && MaxPoise > 0.f;
        const float PoiseFraction = bHasPoise ? FMath::Clamp(Poise / MaxPoise, 0.f, 1.f) : -1.f;
        Occupied.Add(Rect);
        Bars.Add(FETEnemyVitalBar{Rect.Min, static_cast<float>(Rect.GetSize().X),
                                 FMath::Min(Health / MaxHealth, 1.f), PoiseFraction});
    }
    MarkerWidget->ApplyMarkerFrame(bShowLock, LockPosition, Bars);
}

void UETTargetLockMarkerComponent::HandleTargetChanged(AEmberTrialCharacter* Previous,
                                                       AEmberTrialCharacter* Current)
{
    (void)Previous;
    (void)Current;
    RefreshPresentation();
}

void UETTargetLockMarkerComponent::HandleWidgetVisibility(ESlateVisibility Visibility)
{
    (void)Visibility;
    RefreshPresentation();
}

void UETTargetLockMarkerComponent::HandleWidgetDestruct(UUserWidget* Widget)
{
    if (Widget == MarkerWidget.Get())
    {
        bViewAttached = false;
        StopPresentation();
    }
}
