// Copyright Woogle. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "AgSaveSubsystem.generated.h"

class UAgSaveGame;

enum class EAgSaveSlotState : uint8
{
	Empty,
	Saved,
	Corrupted
};

struct FAgSaveSlotInfo
{
	EAgSaveSlotState State = EAgSaveSlotState::Empty;
	FName LastStage;
	double PlayTime = 0.0;
	FDateTime SavedAt;
};

/**
 * 저장 슬롯과 지금 진행의 주인입니다. 지금 진행은 언제나 하나 있고, 슬롯을 불러오지 않았으면(에디터에서 스테이지를 바로
 * 플레이할 때) 시작 보유 수로 만든 진행이며 파일로 쓰지 않습니다. 바꾸는 함수는 값을 바꾼 직후 바로 저장합니다.
 */
UCLASS()
class UAgSaveSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static constexpr int32 SlotCount = 6;

	static UAgSaveSubsystem& Get(const UObject* WorldContextObject);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** 슬롯 파일을 모두 읽어 슬롯 번호순으로 돌려줍니다. */
	TArray<FAgSaveSlotInfo> ReadSlots() const;

	/** 그 슬롯에 새 게임을 만들어 바로 저장하고 지금 진행으로 삼습니다. 저장된 슬롯이면 덮어씁니다. */
	void StartNewGame(int32 Slot);

	bool LoadSlot(int32 Slot);

	/** 저장한 시각이 가장 늦은 슬롯을 불러옵니다. 저장된 슬롯이 없으면 false입니다. */
	bool LoadLatestSlot();

	void DeleteSlot(int32 Slot);

	/** 저장하고 슬롯을 내려놓습니다. 지금 진행은 슬롯 없는 새 진행이 됩니다. */
	void Unload();

	const TMap<FName, int32>& GetItemCounts() const;

	const TArray<FName>& GetEquippedItems() const;

	FName GetLastStage() const;

	/** 그 월드의 던전에서 마지막으로 휴식한 체크포인트 액터의 이름입니다. 없으면 NAME_None입니다. */
	FName GetRestedCheckpoint(const UWorld& World) const;

	bool IsDeviceOpened(const AActor& Device) const;

	bool IsSpawnerDefeated(const AActor& Spawner) const;

	bool IsQuestCompleted(const UWorld& World, FName QuestId) const;

	/** 그 보물상자에 남은 아이템입니다. 연 적 없는 상자는 nullptr입니다. */
	const TMap<FName, int32>* FindChestItems(const AActor& Chest) const;

	void SetItemCounts(const TMap<FName, int32>& Counts);

	void SetEquippedItems(const TArray<FName>& Items);

	void SetLastStage(FName Stage);

	void SetRestedCheckpoint(const AActor& Checkpoint);

	void AddOpenedDevice(const AActor& Device);

	void AddDefeatedSpawner(const AActor& Spawner);

	void AddCompletedQuest(const UWorld& World, FName QuestId);

	void SetChestItems(const AActor& Chest, const TMap<FName, int32>& Remaining);

	/** 그 월드의 던전에서 휴식한 체크포인트, 연 장치, 처치한 비리스폰 스포너, 완료한 퀘스트를 지웁니다. 연 보물상자는 남깁니다. */
	void ClearDungeonProgress(const UWorld& World);

	/** Changes 안에서 일어난 저장을 모아 끝난 뒤 한 번 씁니다. 함께 바뀌어야 하는 값이 파일에 따로 쓰이지 않게 묶습니다. */
	void SaveTogether(TFunctionRef<void()> Changes);

private:
	UAgSaveGame* CreateNewGame();

	/** 플레이 시간을 더하고, 슬롯을 불러와 있으면 파일로 씁니다. */
	void Save();

	UPROPERTY()
	TObjectPtr<UAgSaveGame> Current;

	/** 불러온 슬롯이 없으면 INDEX_NONE입니다. */
	int32 CurrentSlot = INDEX_NONE;

	/** 플레이 시간을 마지막으로 더한 시각(FPlatformTime::Seconds)입니다. */
	double PlayTimeStamp = 0.0;

	bool bSaveDeferred = false;

	bool bSavePending = false;
};
