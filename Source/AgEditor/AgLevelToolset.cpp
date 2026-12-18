// Copyright Woogle. All Rights Reserved.

#include "AgLevelToolset.h"

#include "Engine/Brush.h"
#include "Engine/BrushBuilder.h"
#include "Engine/World.h"
#include "Kismet/KismetSystemLibrary.h"
#include "ScopedTransaction.h"
#include "ToolsetRegistry/ToolsetLibrary.h"
#include "UObject/Package.h"
#include "UObject/UnrealType.h"

namespace AgLevelToolsetPrivate
{
	// 엔진의 SetObjectProperties는 JSON으로 읽히지 않는 문자열이면 오류 없이 false만 돌려줍니다.
	void RaiseSettingsError()
	{
		UKismetSystemLibrary::RaiseScriptError(TEXT("브러시 세팅을 넣지 못했습니다. 빌더 속성 이름과 값의 JSON이어야 합니다."));
	}
}

bool UAgLevelToolset::SetBrushSettings(ABrush* Brush, const FString& Settings)
{
	UBrushBuilder* Builder = Brush ? Brush->BrushBuilder.Get() : nullptr;
	UWorld* World = Brush ? Brush->GetWorld() : nullptr;
	if (!Builder || !World)
	{
		UKismetSystemLibrary::RaiseScriptError(TEXT("브러시 세팅이 없는 브러시입니다."));
		return false;
	}

	// 엔진은 맞는 속성을 넣은 뒤에 틀린 속성을 알리고, 빌더는 모양을 만들 때에야 값을 검사합니다. 그래서 임시 복제본에 넣고
	// 그것으로 모양을 만들어 본 뒤에 브러시의 빌더에 넣습니다. 빌더는 값이 틀리면 브러시를 건드리지 않고 돌아옵니다.
	UBrushBuilder* Probe = DuplicateObject<UBrushBuilder>(Builder, GetTransientPackage());
	if (!UToolsetLibrary::SetObjectProperties(Probe, Settings))
	{
		AgLevelToolsetPrivate::RaiseSettingsError();
		return false;
	}

	FScopedTransaction Transaction(NSLOCTEXT("AgLevelToolset", "SetBrushSettings", "Set Brush Settings"));
	Brush->Modify();
	if (!Probe->Build(World, Brush))
	{
		Transaction.Cancel();
		UKismetSystemLibrary::RaiseScriptError(TEXT("빌더가 이 세팅으로 모양을 만들지 못했습니다."));
		return false;
	}
	Builder->Modify();
	UToolsetLibrary::SetObjectProperties(Builder, Settings);
	FPropertyChangedEvent ChangedEvent(FindFProperty<FProperty>(ABrush::StaticClass(), GET_MEMBER_NAME_CHECKED(ABrush, BrushBuilder)));
	Brush->PostEditChangeProperty(ChangedEvent);
	return true;
}
