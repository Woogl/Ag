// Copyright Woogle. All Rights Reserved.

#include "Interaction/AgWaveDevice.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/AgCollision.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"
#include "Game/AgQuestSubsystem.h"

#if WITH_EDITOR
#include "AI/AgPatrolRoute.h"
#include "Data/AgQuestData.h"
#include "EngineUtils.h"
#include "Game/AgEnemySpawner.h"
#include "Level/AgLockDoor.h"
#include "Logging/MessageLog.h"
#include "Logging/TokenizedMessage.h"
#endif

AAgWaveDevice::AAgWaveDevice()
{
#if WITH_EDITORONLY_DATA
	// 웨이브 도중 플레이어가 멀어져도 내려가지 않게 항상 로드합니다.
	bIsSpatiallyLoaded = false;
#endif

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(RootComponent);

	ActivatedMark = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ActivatedMark"));
	ActivatedMark->SetupAttachment(RootComponent);
	ActivatedMark->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	ActivatedMark->SetVisibility(false);

	PromptPoint = CreateDefaultSubobject<USceneComponent>(TEXT("PromptPoint"));
	PromptPoint->SetupAttachment(RootComponent);

	InteractionRange = CreateDefaultSubobject<USphereComponent>(TEXT("InteractionRange"));
	InteractionRange->SetupAttachment(PromptPoint);
	InteractionRange->SetCollisionProfileName(AgCollision::InteractionRangeProfile);
}

FText AAgWaveDevice::GetInteractionText() const
{
	return InteractionText;
}

FVector AAgWaveDevice::GetInteractionLocation() const
{
	return PromptPoint->GetComponentLocation();
}

void AAgWaveDevice::Interact(AAgPlayerCharacter& Player)
{
	GetWorld()->GetSubsystem<UAgQuestSubsystem>()->ActivateDevice(DeviceId);
}

#if WITH_EDITOR
void AAgWaveDevice::CheckForErrors()
{
	Super::CheckForErrors();

	TArray<TSharedRef<FTokenizedMessage>> Messages;
	const auto Warn = [this, &Messages](const FString& Text)
	{
		Messages.Add(AAgPatrolRoute::MakeWarning(*this, Text));
	};

	if (DeviceId.IsNone())
	{
		Warn(TEXT("DeviceId is not set, so this device starts nothing."));
	}
	for (TActorIterator<AAgWaveDevice> It(GetWorld()); It; ++It)
	{
		if (*It != this && !DeviceId.IsNone() && It->DeviceId == DeviceId)
		{
			Warn(FString::Printf(TEXT("%s has the same DeviceId '%s'."), *It->GetActorLabel(), *DeviceId.ToString()));
		}
	}

	bool bHasDeviceQuest = false;
	for (const TPair<FName, FAgQuestData>& Quest : UAgQuestSet::GetQuests())
	{
		bool bActivatedHere = false;
		bool bFollowsListed = false;
		for (const FAgQuestCondition& Condition : Quest.Value.Conditions)
		{
			bActivatedHere |= Condition.Type == EAgQuestConditionType::DeviceActivated && Condition.Device == DeviceId;
			bFollowsListed |= Condition.Type == EAgQuestConditionType::QuestCompleted && Quests.Contains(Condition.Quest);
		}
		bHasDeviceQuest |= bActivatedHere;
		if ((bActivatedHere || bFollowsListed) && !Quests.Contains(Quest.Key))
		{
			Warn(FString::Printf(TEXT("Quest '%s' belongs to this device but is missing in Quests."), *Quest.Key.ToString()));
		}
	}
	if (!DeviceId.IsNone() && !bHasDeviceQuest)
	{
		Warn(FString::Printf(TEXT("No quest has a DeviceActivated condition for '%s'."), *DeviceId.ToString()));
	}

	for (FName QuestId : Quests)
	{
		const FAgQuestData* Quest = UAgQuestSet::FindQuest(QuestId);
		if (!Quest)
		{
			Warn(FString::Printf(TEXT("Quest '%s' is missing in Quests.json."), *QuestId.ToString()));
			continue;
		}
		for (const FAgQuestAction& Action : Quest->Actions)
		{
			bool bHasSpawner = false;
			for (TActorIterator<AAgEnemySpawner> It(GetWorld()); It; ++It)
			{
				bHasSpawner |= It->GetWaveId() == Action.Wave;
			}
			if (Action.Type == EAgQuestActionType::Wave && !bHasSpawner)
			{
				Warn(FString::Printf(TEXT("Wave '%s' has no enemy spawner."), *Action.Wave.ToString()));
			}
		}
		bool bHasDoor = false;
		for (TActorIterator<AAgLockDoor> It(GetWorld()); It; ++It)
		{
			bHasDoor |= It->GetConditions().ContainsByPredicate([QuestId](const FAgLockCondition& Condition)
			{ return Condition.Type == EAgLockConditionType::Quest && Condition.QuestId == QuestId; });
		}
		if (Quest->HasResult(EAgQuestResultType::UnlockDoor) && !bHasDoor)
		{
			Warn(FString::Printf(TEXT("No lock door has a Quest condition for '%s'."), *QuestId.ToString()));
		}
	}
	FMessageLog(TEXT("MapCheck")).AddMessages(Messages);
}
#endif

void AAgWaveDevice::BeginPlay()
{
	Super::BeginPlay();

	GetWorld()->GetSubsystem<UAgQuestSubsystem>()->OnQuestChanged.AddUObject(this, &ThisClass::UpdateState);
	UpdateState();
}

void AAgWaveDevice::UpdateState()
{
	const bool bUsable = GetWorld()->GetSubsystem<UAgQuestSubsystem>()->CanActivateDevice(DeviceId, Quests);
	InteractionRange->SetCollisionEnabled(bUsable ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
	ActivatedMark->SetVisibility(!bUsable);
}
