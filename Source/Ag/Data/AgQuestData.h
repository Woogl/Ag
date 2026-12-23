// Copyright Woogle. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/AgJsonData.h"
#include "AgQuestData.generated.h"

UENUM()
enum class EAgQuestConditionType : uint8
{
	DeviceActivated,
	QuestCompleted
};

UENUM()
enum class EAgQuestActionType : uint8
{
	Wave,
	Save
};

UENUM()
enum class EAgQuestResultType : uint8
{
	UnlockDoor
};

USTRUCT()
struct FAgQuestCondition
{
	GENERATED_BODY()

	UPROPERTY()
	EAgQuestConditionType Type = EAgQuestConditionType::DeviceActivated;

	/** DeviceActivated의 대상인 웨이브 장치의 DeviceId입니다. */
	UPROPERTY()
	FName Device;

	/** QuestCompleted의 대상입니다. */
	UPROPERTY(meta = (DataId = "Quests"))
	FName Quest;
};

USTRUCT()
struct FAgQuestAction
{
	GENERATED_BODY()

	UPROPERTY()
	EAgQuestActionType Type = EAgQuestActionType::Wave;

	/** Wave의 웨이브 ID이자, 그 웨이브 적들의 그룹 이름입니다. */
	UPROPERTY()
	FName Wave;
};

/** UnlockDoor의 대상은 퀘스트 조건에 이 퀘스트를 고른 잠금 문입니다. */
USTRUCT()
struct FAgQuestResult
{
	GENERATED_BODY()

	UPROPERTY()
	EAgQuestResultType Type = EAgQuestResultType::UnlockDoor;
};

USTRUCT()
struct FAgQuestData
{
	GENERATED_BODY()

	bool HasAction(EAgQuestActionType Type) const;
	bool HasResult(EAgQuestResultType Type) const;

	/** 순서와 관계없이 모두 만족하면 시작합니다. */
	UPROPERTY()
	TArray<FAgQuestCondition> Conditions;

	/** 적힌 순서대로 하나씩 진행합니다. */
	UPROPERTY()
	TArray<FAgQuestAction> Actions;

	/** 마지막 액션이 끝나면 모두 적용합니다. */
	UPROPERTY()
	TArray<FAgQuestResult> Results;
};

UCLASS()
class UAgQuestSet : public UAgJsonData
{
	GENERATED_BODY()

public:
	/** 데이터를 다시 읽으면 바뀌므로 포인터는 그 함수 안에서만 씁니다. */
	static const FAgQuestData* FindQuest(FName Id)
	{
		return GetQuests().Find(Id);
	}

	static const TMap<FName, FAgQuestData>& GetQuests()
	{
		return UAgAssetManager::Get().GetData<UAgQuestSet>().Quests;
	}

	/** 레벨에 놓는 액터의 속성에서 ID를 고르는 목록입니다. */
	UFUNCTION()
	static TArray<FString> GetQuestIds();

	UFUNCTION()
	static TArray<FString> GetWaveIds();

	UFUNCTION()
	static TArray<FString> GetDeviceIds();

	virtual const TCHAR* GetFileName() const override
	{
		return TEXT("Quests.json");
	}

	virtual bool IsAlwaysLoaded() const override
	{
		return true;
	}

	virtual bool ReadJson(FAgJsonReader& Reader, FName Key) override;

	UPROPERTY(Transient, VisibleAnywhere, Category = "Quests")
	TMap<FName, FAgQuestData> Quests;

private:
	bool CheckQuests() const;
};
