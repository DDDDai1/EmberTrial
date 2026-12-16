#include "Widgets/ETTargetLockMarkerWidget.h"
#include "Algo/Compare.h"
#include "Components/Border.h"
#include "Components/CanvasPanelSlot.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"

void UETTargetLockMarkerWidget::NativeConstruct()
{
    Super::NativeConstruct();
    SetIsFocusable(false);
    SetVisibility(ESlateVisibility::HitTestInvisible);
    ApplyMarkerFrame(false, FVector2D::ZeroVector);
}

bool UETTargetLockMarkerWidget::HasValidMarkerLayout() const
{
    return LockMarker && Cast<UCanvasPanelSlot>(LockMarker->Slot);
}

void UETTargetLockMarkerWidget::ApplyMarkerFrame(bool bShow, const FVector2D& Position,
                                                TConstArrayView<FETEnemyVitalBar> NewBars)
{
    // The marker can be collapsed while nearby bars remain visible and move across the screen.
    if (!Algo::Compare(Bars, NewBars))
    {
        Bars.Reset(NewBars.Num());
        Bars.Append(NewBars);
        if (TSharedPtr<SWidget> View = GetCachedWidget())
        {
            View->Invalidate(EInvalidateWidgetReason::Paint);
        }
    }
    if (!LockMarker) return;
    UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(LockMarker->Slot);
    if (!bShow || !CanvasSlot || Position.ContainsNaN())
    {
        LockMarker->SetVisibility(ESlateVisibility::Collapsed);
        return;
    }
    if (CanvasSlot->GetPosition() != Position)
    {
        CanvasSlot->SetPosition(Position);
    }
    LockMarker->SetVisibility(ESlateVisibility::HitTestInvisible);
}

int32 UETTargetLockMarkerWidget::NativePaint(const FPaintArgs& Args, const FGeometry& Geometry,
    const FSlateRect& Culling, FSlateWindowElementList& DrawList, int32 Layer,
    const FWidgetStyle& Style, bool bEnabled) const
{
    Layer = Super::NativePaint(Args, Geometry, Culling, DrawList, Layer, Style, bEnabled);
    if (Bars.IsEmpty()) return Layer;
    const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
    auto Bar = [&](float Left, float Top, float Length, float Height, FColor Color)
    {
        if (Length <= 0.f) return;
        FSlateDrawElement::MakeBox(DrawList, ++Layer,
            Geometry.ToPaintGeometry(FVector2f(Length, Height), FSlateLayoutTransform(FVector2f(Left, Top))),
            White, ESlateDrawEffect::None, FLinearColor::FromSRGBColor(Color) * Style.GetColorAndOpacityTint());
    };
    for (const FETEnemyVitalBar& Vitals : Bars)
    {
        const float X = static_cast<float>(Vitals.TopLeft.X);
        const float Y = static_cast<float>(Vitals.TopLeft.Y);
        const float FillWidth = Vitals.Width - 4.f;
        Bar(X, Y, Vitals.Width, Vitals.Poise >= 0.f ? 15.f : 10.f, FColor(20, 19, 21, 235));
        Bar(X + 2, Y + 2, FillWidth * Vitals.Health, 6, FColor(215, 102, 75));
        Bar(X + 2, Y + 10, FillWidth * Vitals.Poise, 3, FColor(241, 192, 112));
    }
    return Layer;
}
