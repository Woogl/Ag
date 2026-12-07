// Copyright Woogle. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/IUserObjectListEntry.h"
#include "CommonButtonBase.h"
#include "AgEquipmentSlot.generated.h"

class UCommonLazyImage;
class UCommonTextBlock;

/**
 * Equipment 탭의 장비 슬롯 하나입니다. Inventory 탭의 칸처럼 CommonUI 리스트 뷰가 버튼 항목의 선택을 리스트의 선택과 맞추므로,
 * 좌클릭과 방향키로 고르고 고른 슬롯과 마우스를 올린 슬롯의 모양·효과음은 버튼 스타일이 맡습니다.
 */
UCLASS(Abstract, meta = (DisableNativeTick))
class UAgEquipmentSlot : public UCommonButtonBase, public IUserObjectListEntry
{
	GENERATED_BODY()

public:
	UAgEquipmentSlot(const FObjectInitializer& ObjectInitializer);

protected:
	virtual void NativeOnListItemObjectSet(UObject* ListItemObject) override;

	/** 슬롯 이름 형식입니다. {0}에 1부터 센 슬롯 번호가 들어갑니다. 문구 표 항목을 가리킵니다. */
	UPROPERTY(EditAnywhere, Category = "Equipment")
	FText SlotNameFormat;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonLazyImage> Icon;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonTextBlock> SlotNameText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonTextBlock> ItemNameText;

	/** 빈 슬롯에 보이는 글자입니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> EmptyText;
};
