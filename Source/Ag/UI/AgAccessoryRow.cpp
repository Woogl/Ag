// Copyright Woogle. All Rights Reserved.

#include "UI/AgAccessoryRow.h"

#include "CommonLazyImage.h"
#include "CommonTextBlock.h"
#include "Data/AgItemData.h"
#include "UI/AgInventoryTab.h"

void UAgAccessoryRow::NativeOnListItemObjectSet(UObject* ListItemObject)
{
	IUserObjectListEntry::NativeOnListItemObjectSet(ListItemObject);

	if (const FAgItemData* Item = UAgItemSet::FindItem(CastChecked<UAgInventoryEntry>(ListItemObject)->ItemId))
	{
		Icon->SetBrushFromLazyTexture(Item->Icon);
		LabelText->SetText(Item->DisplayName);
		EffectText->SetText(Item->Description);
	}
}
