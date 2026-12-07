// Copyright Woogle. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "Input/UIActionBindingHandle.h"
#include "AgEquipmentTab.generated.h"

class UAgButton;
class UAgInventoryComponent;
class UAgItemDetail;
class UCommonListView;

/** Equipment 탭 슬롯 리스트의 항목 하나입니다. 엔진 리스트 뷰는 항목을 UObject로 받습니다. 빈 슬롯은 아이템 ID가 없습니다. */
UCLASS()
class UAgEquipmentSlotEntry : public UObject
{
	GENERATED_BODY()

public:
	int32 Slot = 0;

	FName ItemId;
};

/**
 * 일시정지 메뉴의 Equipment 탭입니다. 켜질 때마다 슬롯 1을 고르고, 고른 슬롯의 상세와 조작 버튼을 보입니다. 착용과 교체는
 * 상세 자리에 장신구 목록을 열어 고르고, 확정하기 전에는 인벤토리를 바꾸지 않으므로 목록을 닫는 것이 곧 취소입니다. 메뉴가
 * 열린 동안 게임이 멈춰 전투 여부와 착용 상태는 탭 밖에서 바뀌지 않으므로, 켜질 때 읽고 탭이 바꿀 때만 다시 그립니다.
 */
UCLASS(Abstract, meta = (DisableNativeTick))
class UAgEquipmentTab : public UCommonActivatableWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeOnActivated() override;
	virtual void NativeOnDeactivated() override;
	virtual UWidget* NativeGetDesiredFocusTarget() const override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonListView> SlotList;

	/** 고른 슬롯의 상세, 조작 버튼, 전투 안내를 담는 칸입니다. 목록을 여는 동안 숨깁니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> DetailBox;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UAgItemDetail> ItemDetail;

	/** 빈 슬롯의 상세입니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> EmptyBand;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UAgButton> EquipButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UAgButton> ChangeButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UAgButton> UnequipButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> CombatNotice;

	/** 장신구 목록, 고를 장신구가 없다는 안내, 취소 버튼을 담는 칸입니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> AccessoryBox;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonListView> AccessoryList;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> NoAccessoryText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UAgButton> CancelButton;

private:
	UAgInventoryComponent* GetInventory() const;

	/** 착용 상태로 슬롯 리스트를 다시 채우고, 고른 슬롯을 다시 고릅니다. */
	void RefreshSlots();

	void HandleSlotSelectionChanged(UObject* Item);
	void RefreshDetail();
	void OpenAccessoryList(UAgButton* OpenedBy);
	void HandleAccessoryClicked(UObject* Item);
	void Unequip();

	/** 목록을 닫고 목록을 연 버튼을 고릅니다. 취소 버튼과 목록이 열린 동안의 Esc가 부릅니다. */
	void CancelAccessoryList();

	void CloseAccessoryList();

	/** 상세에 보이는 첫 조작 버튼을 고릅니다. */
	void FocusFirstButton();

	int32 SelectedSlot = 0;

	bool bInCombat = false;

	TWeakObjectPtr<UAgButton> ListOpenedBy;

	FUIActionBindingHandle BackBinding;
};
