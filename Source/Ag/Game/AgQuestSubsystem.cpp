// Copyright Woogle. All Rights Reserved.

#include "Game/AgQuestSubsystem.h"

#include "Ag.h"
#include "AbilitySystemComponent.h"
#include "Character/AgEnemyCharacter.h"
#include "Combat/AgCombatSubsystem.h"
#include "Components/CapsuleComponent.h"
#include "Core/AgGameplayTags.h"
#include "Data/AgQuestData.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Game/AgEnemySpawner.h"
#include "Game/AgGameState.h"
#include "Game/AgSaveSubsystem.h"
#include "Level/AgLockDoor.h"

namespace AgQuestSubsystemPrivate
{
	/** 나타난 적과 겹친 다른 캐릭터를 엔진이 찾은 겹치지 않는 가까운 자리로 옮깁니다. */
	void PushOverlappingCharacters(const TArray<AAgEnemyCharacter*>& Enemies)
	{
		for (const AAgEnemyCharacter* Enemy : Enemies)
		{
			const UCapsuleComponent& Capsule = *Enemy->GetCapsuleComponent();
			TArray<FOverlapResult> Overlaps;
			Enemy->GetWorld()->OverlapMultiByObjectType(Overlaps, Capsule.GetComponentLocation(), Capsule.GetComponentQuat(), FCollisionObjectQueryParams(ECC_Pawn), Capsule.GetCollisionShape());
			for (const FOverlapResult& Overlap : Overlaps)
			{
				AAgCharacterBase* Character = Cast<AAgCharacterBase>(Overlap.GetActor());
				if (Character && !Character->IsDead() && !Enemies.Contains(Character))
				{
					Character->TeleportTo(Character->GetActorLocation(), Character->GetActorRotation());
				}
			}
		}
	}
} // namespace AgQuestSubsystemPrivate

void UAgQuestSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	const UAgSaveSubsystem& SaveSubsystem = UAgSaveSubsystem::Get(this);
	for (const TPair<FName, FAgQuestData>& Quest : UAgQuestSet::GetQuests())
	{
		if (SaveSubsystem.IsQuestCompleted(InWorld, Quest.Key))
		{
			Progresses.Add(Quest.Key).State = EAgQuestState::Completed;
		}
	}
	InWorld.GetSubsystem<UAgCombatSubsystem>()->OnGroupDefeated.AddUObject(this, &ThisClass::HandleGroupDefeated);
}

EAgQuestState UAgQuestSubsystem::GetState(FName QuestId) const
{
	const FAgQuestProgress* Progress = Progresses.Find(QuestId);
	return Progress ? Progress->State : EAgQuestState::Waiting;
}

bool UAgQuestSubsystem::CanActivateDevice(FName DeviceId, TConstArrayView<FName> QuestIds) const
{
	bool bUnsatisfied = false;
	for (FName QuestId : QuestIds)
	{
		if (GetState(QuestId) != EAgQuestState::Waiting)
		{
			return false;
		}
		const FAgQuestData* Quest = UAgQuestSet::FindQuest(QuestId);
		const FAgQuestProgress* Progress = Progresses.Find(QuestId);
		for (int32 Index = 0; Quest && Index < Quest->Conditions.Num(); ++Index)
		{
			const FAgQuestCondition& Condition = Quest->Conditions[Index];
			bUnsatisfied |= Condition.Type == EAgQuestConditionType::DeviceActivated && Condition.Device == DeviceId &&
			                !(Progress && Progress->SatisfiedConditions.Contains(Index));
		}
	}
	return bUnsatisfied;
}

void UAgQuestSubsystem::ActivateDevice(FName DeviceId)
{
	if (IsStageResultDecided())
	{
		return;
	}
	for (const TPair<FName, FAgQuestData>& Quest : UAgQuestSet::GetQuests())
	{
		for (int32 Index = 0; Index < Quest.Value.Conditions.Num(); ++Index)
		{
			const FAgQuestCondition& Condition = Quest.Value.Conditions[Index];
			if (Condition.Type == EAgQuestConditionType::DeviceActivated && Condition.Device == DeviceId)
			{
				SatisfyCondition(Quest.Key, Index);
			}
		}
	}
}

void UAgQuestSubsystem::ResetOnRest()
{
	const UAgSaveSubsystem& SaveSubsystem = UAgSaveSubsystem::Get(this);
	for (TMap<FName, FAgQuestProgress>::TIterator It = Progresses.CreateIterator(); It; ++It)
	{
		if (!SaveSubsystem.IsQuestCompleted(*GetWorld(), It->Key))
		{
			It.RemoveCurrent();
		}
	}
	OnQuestChanged.Broadcast();
}

void UAgQuestSubsystem::SatisfyCondition(FName QuestId, int32 ConditionIndex)
{
	const FAgQuestData* Quest = UAgQuestSet::FindQuest(QuestId);
	FAgQuestProgress& Progress = Progresses.FindOrAdd(QuestId);
	if (!Quest || Progress.State != EAgQuestState::Waiting)
	{
		return;
	}
	Progress.SatisfiedConditions.Add(ConditionIndex);
	const bool bStart = Progress.SatisfiedConditions.Num() == Quest->Conditions.Num();
	if (bStart)
	{
		Progress.State = EAgQuestState::InProgress;
	}
	OnQuestChanged.Broadcast();
	if (bStart)
	{
		StartNextAction(QuestId);
	}
}

void UAgQuestSubsystem::StartNextAction(FName QuestId)
{
	const FAgQuestData* Quest = UAgQuestSet::FindQuest(QuestId);
	if (!Quest)
	{
		return;
	}
	const int32 ActionIndex = ++Progresses.FindChecked(QuestId).ActionIndex;
	if (Quest->Actions.IsValidIndex(ActionIndex))
	{
		StartAction(QuestId, Quest->Actions[ActionIndex]);
	}
	else
	{
		CompleteQuest(QuestId);
	}
}

void UAgQuestSubsystem::CompleteQuest(FName QuestId)
{
	const FAgQuestData& Quest = *UAgQuestSet::FindQuest(QuestId);
	for (const FAgQuestResult& Result : Quest.Results)
	{
		ApplyResult(QuestId, Result);
	}
	Progresses.FindChecked(QuestId).State = EAgQuestState::Completed;
	OnQuestChanged.Broadcast();

	for (const TPair<FName, FAgQuestData>& Next : UAgQuestSet::GetQuests())
	{
		for (int32 Index = 0; Index < Next.Value.Conditions.Num(); ++Index)
		{
			const FAgQuestCondition& Condition = Next.Value.Conditions[Index];
			if (Condition.Type == EAgQuestConditionType::QuestCompleted && Condition.Quest == QuestId)
			{
				SatisfyCondition(Next.Key, Index);
			}
		}
	}
}

void UAgQuestSubsystem::StartAction(FName QuestId, const FAgQuestAction& Action)
{
	switch (Action.Type)
	{
		case EAgQuestActionType::Wave:
			// HandleGroupDefeated가 끝냅니다.
			SpawnWave(Action.Wave);
			break;
		case EAgQuestActionType::Save:
			UAgSaveSubsystem::Get(this).AddCompletedQuest(*GetWorld(), QuestId);
			StartNextAction(QuestId);
			break;
	}
}

void UAgQuestSubsystem::ApplyResult(FName QuestId, const FAgQuestResult& Result)
{
	switch (Result.Type)
	{
		case EAgQuestResultType::UnlockDoor:
			for (TActorIterator<AAgLockDoor> It(GetWorld()); It; ++It)
			{
				It->UnlockQuestCondition(QuestId);
			}
			break;
	}
}

void UAgQuestSubsystem::SpawnWave(FName WaveId)
{
	TArray<AAgEnemyCharacter*> Enemies;
	for (TActorIterator<AAgEnemySpawner> It(GetWorld()); It; ++It)
	{
		if (It->GetWaveId() == WaveId)
		{
			It->Spawn();
			if (AAgEnemyCharacter* Enemy = It->GetEnemy())
			{
				Enemies.Add(Enemy);
			}
		}
	}
	if (Enemies.IsEmpty())
	{
		// 싸우지 않았는데 다음으로 넘어가면 원인을 찾기 어려우므로 진행 중에 머뭅니다.
		UE_LOG(LogAg, Error, TEXT("Wave %s spawned no enemies, so its quest can't progress. Check WaveId of the enemy spawners."), *WaveId.ToString());
		return;
	}
	AgQuestSubsystemPrivate::PushOverlappingCharacters(Enemies);
	for (const AAgEnemyCharacter* Enemy : Enemies)
	{
		FGameplayCueParameters CueParameters;
		CueParameters.Location = Enemy->GetActorLocation();
		Enemy->GetAbilitySystemComponent()->ExecuteGameplayCue(AgGameplayTags::GameplayCue_EnemyAppear, CueParameters);
	}
}

void UAgQuestSubsystem::HandleGroupDefeated(FName GroupId)
{
	if (IsStageResultDecided())
	{
		return;
	}
	for (const TPair<FName, FAgQuestData>& Quest : UAgQuestSet::GetQuests())
	{
		const FAgQuestProgress* Progress = Progresses.Find(Quest.Key);
		if (Progress && Progress->State == EAgQuestState::InProgress && Quest.Value.Actions.IsValidIndex(Progress->ActionIndex))
		{
			const FAgQuestAction& Action = Quest.Value.Actions[Progress->ActionIndex];
			if (Action.Type == EAgQuestActionType::Wave && Action.Wave == GroupId)
			{
				StartNextAction(Quest.Key);
				return;
			}
		}
	}
}

bool UAgQuestSubsystem::IsStageResultDecided() const
{
	const AAgGameState* StageState = GetWorld()->GetGameState<AAgGameState>();
	return StageState && StageState->IsStageResultDecided();
}
