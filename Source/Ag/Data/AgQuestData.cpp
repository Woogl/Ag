// Copyright Woogle. All Rights Reserved.

#include "Data/AgQuestData.h"

#include "Core/AgJsonReader.h"

bool FAgQuestData::HasAction(EAgQuestActionType Type) const
{
	return Actions.ContainsByPredicate([Type](const FAgQuestAction& Action)
	{ return Action.Type == Type; });
}

bool FAgQuestData::HasResult(EAgQuestResultType Type) const
{
	return Results.ContainsByPredicate([Type](const FAgQuestResult& Result)
	{ return Result.Type == Type; });
}

TArray<FString> UAgQuestSet::GetQuestIds()
{
	TArray<FString> Ids;
	for (const TPair<FName, FAgQuestData>& Quest : GetQuests())
	{
		Ids.Add(Quest.Key.ToString());
	}
	return Ids;
}

TArray<FString> UAgQuestSet::GetWaveIds()
{
	TArray<FString> Ids;
	for (const TPair<FName, FAgQuestData>& Quest : GetQuests())
	{
		for (const FAgQuestAction& Action : Quest.Value.Actions)
		{
			if (Action.Type == EAgQuestActionType::Wave)
			{
				Ids.AddUnique(Action.Wave.ToString());
			}
		}
	}
	return Ids;
}

TArray<FString> UAgQuestSet::GetDeviceIds()
{
	TArray<FString> Ids;
	for (const TPair<FName, FAgQuestData>& Quest : GetQuests())
	{
		for (const FAgQuestCondition& Condition : Quest.Value.Conditions)
		{
			if (Condition.Type == EAgQuestConditionType::DeviceActivated)
			{
				Ids.AddUnique(Condition.Device.ToString());
			}
		}
	}
	return Ids;
}

bool UAgQuestSet::ReadJson(FAgJsonReader& Reader, FName Key)
{
	const bool bRead = ReadJsonInto(Reader, GET_MEMBER_NAME_CHECKED(UAgQuestSet, Quests));
	return CheckQuests() && bRead;
}

bool UAgQuestSet::CheckQuests() const
{
	bool bValid = true;
	TSet<FName> Waves;
	for (const TPair<FName, FAgQuestData>& Pair : Quests)
	{
		const FAgQuestData& Quest = Pair.Value;
		const FString Path = GetJsonPath() + TEXT(": ") + Pair.Key.ToString();
		if (Quest.Conditions.IsEmpty() || Quest.Actions.IsEmpty())
		{
			bValid = FAgJsonReader::ReportError(Path, TEXT("needs at least one condition and one action"));
		}
		for (const FAgQuestCondition& Condition : Quest.Conditions)
		{
			if (Condition.Type == EAgQuestConditionType::DeviceActivated)
			{
				if (Condition.Device.IsNone())
				{
					bValid = FAgJsonReader::ReportError(Path, TEXT("DeviceActivated needs Device"));
				}
				continue;
			}
			const FAgQuestData* Target = Quests.Find(Condition.Quest);
			if (!Target)
			{
				bValid = FAgJsonReader::ReportError(Path, TEXT("QuestCompleted needs Quest"));
			}
			// 저장된 퀘스트는 다시 완료되지 않으므로, 뒤에 이은 퀘스트는 도중에 사망하면 다시 시작할 수 없습니다.
			else if (Target->HasAction(EAgQuestActionType::Save))
			{
				bValid = FAgJsonReader::ReportError(Path, Condition.Quest.ToString() + TEXT(" has a Save action, so no quest can follow it"));
			}
		}
		for (int32 Index = 0; Index < Quest.Actions.Num(); ++Index)
		{
			const FAgQuestAction& Action = Quest.Actions[Index];
			if (Action.Type == EAgQuestActionType::Save)
			{
				if (Index != Quest.Actions.Num() - 1)
				{
					bValid = FAgJsonReader::ReportError(Path, TEXT("Save must be the last action"));
				}
				continue;
			}
			bool bDuplicate = false;
			Waves.Add(Action.Wave, &bDuplicate);
			if (Action.Wave.IsNone())
			{
				bValid = FAgJsonReader::ReportError(Path, TEXT("Wave action needs Wave"));
			}
			else if (bDuplicate)
			{
				bValid = FAgJsonReader::ReportError(Path, Action.Wave.ToString() + TEXT(" is used by more than one Wave action"));
			}
		}
		// 저장하지 않고 문을 풀면 다시 시작할 때 문이 도로 잠깁니다.
		if (Quest.HasResult(EAgQuestResultType::UnlockDoor) && !Quest.HasAction(EAgQuestActionType::Save))
		{
			bValid = FAgJsonReader::ReportError(Path, TEXT("UnlockDoor needs a Save action"));
		}
	}
	return bValid;
}
