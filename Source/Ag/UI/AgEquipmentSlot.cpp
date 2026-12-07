// Copyright Woogle. All Rights Reserved.

#include "UI/AgEquipmentSlot.h"

#include "CommonLazyImage.h"
#include "CommonTextBlock.h"
#include "Data/AgItemData.h"
#include "UI/AgEquipmentTab.h"

UAgEquipmentSlot::UAgEquipmentSlot(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bSelectable = true;
}

void UAgEquipmentSlot::NativeOnListItemObjectSet(UObject* ListItemObject)
{
	IUserObjectListEntry::NativeOnListItemObjectSet(ListItemObject);

	const UAgEquipmentSlotEntry* Entry = CastChecked<UAgEquipmentSlotEntry>(ListItemObject);
	SlotNameText->SetText(FText::Format(SlotNameFormat, FText::AsNumber(Entry->Slot + 1)));

	const FAgItemData* Item = UAgItemSet::FindItem(Entry->ItemId);
	// 빈 슬롯도 글자가 같은 자리에 오도록 아이콘 자리는 남겨 둡니다.
	Icon->SetVisibility(Item ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Hidden);
	ItemNameText->SetVisibility(Item ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	EmptyText->SetVisibility(Item ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	if (Item)
	{
		Icon->SetBrushFromLazyTexture(Item->Icon);
		ItemNameText->SetText(Item->DisplayName);
	}
}
