// Copyright Woogle. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "ToolsetRegistry/ToolsetDefinition.h"
#include "AgLevelToolset.generated.h"

class ABrush;

/**
 * 에디터에 열린 레벨의 볼륨 브러시 세팅을 다룹니다. 레벨은 저장하지 않으므로 에셋 도구로 저장합니다.
 * 브러시 세팅은 빌더 속성 이름과 값의 JSON입니다(디테일 패널의 Brush Settings와 같은 이름, 엔진 ObjectTools.set_properties와 같은 형식).
 */
UCLASS(Hidden)
class UAgLevelToolset : public UToolsetDefinition
{
	GENERATED_BODY()

public:
	/**
	 * 볼륨·브러시의 브러시 세팅을 바꿔(크기 등) 모양과 바운드를 다시 만듭니다.
	 * @param Settings 바꿀 브러시 세팅만. 예: CubeBuilder면 {"X":600,"Y":600,"Z":400}
	 * @return 브러시 세팅이 없는 브러시거나 세팅이 잘못되었으면 false이고 오류를 알립니다.
	 *         세팅이 잘못되었으면 브러시를 바꾸지 않습니다.
	 */
	UFUNCTION(BlueprintCallable, Category = "Ag|Editor", meta = (AICallable))
	static bool SetBrushSettings(ABrush* Brush, const FString& Settings);
};
