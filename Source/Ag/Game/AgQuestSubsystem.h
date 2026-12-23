// Copyright Woogle. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "AgQuestSubsystem.generated.h"

class AAgEnemyCharacter;
struct FAgQuestAction;
struct FAgQuestResult;

enum class EAgQuestState : uint8
{
	Waiting,
	InProgress,
	Completed
};

/**
 * 이 레벨에서 퀘스트의 상태와 진행의 주인입니다. 퀘스트의 정의는 Quests.json에 있고, 레벨의 장치·적 스포너·잠금 문은 ID로
 * 연결합니다. 종류마다 다른 일은 조건을 만족시키는 쪽, StartAction, ApplyResult에만 있습니다.
 */
UCLASS()
class UAgQuestSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** 엔진이 액터의 BeginPlay보다 먼저 부르므로, 장치는 처음부터 저장된 완료를 봅니다. */
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

	EAgQuestState GetState(FName QuestId) const;

	/** 장치에 지정한 퀘스트가 모두 대기이고, 이 장치의 작동 조건 가운데 만족하지 않은 것이 있습니다. */
	bool CanActivateDevice(FName DeviceId, TConstArrayView<FName> QuestIds) const;

	/** 이 장치를 대상으로 하는 장치 작동 조건을 모두 만족시킵니다. */
	void ActivateDevice(FName DeviceId);

	/** 저장된 완료를 뺀 모든 퀘스트를 대기로 돌립니다. 웨이브의 적은 게임 모드가 지웁니다. */
	void ResetOnRest();

	/** 조건을 만족하거나 상태가 바뀔 때마다 부릅니다. */
	FSimpleMulticastDelegate OnQuestChanged;

private:
	struct FAgQuestProgress
	{
		EAgQuestState State = EAgQuestState::Waiting;

		/** 만족한 조건의 Conditions 번호입니다. */
		TSet<int32> SatisfiedConditions;

		/** 진행 중인 액션의 Actions 번호입니다. */
		int32 ActionIndex = INDEX_NONE;
	};

	void SatisfyCondition(FName QuestId, int32 ConditionIndex);
	void StartNextAction(FName QuestId);
	void CompleteQuest(FName QuestId);
	void StartAction(FName QuestId, const FAgQuestAction& Action);
	void ApplyResult(FName QuestId, const FAgQuestResult& Result);

	void SpawnWave(FName WaveId);
	void HandleGroupDefeated(FName GroupId);

	/** 결과가 정해진 뒤에 진행하면, Stage Clear가 지운 던전 진행에 완료가 다시 남습니다. */
	bool IsStageResultDecided() const;

	/** 항목이 없으면 만족한 조건이 없는 대기입니다. */
	TMap<FName, FAgQuestProgress> Progresses;
};
