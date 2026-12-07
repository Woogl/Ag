// Copyright Woogle. All Rights Reserved.

#include "Item/AgInventoryComponent.h"

#include "AbilitySystemComponent.h"
#include "Ag.h"
#include "Data/AgEffectData.h"
#include "Data/AgItemData.h"
#include "Engine/World.h"
#include "Game/AgSaveSubsystem.h"

UAgInventoryComponent::UAgInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	bWantsInitializeComponent = true;
}

int32 UAgInventoryComponent::GetCount(FName Item) const
{
	return Counts.FindRef(Item);
}

int32 UAgInventoryComponent::AddItem(FName Item, int32 Count)
{
	const FAgItemData* Data = UAgItemSet::FindItem(Item);
	if (!Data)
	{
		UE_LOG(LogAg, Warning, TEXT("AddItem: item %s is missing in Items"), *Item.ToString());
		return 0;
	}
	int32& Current = Counts.FindOrAdd(Item);
	const int32 Added = FMath::Min(Count, Data->MaxCount - Current);
	if (Added <= 0)
	{
		return 0;
	}
	Current += Added;
	HandleCountsChanged();
	return Added;
}

bool UAgInventoryComponent::RemoveItem(FName Item, int32 Count)
{
	int32* Current = Counts.Find(Item);
	if (!Current || Count <= 0 || *Current < Count)
	{
		return false;
	}
	*Current -= Count;
	if (*Current == 0)
	{
		const int32 Slot = Equipped.Find(Item);
		if (Slot != INDEX_NONE)
		{
			Unequip(Slot);
		}
	}
	HandleCountsChanged();
	return true;
}

void UAgInventoryComponent::Refill()
{
	for (const TPair<FName, FAgItemData>& Item : UAgItemSet::GetItems())
	{
		if (Item.Value.bRefill)
		{
			AddItem(Item.Key, Item.Value.MaxCount);
		}
	}
}

FName UAgInventoryComponent::GetEquippedItem(int32 Slot) const
{
	return Equipped.IsValidIndex(Slot) ? Equipped[Slot] : NAME_None;
}

bool UAgInventoryComponent::IsEquipped(FName Item) const
{
	return !Item.IsNone() && Equipped.Contains(Item);
}

bool UAgInventoryComponent::Equip(FName Item, int32 Slot)
{
	const FAgItemData* Data = UAgItemSet::FindItem(Item);
	if (!Equipped.IsValidIndex(Slot) || !Data || Data->Category != EAgItemCategory::Equipment || GetCount(Item) <= 0)
	{
		return false;
	}
	if (Equipped[Slot] == Item)
	{
		return true;
	}
	if (IsEquipped(Item))
	{
		return false;
	}
	RemoveSlotEffect(Slot);
	Equipped[Slot] = Item;
	ApplySlotEffect(Slot);
	HandleEquipmentChanged();
	return true;
}

void UAgInventoryComponent::Unequip(int32 Slot)
{
	if (GetEquippedItem(Slot).IsNone())
	{
		return;
	}
	RemoveSlotEffect(Slot);
	Equipped[Slot] = NAME_None;
	HandleEquipmentChanged();
}

void UAgInventoryComponent::ApplyEquipment(UAbilitySystemComponent& ASC)
{
	for (int32 Slot = 0; Slot < Equipped.Num(); ++Slot)
	{
		RemoveSlotEffect(Slot);
	}
	EquipmentTarget = &ASC;
	for (int32 Slot = 0; Slot < Equipped.Num(); ++Slot)
	{
		ApplySlotEffect(Slot);
	}
}

void UAgInventoryComponent::InitializeComponent()
{
	Super::InitializeComponent();

	Equipped.Init(NAME_None, EquipmentSlotCount);
	EquipmentEffects.SetNum(EquipmentSlotCount);

	// 게임 인스턴스가 없는 월드(블루프린트 미리 보기)에는 저장 서브시스템이 없습니다.
	if (!GetWorld()->IsGameWorld())
	{
		return;
	}

	// 저장에만 있고 지금 아이템 데이터에 없는 아이템은 여기서 빠집니다.
	UAgSaveSubsystem& SaveSubsystem = UAgSaveSubsystem::Get(this);
	for (const TPair<FName, FAgItemData>& Item : UAgItemSet::GetItems())
	{
		Counts.Add(Item.Key, Item.Value.bRefill ? Item.Value.MaxCount : FMath::Clamp(SaveSubsystem.GetItemCounts().FindRef(Item.Key), 0, Item.Value.MaxCount));
	}
	SaveSubsystem.SetItemCounts(Counts);

	// 아이템 데이터가 바뀌어 끼울 수 없게 된 장비는 빼고 읽습니다.
	const TArray<FName>& SavedEquipment = SaveSubsystem.GetEquippedItems();
	for (int32 Slot = 0; Slot < FMath::Min(SavedEquipment.Num(), EquipmentSlotCount); ++Slot)
	{
		const FName Item = SavedEquipment[Slot];
		const FAgItemData* Data = UAgItemSet::FindItem(Item);
		if (Data && Data->Category == EAgItemCategory::Equipment && GetCount(Item) > 0 && !IsEquipped(Item))
		{
			Equipped[Slot] = Item;
		}
	}
	SaveSubsystem.SetEquippedItems(Equipped);
}

void UAgInventoryComponent::ApplySlotEffect(int32 Slot)
{
	UAbilitySystemComponent* ASC = EquipmentTarget.Get();
	const FAgItemData* Data = UAgItemSet::FindItem(Equipped[Slot]);
	const UGameplayEffect* Effect = Data && !Data->Effect.IsNone() ? UAgEffectSet::FindEffect(Data->Effect) : nullptr;
	if (ASC && Effect)
	{
		EquipmentEffects[Slot] = ASC->ApplyGameplayEffectToSelf(Effect, 1.f, ASC->MakeEffectContext());
	}
}

void UAgInventoryComponent::RemoveSlotEffect(int32 Slot)
{
	if (UAbilitySystemComponent* ASC = EquipmentTarget.Get())
	{
		ASC->RemoveActiveGameplayEffect(EquipmentEffects[Slot]);
	}
	EquipmentEffects[Slot].Invalidate();
}

void UAgInventoryComponent::HandleCountsChanged()
{
	UAgSaveSubsystem::Get(this).SetItemCounts(Counts);
	OnItemsChanged.Broadcast();
}

void UAgInventoryComponent::HandleEquipmentChanged()
{
	UAgSaveSubsystem::Get(this).SetEquippedItems(Equipped);
	OnItemsChanged.Broadcast();
}
