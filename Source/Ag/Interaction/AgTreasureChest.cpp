// Copyright Woogle. All Rights Reserved.

#include "Interaction/AgTreasureChest.h"

#include "Ag.h"
#include "Character/AgPlayerCharacter.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/AgCollision.h"
#include "Engine/CollisionProfile.h"
#include "Data/AgItemData.h"
#include "Game/AgPlayerController.h"
#include "Game/AgSaveSubsystem.h"
#include "Item/AgInventoryComponent.h"

AAgTreasureChest::AAgTreasureChest()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(RootComponent);

	LidHinge = CreateDefaultSubobject<USceneComponent>(TEXT("LidHinge"));
	LidHinge->SetupAttachment(RootComponent);

	// 열린 뚜껑이 벽에 걸리거나 캐릭터를 밀지 않게, 막는 것은 몸통만 합니다.
	Lid = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Lid"));
	Lid->SetupAttachment(LidHinge);
	Lid->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);

	RemainingMark = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RemainingMark"));
	RemainingMark->SetupAttachment(RootComponent);
	RemainingMark->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	RemainingMark->SetVisibility(false);

	PromptPoint = CreateDefaultSubobject<USceneComponent>(TEXT("PromptPoint"));
	PromptPoint->SetupAttachment(RootComponent);

	InteractionRange = CreateDefaultSubobject<USphereComponent>(TEXT("InteractionRange"));
	InteractionRange->SetupAttachment(PromptPoint);
	InteractionRange->SetCollisionProfileName(AgCollision::InteractionRangeProfile);
}

FText AAgTreasureChest::GetInteractionText() const
{
	return InteractionText;
}

FVector AAgTreasureChest::GetInteractionLocation() const
{
	return PromptPoint->GetComponentLocation();
}

void AAgTreasureChest::Interact(AAgPlayerCharacter& Player)
{
	const AAgPlayerController* Controller = Player.GetController<AAgPlayerController>();
	UAgInventoryComponent* Inventory = Controller ? Controller->GetInventory() : nullptr;
	if (!Inventory)
	{
		return;
	}

	UAgSaveSubsystem& SaveSubsystem = UAgSaveSubsystem::Get(this);
	const bool bWasOpened = SaveSubsystem.FindChestItems(*this) != nullptr;
	TMap<FName, int32> Remaining = GetRemainingItems();
	SaveSubsystem.SaveTogether([this, &SaveSubsystem, Inventory, &Remaining]()
	{
		for (TMap<FName, int32>::TIterator It = Remaining.CreateIterator(); It; ++It)
		{
			It->Value -= Inventory->AddItem(It->Key, It->Value);
			if (It->Value <= 0)
			{
				It.RemoveCurrent();
			}
		}
		SaveSubsystem.SetChestItems(*this, Remaining);
	});

	if (!bWasOpened)
	{
		OpenElapsed = 0.f;
		SetActorTickEnabled(true);
	}
	UpdateState(Remaining);
}

void AAgTreasureChest::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	OpenElapsed += DeltaSeconds;
	const float Alpha = OpenTime > 0.f ? FMath::Min(OpenElapsed / OpenTime, 1.f) : 1.f;
	LidHinge->SetRelativeRotation(FQuat::Slerp(FQuat::Identity, OpenRotation.Quaternion(), FMath::InterpEaseOut(0.f, 1.f, Alpha, 2.f)));
	if (Alpha >= 1.f)
	{
		SetActorTickEnabled(false);
	}
}

void AAgTreasureChest::BeginPlay()
{
	Super::BeginPlay();

	for (const TPair<FName, int32>& Item : Items)
	{
		if (!UAgItemSet::FindItem(Item.Key))
		{
			UE_LOG(LogAg, Error, TEXT("%s: item %s is missing in Items"), *GetName(), *Item.Key.ToString());
		}
	}

	if (UAgSaveSubsystem::Get(this).FindChestItems(*this))
	{
		LidHinge->SetRelativeRotation(OpenRotation);
		UpdateState(GetRemainingItems());
	}
}

TMap<FName, int32> AAgTreasureChest::GetRemainingItems() const
{
	const TMap<FName, int32>* Saved = UAgSaveSubsystem::Get(this).FindChestItems(*this);
	TMap<FName, int32> Remaining = Saved ? *Saved : Items;
	for (TMap<FName, int32>::TIterator It = Remaining.CreateIterator(); It; ++It)
	{
		if (It->Value <= 0 || !UAgItemSet::FindItem(It->Key))
		{
			It.RemoveCurrent();
		}
	}
	return Remaining;
}

void AAgTreasureChest::UpdateState(const TMap<FName, int32>& Remaining)
{
	if (Remaining.IsEmpty())
	{
		InteractionRange->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	RemainingMark->SetVisibility(!Remaining.IsEmpty());
}

TArray<FString> AAgTreasureChest::GetItemIds() const
{
	TArray<FString> Options;
	for (const TPair<FName, FAgItemData>& Item : UAgItemSet::GetItems())
	{
		Options.Add(Item.Key.ToString());
	}
	return Options;
}
