// Copyright Woogle. All Rights Reserved.

#include "UI/AgEquipmentTab.h"

#include "CommonInputSettings.h"
#include "CommonListView.h"
#include "CommonUITypes.h"
#include "Combat/AgCombatSubsystem.h"
#include "Data/AgItemData.h"
#include "Game/AgPlayerController.h"
#include "ICommonInputModule.h"
#include "Input/CommonUIInputTypes.h"
#include "Item/AgInventoryComponent.h"
#include "UI/AgButton.h"
#include "UI/AgInventoryTab.h"
#include "UI/AgItemDetail.h"

void UAgEquipmentTab::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	SlotList->OnItemSelectionChanged().AddUObject(this, &ThisClass::HandleSlotSelectionChanged);
	AccessoryList->OnItemClicked().AddUObject(this, &ThisClass::HandleAccessoryClicked);
	EquipButton->OnClicked().AddUObject(this, &ThisClass::OpenAccessoryList, EquipButton.Get());
	ChangeButton->OnClicked().AddUObject(this, &ThisClass::OpenAccessoryList, ChangeButton.Get());
	UnequipButton->OnClicked().AddUObject(this, &ThisClass::Unequip);
	CancelButton->OnClicked().AddUObject(this, &ThisClass::CancelAccessoryList);
}

void UAgEquipmentTab::NativeOnActivated()
{
	Super::NativeOnActivated();

	CloseAccessoryList();
	const UAgCombatSubsystem* CombatSubsystem = GetWorld()->GetSubsystem<UAgCombatSubsystem>();
	bInCombat = CombatSubsystem && CombatSubsystem->HasCombatants();
	for (UAgButton* Button : {EquipButton.Get(), ChangeButton.Get(), UnequipButton.Get()})
	{
		Button->SetIsEnabled(!bInCombat);
	}
	CombatNotice->SetVisibility(bInCombat ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);

	SelectedSlot = 0;
	RefreshSlots();
}

void UAgEquipmentTab::NativeOnDeactivated()
{
	// 다른 탭으로 가거나 메뉴를 닫으면 고르던 것을 취소합니다.
	CloseAccessoryList();

	Super::NativeOnDeactivated();
}

UWidget* UAgEquipmentTab::NativeGetDesiredFocusTarget() const
{
	if (AccessoryBox->GetVisibility() != ESlateVisibility::Collapsed)
	{
		return AccessoryList->GetNumItems() > 0 ? static_cast<UWidget*>(AccessoryList) : CancelButton;
	}
	return SlotList;
}

UAgInventoryComponent* UAgEquipmentTab::GetInventory() const
{
	const AAgPlayerController* PlayerController = GetOwningPlayer<AAgPlayerController>();
	return PlayerController ? PlayerController->GetInventory() : nullptr;
}

void UAgEquipmentTab::RefreshSlots()
{
	const UAgInventoryComponent* Inventory = GetInventory();
	TArray<UAgEquipmentSlotEntry*> Entries;
	// 위젯의 Slot 멤버와 이름이 겹치지 않게 SlotIndex로 셉니다.
	for (int32 SlotIndex = 0; SlotIndex < UAgInventoryComponent::EquipmentSlotCount; ++SlotIndex)
	{
		UAgEquipmentSlotEntry* Entry = NewObject<UAgEquipmentSlotEntry>(this);
		Entry->Slot = SlotIndex;
		Entry->ItemId = Inventory ? Inventory->GetEquippedItem(SlotIndex) : NAME_None;
		Entries.Add(Entry);
	}
	SlotList->SetListItems(Entries);
	SlotList->SetSelectedIndex(SelectedSlot);
	RefreshDetail();
}

void UAgEquipmentTab::HandleSlotSelectionChanged(UObject* Item)
{
	if (const UAgEquipmentSlotEntry* Entry = Cast<UAgEquipmentSlotEntry>(Item))
	{
		SelectedSlot = Entry->Slot;
		RefreshDetail();
	}
}

void UAgEquipmentTab::RefreshDetail()
{
	const UAgInventoryComponent* Inventory = GetInventory();
	const FName ItemId = Inventory ? Inventory->GetEquippedItem(SelectedSlot) : NAME_None;
	const bool bEquipped = !ItemId.IsNone();
	if (bEquipped)
	{
		// 슬롯이 이미 착용을 보이므로 상세에는 '착용 중'을 적지 않습니다.
		ItemDetail->SetItem(ItemId, Inventory->GetCount(ItemId), false);
	}
	ItemDetail->SetVisibility(bEquipped ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	EmptyBand->SetVisibility(bEquipped ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	EquipButton->SetVisibility(bEquipped ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	ChangeButton->SetVisibility(bEquipped ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	UnequipButton->SetVisibility(bEquipped ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
}

void UAgEquipmentTab::OpenAccessoryList(UAgButton* OpenedBy)
{
	const UAgInventoryComponent* Inventory = GetInventory();
	if (!Inventory || bInCombat)
	{
		return;
	}

	TArray<UAgInventoryEntry*> Entries;
	for (const TPair<FName, FAgItemData>& Pair : UAgItemSet::GetItems())
	{
		const int32 Count = Inventory->GetCount(Pair.Key);
		if (Pair.Value.Category == EAgItemCategory::Equipment && Count > 0 && !Inventory->IsEquipped(Pair.Key))
		{
			UAgInventoryEntry* Entry = NewObject<UAgInventoryEntry>(this);
			Entry->ItemId = Pair.Key;
			Entry->Count = Count;
			Entries.Add(Entry);
		}
	}
	AccessoryList->SetListItems(Entries);
	AccessoryList->ScrollToTop();
	AccessoryList->SetVisibility(Entries.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	NoAccessoryText->SetVisibility(Entries.IsEmpty() ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	if (!Entries.IsEmpty())
	{
		AccessoryList->SetSelectedIndex(0);
	}

	ListOpenedBy = OpenedBy;
	DetailBox->SetVisibility(ESlateVisibility::Collapsed);
	AccessoryBox->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	// 리스트를 끄면 슬롯이 흐려져 어느 슬롯을 바꾸는지 안 보이므로, 히트 테스트에서만 빼 마우스와 방향키를 막습니다.
	SlotList->SetVisibility(ESlateVisibility::HitTestInvisible);

	// 일시정지 메뉴도 Esc로 닫히지만, CommonUI는 자식 위젯의 바인딩을 먼저 처리하므로 목록이 열린 동안은 이 탭이 Esc를 받습니다.
	// 탭 전체를 뒤로 가기 처리기로 두면 목록이 닫혀 있을 때도 Esc를 먹으므로 여는 동안만 등록합니다.
	const FSimpleDelegate OnBack = FSimpleDelegate::CreateUObject(this, &ThisClass::CancelAccessoryList);
	const UCommonInputSettings& InputSettings = ICommonInputModule::GetSettings();
	if (CommonUI::IsEnhancedInputSupportEnabled() && InputSettings.GetEnhancedInputBackAction())
	{
		BackBinding = RegisterUIActionBinding(FBindUIActionArgs(InputSettings.GetEnhancedInputBackAction(), OnBack));
	}
	else
	{
		BackBinding = RegisterUIActionBinding(FBindUIActionArgs(InputSettings.GetDefaultBackAction(), false, OnBack));
	}

	if (UWidget* FocusTarget = GetDesiredFocusTarget())
	{
		FocusTarget->SetFocus();
	}
}

void UAgEquipmentTab::HandleAccessoryClicked(UObject* Item)
{
	UAgInventoryComponent* Inventory = GetInventory();
	const UAgInventoryEntry* Entry = Cast<UAgInventoryEntry>(Item);
	if (!Inventory || !Entry)
	{
		return;
	}
	Inventory->Equip(Entry->ItemId, SelectedSlot);
	CloseAccessoryList();
	RefreshSlots();
	FocusFirstButton();
}

void UAgEquipmentTab::Unequip()
{
	if (UAgInventoryComponent* Inventory = GetInventory())
	{
		Inventory->Unequip(SelectedSlot);
	}
	RefreshSlots();
	FocusFirstButton();
}

void UAgEquipmentTab::CancelAccessoryList()
{
	UAgButton* OpenedBy = ListOpenedBy.Get();
	CloseAccessoryList();
	if (OpenedBy)
	{
		OpenedBy->SetFocus();
	}
}

void UAgEquipmentTab::CloseAccessoryList()
{
	if (BackBinding.IsValid())
	{
		BackBinding.Unregister();
	}
	ListOpenedBy.Reset();
	AccessoryBox->SetVisibility(ESlateVisibility::Collapsed);
	DetailBox->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	SlotList->SetVisibility(ESlateVisibility::Visible);
}

void UAgEquipmentTab::FocusFirstButton()
{
	for (UAgButton* Button : {EquipButton.Get(), ChangeButton.Get()})
	{
		if (Button->GetVisibility() == ESlateVisibility::Visible && Button->GetIsEnabled())
		{
			Button->SetFocus();
			return;
		}
	}
}
