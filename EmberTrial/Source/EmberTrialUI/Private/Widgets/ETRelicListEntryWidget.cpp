#include "Widgets/ETRelicListEntryWidget.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Inventory/ETRelicViewModels.h"

void UETRelicListEntryWidget::NativeOnListItemObjectSet(UObject* ListItemObject)
{
    UnbindItem();
    BoundItem = Cast<UETRelicListItem>(ListItemObject);
    if (UETRelicListItem* Item = BoundItem.Get())
    {
        ItemHandle = Item->OnChanged.AddUObject(this, &ThisClass::HandleRowChanged, BoundItem);
        RenderRow(Item->GetSnapshot());
    }
    // 新建的未选中行不会收到“选中状态变化”。首帧和复用时都主动同步一次。
    ApplySelectionStyle(BoundItem.IsValid() && IsListItemSelected());
    IUserObjectListEntry::NativeOnListItemObjectSet(ListItemObject);
}

void UETRelicListEntryWidget::NativeOnItemSelectionChanged(const bool bIsSelected)
{
    ApplySelectionStyle(bIsSelected);
    IUserObjectListEntry::NativeOnItemSelectionChanged(bIsSelected);
}

void UETRelicListEntryWidget::ApplySelectionStyle(bool bSelected)
{
    if (SelectionLine)
    {
        SelectionLine->SetVisibility(bSelected ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
    }
    if (SelectionBorder)
    {
        SelectionBorder->SetBrushColor(FLinearColor::FromSRGBColor(
            bSelected ? FColor(66, 51, 36) : FColor(26, 30, 34)));
    }
    if (ItemNameText)
    {
        // 维持标题可读性，只用暖金、底色和侧线表达当前项。装备标记单独表达槽位。
        ItemNameText->SetColorAndOpacity(FSlateColor(FLinearColor::FromSRGBColor(
            bSelected ? FColor(252, 210, 149) : FColor(243, 235, 221))));
    }
}

void UETRelicListEntryWidget::NativeOnEntryReleased()
{
    UnbindItem();
    ApplySelectionStyle(false);
    IUserObjectListEntry::NativeOnEntryReleased();
}

void UETRelicListEntryWidget::NativeDestruct()
{
    UnbindItem();
    Super::NativeDestruct();
}

void UETRelicListEntryWidget::UnbindItem()
{
    if (UETRelicListItem* Item = BoundItem.Get())
    {
        Item->OnChanged.Remove(ItemHandle);
    }
    ItemHandle.Reset();
    BoundItem.Reset();
    RenderRow({});
}

void UETRelicListEntryWidget::HandleRowChanged(const FETRelicListRow& Row,
    TWeakObjectPtr<UETRelicListItem> Source)
{
    if (Source.IsValid() && Source == BoundItem)
    {
        RenderRow(Row);
    }
}

void UETRelicListEntryWidget::RenderRow(const FETRelicListRow& Row)
{
    if (ItemNameText)
    {
        ItemNameText->SetText(Row.DisplayName);
    }
    if (EquippedText)
    {
        EquippedText->SetText(FText::FromString(Row.bEquippedInSlotA ? TEXT("槽 A 已装备") :
            Row.bEquippedInSlotB ? TEXT("槽 B 已装备") : TEXT("未装备")));
        if (Row.RelicId.IsNone())
        {
            EquippedText->SetText(FText::GetEmpty());
        }
    }
}
