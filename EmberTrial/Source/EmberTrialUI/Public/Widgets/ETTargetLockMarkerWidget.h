#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ETTargetLockMarkerWidget.generated.h"

class UBorder;

// One paint pass for all on-screen bars. No actor reference or per-enemy widget.
struct FETEnemyVitalBar
{
    FVector2D TopLeft;
    float Width;
    float Health;
    float Poise;

    bool operator==(const FETEnemyVitalBar& Other) const
    {
        return TopLeft == Other.TopLeft && Width == Other.Width &&
               Health == Other.Health && Poise == Other.Poise;
    }
};

// 只接收UMG局部坐标与显示资格，不拥有目标或查询玩法状态。
UCLASS(Abstract, Blueprintable, meta = (DisableNativeTick))
class EMBERTRIALUI_API UETTargetLockMarkerWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    bool HasValidMarkerLayout() const;
    void ApplyMarkerFrame(bool bShow, const FVector2D& Position,
                          TConstArrayView<FETEnemyVitalBar> NewBars = {});

protected:
    virtual void NativeConstruct() override;
    virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& Geometry,
        const FSlateRect& Culling, FSlateWindowElementList& DrawList, int32 Layer,
        const FWidgetStyle& Style, bool bEnabled) const override;

private:
    TArray<FETEnemyVitalBar, TInlineAllocator<4>> Bars;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UBorder> LockMarker;
};
