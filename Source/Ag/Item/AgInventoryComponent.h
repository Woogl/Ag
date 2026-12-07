// Copyright Woogle. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayEffectTypes.h"
#include "AgInventoryComponent.generated.h"

class UAbilitySystemComponent;

/**
 * 플레이어가 가진 아이템별 보유 수와 장비 슬롯마다 낀 장비 아이템입니다. 게임 월드에서 만들어질 때 저장 서브시스템의 지금
 * 진행에서 읽고, 휴식으로 채우는 아이템은 최대 보유 수로 시작합니다. 바뀔 때마다 저장 서브시스템에 넘깁니다. 낀 장비의 효과는
 * 플레이어 캐릭터가 ApplyEquipment로 넘긴 ASC에 겁니다.
 */
UCLASS()
class UAgInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	static constexpr int32 EquipmentSlotCount = 2;

	UAgInventoryComponent();

	int32 GetCount(FName Item) const;

	/** 최대 보유 수까지만 더하고, 더한 수를 돌려줍니다. */
	int32 AddItem(FName Item, int32 Count);

	/** Count개를 다 뺄 수 있으면 빼고 true, 아니면 그대로 두고 false를 돌려줍니다. 보유 수가 0이 된 장비는 뺍니다. */
	bool RemoveItem(FName Item, int32 Count);

	/** 휴식으로 채우는 아이템을 최대 보유 수까지 채웁니다. */
	void Refill();

	/** 빈 슬롯은 NAME_None입니다. */
	FName GetEquippedItem(int32 Slot) const;

	bool IsEquipped(FName Item) const;

	/** 가진 장비 아이템을 다른 슬롯에 끼지 않았을 때만 그 슬롯에 끼고(낀 것이 있으면 바꾸고) true를 돌려줍니다. */
	bool Equip(FName Item, int32 Slot);

	void Unequip(int32 Slot);

	/** 레벨을 열 때 플레이어 캐릭터가 스탯을 넣은 뒤 부릅니다. 이후 끼고 빼는 장비의 효과도 이 ASC에 겁니다. */
	void ApplyEquipment(UAbilitySystemComponent& ASC);

	FSimpleMulticastDelegate OnItemsChanged;

protected:
	virtual void InitializeComponent() override;

private:
	void ApplySlotEffect(int32 Slot);
	void RemoveSlotEffect(int32 Slot);
	void HandleCountsChanged();
	void HandleEquipmentChanged();

	// PIE 중 디테일 패널과 시나리오 테스트가 읽습니다.
	UPROPERTY(VisibleInstanceOnly, Category = "Items")
	TMap<FName, int32> Counts;

	UPROPERTY(VisibleInstanceOnly, Category = "Items")
	TArray<FName> Equipped;

	/** Equipped와 같은 순서로, 슬롯마다 건 효과입니다. */
	TArray<FActiveGameplayEffectHandle> EquipmentEffects;

	TWeakObjectPtr<UAbilitySystemComponent> EquipmentTarget;
};
