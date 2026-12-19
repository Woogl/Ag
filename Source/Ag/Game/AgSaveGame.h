// Copyright Woogle. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "AgSaveGame.generated.h"

USTRUCT()
struct FAgTreasureChestItems
{
	GENERATED_BODY()

	/** 상자에 남은 아이템 ID와 수입니다. */
	UPROPERTY()
	TMap<FName, int32> Items;
};

USTRUCT()
struct FAgDungeonProgress
{
	GENERATED_BODY()

	/** 마지막으로 휴식한 체크포인트 액터의 이름입니다. */
	UPROPERTY()
	FName Checkpoint;

	/** 연 장치(성문) 액터의 이름입니다. */
	UPROPERTY()
	TSet<FName> OpenedDevices;

	/** 연 보물상자 액터의 이름과 그 상자에 남은 아이템입니다. */
	UPROPERTY()
	TMap<FName, FAgTreasureChestItems> Chests;

	/** 휴식·재시작 시 되살아나지 않는 적 스포너 중 처치된 액터의 이름입니다. */
	UPROPERTY()
	TSet<FName> DefeatedSpawners;

	/** 잠금 풀기 결과를 적용한 완료 퀘스트의 ID입니다. */
	UPROPERTY()
	TSet<FName> CompletedQuests;
};

/** 저장 슬롯 하나의 내용입니다. 읽고 쓰는 일은 UAgSaveSubsystem이 맡습니다. */
UCLASS()
class UAgSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	TMap<FName, int32> ItemCounts;

	/** 장비 슬롯 순서대로 낀 장비 아이템 ID입니다. 빈 슬롯은 NAME_None입니다. */
	UPROPERTY()
	TArray<FName> EquippedItems;

	/** 키는 던전 레벨의 패키지 이름입니다. */
	UPROPERTY()
	TMap<FName, FAgDungeonProgress> Dungeons;

	/** 스테이지 선택 화면에서 마지막으로 들어간 레벨의 패키지 이름입니다. */
	UPROPERTY()
	FName LastStage;

	/** 초 단위입니다. */
	UPROPERTY()
	double PlayTime = 0.0;

	UPROPERTY()
	FDateTime SavedAt;
};
