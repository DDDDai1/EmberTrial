#include "Widgets/ETRelicAltarPromptWidget.h"

#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Characters/EmberTrialCharacter.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/CapsuleComponent.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Interaction/ETRelicAltar.h"
#include "Interaction/ETRelicAltarSubsystem.h"
#include "TargetLock/ETTargetMarkerRules.h"

namespace
{
    constexpr double AltarKeyHalfWidth = 23.;
    constexpr double AltarKeyHalfHeight = 21.;

    void RaiseKeyAbovePlayer(APlayerController* PC, const AEmberTrialCharacter* Player, FVector2D& Key)
    {
        // 用角色胶囊的屏幕轮廓避开背部。始终对准祭坛中心，转到侧面时平滑回落。
        const UCapsuleComponent* Capsule = Player->GetCapsuleComponent();
        const double HalfHeight = Capsule->GetScaledCapsuleHalfHeight();
        const FVector Centre = Capsule->GetComponentLocation();
        const FVector Up = FVector::UpVector * HalfHeight;
        FVector2D Top, Bottom;
        if (HalfHeight <= 0. ||
            !UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(PC, Centre + Up, Top, true) ||
            !UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(PC, Centre - Up, Bottom, true) ||
            Key.Y > Bottom.Y + AltarKeyHalfHeight)
        {
            return;
        }
        const double Radius = FMath::Abs(Bottom.Y - Top.Y) * Capsule->GetScaledCapsuleRadius() / (2. * HalfHeight);
        const double Distance = FMath::Abs(Key.X - (Top.X + Bottom.X) * 0.5);
        const double Blend = FMath::SmoothStep(Radius * 0.5, Radius + AltarKeyHalfWidth, Distance);
        const double ClearY = FMath::Max(24., Top.Y - AltarKeyHalfHeight - 12.);
        Key.Y = FMath::Lerp(FMath::Min(ClearY, Key.Y), Key.Y, Blend);
    }
}

void UETRelicAltarPromptWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    SetIsFocusable(false);
    UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>();
    WidgetTree->RootWidget = Root;
    UBorder* Key = WidgetTree->ConstructWidget<UBorder>();
    Key->SetBrush(FSlateRoundedBoxBrush(FLinearColor::FromSRGBColor(FColor(24, 24, 26, 234)),
        6.f, FLinearColor::FromSRGBColor(FColor(237, 187, 113)), 1.5f));
    Key->SetPadding(FMargin(0.f));
    Key->SetHorizontalAlignment(HAlign_Center);
    Key->SetVerticalAlignment(VAlign_Center);
    UTextBlock* Letter = WidgetTree->ConstructWidget<UTextBlock>();
    Letter->SetText(INVTEXT("E"));
    FSlateFontInfo Font = Letter->GetFont();
    Font.Size = 21.f;
    Letter->SetFont(Font);
    Letter->SetColorAndOpacity(FSlateColor(FLinearColor::FromSRGBColor(FColor(255, 234, 195))));
    Key->SetContent(Letter);
    KeySlot = Root->AddChildToCanvas(Key);
    KeySlot->SetAlignment(FVector2D(0.5, 0.5));
    KeySlot->SetSize(FVector2D(AltarKeyHalfWidth * 2., AltarKeyHalfHeight * 2.));
}

void UETRelicAltarPromptWidget::NativeConstruct()
{
    Super::NativeConstruct();
    RefreshPrompt();
}

void UETRelicAltarPromptWidget::SetSuppressed(bool bHidden)
{
    bSuppressed = bHidden;
    RefreshPrompt();
}

void UETRelicAltarPromptWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);
    RefreshPrompt();
}

void UETRelicAltarPromptWidget::RefreshPrompt()
{
    UWorld* World = GetWorld();
    if (!World || World->bIsTearingDown)
    {
        return;
    }
    FTimerManager& Timers = World->GetTimerManager();
    APlayerController* PC = GetOwningPlayer();
    UETRelicAltarSubsystem* Registry = World->GetSubsystem<UETRelicAltarSubsystem>();
    AEmberTrialCharacter* Player = IsValid(PC) ? Cast<AEmberTrialCharacter>(PC->GetPawn()) : nullptr;
    const AETRelicAltar* Altar = !bSuppressed && Player && Registry ? Registry->FindAvailableAltar(Player) : nullptr;
    if (Altar && KeySlot)
    {
        FVector2D Position = FVector2D::ZeroVector;
        const bool bProjected = UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(
            PC, Altar->GetPromptAnchor(), Position, true);
        const FVector2D Size = UWidgetLayoutLibrary::GetPlayerScreenWidgetGeometry(PC).GetLocalSize();
        if (ETTargetMarkerRules::ShouldShow(bProjected, Position, Size, 24.f))
        {
            RaiseKeyAbovePlayer(PC, Player, Position);
            if (KeySlot->GetPosition() != Position) KeySlot->SetPosition(Position);
            Timers.ClearTimer(FindTimer);
            SetVisibility(ESlateVisibility::HitTestInvisible);
            return;
        }
    }

    // 收起时不逐帧轮询。菜单暂停时立即收起，恢复后按当前身体重新查询。
    SetVisibility(ESlateVisibility::Collapsed);
    if (bSuppressed)
    {
        Timers.ClearTimer(FindTimer);
    }
    else if (!Timers.IsTimerActive(FindTimer))
    {
        Timers.SetTimer(FindTimer, this, &ThisClass::RefreshPrompt, 0.1f, true);
    }
}

void UETRelicAltarPromptWidget::NativeDestruct()
{
    if (UWorld* World = GetWorld()) World->GetTimerManager().ClearTimer(FindTimer);
    Super::NativeDestruct();
}
