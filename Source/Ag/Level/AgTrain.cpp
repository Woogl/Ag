// Copyright Woogle. All Rights Reserved.

#include "Level/AgTrain.h"

#include "Character/AgCharacterBase.h"
#include "Character/AgPlayerCharacter.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/AgCollision.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Game/AgEnemySpawner.h"
#include "Game/AgSaveSubsystem.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Internationalization/StringTableRegistry.h"
#include "Level/AgLockDoor.h"
#include "Level/AgRail.h"

namespace AgTrainPrivate
{
	constexpr float StartPromptHeight = 120.f;
	constexpr float StartInteractionRadius = 200.f;
	const FVector DefaultInteriorExtent(600.f, 200.f, 200.f);
} // namespace AgTrainPrivate

AAgTrain::AAgTrain()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent->SetMobility(EComponentMobility::Movable);

	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(RootComponent);
	BodyMesh->SetMobility(EComponentMobility::Movable);
	BodyMesh->SetCollisionProfileName(UCollisionProfile::BlockAllDynamic_ProfileName);
	BodyMesh->SetCollisionResponseToChannel(ECC_AgDamage, ECR_Block);
	BodyMesh->SetCanEverAffectNavigation(false);

	InteriorVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("InteriorVolume"));
	InteriorVolume->SetupAttachment(RootComponent);
	InteriorVolume->SetMobility(EComponentMobility::Movable);
	InteriorVolume->SetBoxExtent(AgTrainPrivate::DefaultInteriorExtent);
	InteriorVolume->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	InteriorVolume->SetCanEverAffectNavigation(false);

	EntranceDoorPoint = CreateDefaultSubobject<USceneComponent>(TEXT("EntranceDoorPoint"));
	EntranceDoorPoint->SetupAttachment(RootComponent);
	EntranceDoorPoint->SetMobility(EComponentMobility::Movable);
	EntranceDoorClass = AAgLockDoor::StaticClass();

	RearDoorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RearDoorMesh"));
	RearDoorMesh->SetupAttachment(RootComponent);
	RearDoorMesh->SetMobility(EComponentMobility::Movable);
	RearDoorMesh->SetCollisionProfileName(UCollisionProfile::BlockAllDynamic_ProfileName);
	RearDoorMesh->SetCollisionResponseToChannel(ECC_AgDamage, ECR_Block);
	RearDoorMesh->SetCanEverAffectNavigation(false);

	StartDeviceRoot = CreateDefaultSubobject<USceneComponent>(TEXT("StartDeviceRoot"));
	StartDeviceRoot->SetupAttachment(RootComponent);
	StartDeviceRoot->SetMobility(EComponentMobility::Movable);

	StartDeviceMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StartDeviceMesh"));
	StartDeviceMesh->SetupAttachment(StartDeviceRoot);
	StartDeviceMesh->SetMobility(EComponentMobility::Movable);
	StartDeviceMesh->SetCanEverAffectNavigation(false);

	StartPromptPoint = CreateDefaultSubobject<USceneComponent>(TEXT("StartPromptPoint"));
	StartPromptPoint->SetupAttachment(StartDeviceRoot);
	StartPromptPoint->SetRelativeLocation(FVector(0., 0., AgTrainPrivate::StartPromptHeight));

	StartInteractionRange = CreateDefaultSubobject<USphereComponent>(TEXT("StartInteractionRange"));
	StartInteractionRange->SetupAttachment(StartPromptPoint);
	StartInteractionRange->SetSphereRadius(AgTrainPrivate::StartInteractionRadius);
	StartInteractionRange->SetCollisionProfileName(AgCollision::InteractionRangeProfile);

	InteractionText = FText::FromStringTable(FName(TEXT("StringTable")), TEXT("Interaction.StartTrain"));
}

bool AAgTrain::CanStart(const AAgPlayerCharacter& Player) const
{
	return Rail && Rail->IsAtStart() && IsCharacterInside(Player);
}

void AAgTrain::StartTrain()
{
	if (!Rail || !Rail->IsAtStart())
	{
		return;
	}
	SetRearDoorOpen(true);
	StartInteractionRange->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Rail->StartMoving();
}

void AAgTrain::ResetOnRest()
{
	if (Rail)
	{
		Rail->ResetToStart();
	}
	ApplyStateFromProgress();
}

bool AAgTrain::IsCharacterInside(const AAgCharacterBase& Character) const
{
	if (!InteriorVolume)
	{
		return false;
	}
	const FVector LocalLocation = InteriorVolume->GetComponentTransform().InverseTransformPositionNoScale(Character.GetActorLocation());
	const FVector Extent = InteriorVolume->GetScaledBoxExtent();
	return FMath::Abs(LocalLocation.X) <= Extent.X && FMath::Abs(LocalLocation.Y) <= Extent.Y && FMath::Abs(LocalLocation.Z) <= Extent.Z;
}

bool AAgTrain::IsRearDoorOpen() const
{
	return bRearDoorOpen;
}

bool AAgTrain::IsEntranceDoorLocked() const
{
	return EntranceDoor && EntranceDoor->IsLocked();
}

void AAgTrain::SetRail(AAgRail* InRail)
{
	if (Rail == InRail)
	{
		return;
	}
	if (Rail)
	{
		if (CartMovedHandle.IsValid())
		{
			Rail->OnCartMoved.Remove(CartMovedHandle);
			CartMovedHandle.Reset();
		}
		if (RailMoveStateHandle.IsValid())
		{
			Rail->OnMoveStateChanged.Remove(RailMoveStateHandle);
			RailMoveStateHandle.Reset();
		}
	}
	Rail = InRail;
	if (EntranceDoor)
	{
		EntranceDoor->SetRail(Rail);
	}
	if (HasActorBegunPlay() && Rail)
	{
		CartMovedHandle = Rail->OnCartMoved.AddUObject(this, &ThisClass::HandleCartMoved);
		RailMoveStateHandle = Rail->OnMoveStateChanged.AddUObject(this, &ThisClass::HandleRailMoveStateChanged);
		UpdateStartInteractionCollision();
	}
}

void AAgTrain::SetEnemySpawner(AAgEnemySpawner* InEnemySpawner)
{
	EnemySpawner = InEnemySpawner;
	if (HasActorBegunPlay())
	{
		ApplyStateFromProgress();
	}
}

FText AAgTrain::GetInteractionText() const
{
	return InteractionText;
}

FVector AAgTrain::GetInteractionLocation() const
{
	return StartPromptPoint->GetComponentLocation();
}

bool AAgTrain::CanInteract(const AAgPlayerCharacter& Player) const
{
	return CanStart(Player);
}

void AAgTrain::Interact(AAgPlayerCharacter& Player)
{
	if (CanStart(Player))
	{
		StartTrain();
	}
}

void AAgTrain::BeginPlay()
{
	Super::BeginPlay();

	if (UWorld* World = GetWorld())
	{
		TSubclassOf<AAgLockDoor> DoorClass = EntranceDoorClass ? EntranceDoorClass : TSubclassOf<AAgLockDoor>(AAgLockDoor::StaticClass());
		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = this;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		EntranceDoor = World->SpawnActor<AAgLockDoor>(DoorClass, EntranceDoorPoint->GetComponentTransform(), SpawnParams);
		if (EntranceDoor)
		{
			EntranceDoor->AttachToComponent(EntranceDoorPoint, FAttachmentTransformRules::SnapToTargetIncludingScale);
		}
	}
	if (Rail)
	{
		if (EntranceDoor)
		{
			EntranceDoor->SetRail(Rail);
		}
		CartMovedHandle = Rail->OnCartMoved.AddUObject(this, &ThisClass::HandleCartMoved);
		RailMoveStateHandle = Rail->OnMoveStateChanged.AddUObject(this, &ThisClass::HandleRailMoveStateChanged);
	}
	ApplyStateFromProgress();
}

void AAgTrain::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (EntranceDoor)
	{
		EntranceDoor->Destroy();
		EntranceDoor = nullptr;
	}
	if (Rail)
	{
		if (CartMovedHandle.IsValid())
		{
			Rail->OnCartMoved.Remove(CartMovedHandle);
			CartMovedHandle.Reset();
		}
		if (RailMoveStateHandle.IsValid())
		{
			Rail->OnMoveStateChanged.Remove(RailMoveStateHandle);
			RailMoveStateHandle.Reset();
		}
	}
	Super::EndPlay(EndPlayReason);
}

void AAgTrain::SetRearDoorOpen(bool bOpen)
{
	bRearDoorOpen = bOpen;
	if (bRearDoorOpen)
	{
		RearDoorMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		RearDoorMesh->SetVisibility(false);
	}
	else
	{
		RearDoorMesh->SetCollisionProfileName(UCollisionProfile::BlockAllDynamic_ProfileName);
		RearDoorMesh->SetCollisionResponseToChannel(ECC_AgDamage, ECR_Block);
		RearDoorMesh->SetVisibility(true);
	}
}

void AAgTrain::ApplyStateFromProgress()
{
	const bool bDefeated = EnemySpawner && UAgSaveSubsystem::Get(this).IsSpawnerDefeated(*EnemySpawner);
	// 슈퍼 테러리스트를 쓰러뜨린 뒤에는 재탑승 상태(뒷문 열림), 아니면 출발 전 상태(뒷문 닫힘)입니다.
	SetRearDoorOpen(bDefeated);
	UpdateStartInteractionCollision();
}

void AAgTrain::UpdateStartInteractionCollision()
{
	const bool bAtStart = Rail && Rail->IsAtStart();
	if (bAtStart)
	{
		StartInteractionRange->SetCollisionProfileName(AgCollision::InteractionRangeProfile);
		StartInteractionRange->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	}
	else
	{
		StartInteractionRange->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
}

void AAgTrain::HandleCartMoved(AActor* Cart, const FTransform& OldTransform, const FTransform& NewTransform)
{
	if (Cart != this || !InteriorVolume)
	{
		return;
	}
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	const FTransform OldInteriorTransform = InteriorVolume->GetRelativeTransform() * OldTransform;
	const FVector InteriorExtent = InteriorVolume->GetScaledBoxExtent();
	const FQuat DeltaQuat = NewTransform.GetRotation() * OldTransform.GetRotation().Inverse();
	const double DeltaYaw = DeltaQuat.Rotator().Yaw;

	for (TActorIterator<AAgCharacterBase> It(World); It; ++It)
	{
		AAgCharacterBase* Character = *It;
		if (!Character || IsBasedOnTrain(*Character))
		{
			continue;
		}
		const FVector OldLocal = OldInteriorTransform.InverseTransformPositionNoScale(Character->GetActorLocation());
		if (FMath::Abs(OldLocal.X) > InteriorExtent.X || FMath::Abs(OldLocal.Y) > InteriorExtent.Y || FMath::Abs(OldLocal.Z) > InteriorExtent.Z)
		{
			continue;
		}
		// 공중(점프·피격 띄우기 등)에서는 엔진 BasedMovement가 풀리므로 열차의 이동·회전량을 직접 따라갑니다.
		const FVector OldLocation = Character->GetActorLocation();
		const FVector TargetLocation = NewTransform.TransformPosition(OldTransform.InverseTransformPosition(OldLocation));
		const FVector DeltaLocation = TargetLocation - OldLocation;
		if (!DeltaLocation.IsNearlyZero())
		{
			Character->AddActorWorldOffset(DeltaLocation, true);
		}
		if (!FMath::IsNearlyZero(DeltaYaw))
		{
			FRotator Rotation = Character->GetActorRotation();
			Rotation.Yaw += DeltaYaw;
			Character->SetActorRotation(Rotation);
		}
	}
}

void AAgTrain::HandleRailMoveStateChanged(bool bMoving)
{
	UpdateStartInteractionCollision();
}

bool AAgTrain::IsBasedOnTrain(const AAgCharacterBase& Character) const
{
	const UPrimitiveComponent* Base = Cast<UPrimitiveComponent>(Character.GetMovementBaseObject());
	if (!Base)
	{
		return false;
	}
	const AActor* BaseOwner = Base->GetOwner();
	return BaseOwner == this || (BaseOwner && BaseOwner->IsAttachedTo(this));
}
