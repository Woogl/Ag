// Copyright Woogle. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/IUserObjectListEntry.h"
#include "UI/AgButton.h"
#include "AgAccessoryRow.generated.h"

class UCommonLazyImage;
class UCommonTextBlock;

/** Equipment 탭 장신구 목록의 줄입니다. 장신구 이름은 버튼 글자 칸에 넣고, 아이콘과 착용 효과 문구를 함께 보입니다. */
UCLASS(Abstract, meta = (DisableNativeTick))
class UAgAccessoryRow : public UAgButton, public IUserObjectListEntry
{
	GENERATED_BODY()

protected:
	virtual void NativeOnListItemObjectSet(UObject* ListItemObject) override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonLazyImage> Icon;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonTextBlock> EffectText;
};
