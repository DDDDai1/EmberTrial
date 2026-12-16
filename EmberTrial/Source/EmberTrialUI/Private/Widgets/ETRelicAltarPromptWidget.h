#pragma once

#include "Blueprint/UserWidget.h"
#include "TimerManager.h"
#include "ETRelicAltarPromptWidget.generated.h"

class UCanvasPanelSlot;

// 所有祭坛共用本地玩家的一枚键帽。它只呈现现有交互查询的结果，不监听输入。
UCLASS(Transient)
class UETRelicAltarPromptWidget final : public UUserWidget
{
    GENERATED_BODY()

public:
    void SetSuppressed(bool bHidden);

protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeConstruct() override;
    virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
    virtual void NativeDestruct() override;

private:
    void RefreshPrompt();
    UPROPERTY(Transient)
    TObjectPtr<UCanvasPanelSlot> KeySlot;
    FTimerHandle FindTimer;
    bool bSuppressed = false;
};
