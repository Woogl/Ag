// Copyright Woogle. All Rights Reserved.

#include "Level/AgLockDoorComponent.h"

#include "Character/AgCharacterBase.h"
#include "Components/CapsuleComponent.h"
#include "Core/AgCollision.h"
#include "Engine/CollisionProfile.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Level/AgRail.h"

namespace AgLockDoorComponentPrivate
{
	constexpr float PushClearance = 5.f;
	const FVector FallbackHalfExtent(20.f, 100.f, 150.f);
} // namespace AgLockDoorComponentPrivate

UAgLockDoorComponent::UAgLockDoorComponent()
{
	Mobility = EComponentMobility::Movable;
	SetCanEverAffectNavigation(false);
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetVisibility(false);
}

bool UAgLockDoorComponent::IsLocked() const
{
	return bLocked;
}

void UAgLockDoorComponent::SetRail(AAgRail* InRail)
{
	if (Rail == InRail && RailMoveStateHandle.IsValid())
	{
		return;
	}
	UnbindRail();
	Rail = InRail;
	if (HasBegunPlay())
	{
		BindRail(Rail);
	}
}

void UAgLockDoorComponent::SetLocked(bool bNewLocked)
{
	if (bLocked == bNewLocked)
	{
		return;
	}
	bLocked = bNewLocked;
	ApplyLockedState(bLocked);
}

void UAgLockDoorComponent::BeginPlay()
{
	Super::BeginPlay();

	if (Rail)
	{
		BindRail(Rail);
	}
	else
	{
		ApplyLockedState(false);
	}
}

void UAgLockDoorComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnbindRail();
	Super::EndPlay(EndPlayReason);
}

void UAgLockDoorComponent::BindRail(AAgRail* InRail)
{
	if (!InRail)
	{
		return;
	}
	RailMoveStateHandle = InRail->OnMoveStateChanged.AddUObject(this, &ThisClass::HandleRailMoveStateChanged);
	const bool bShouldLock = InRail->IsMoving();
	const bool bWasLocked = bLocked;
	bLocked = bShouldLock;
	ApplyLockedState(bLocked && !bWasLocked);
}

void UAgLockDoorComponent::UnbindRail()
{
	if (Rail && RailMoveStateHandle.IsValid())
	{
		Rail->OnMoveStateChanged.Remove(RailMoveStateHandle);
	}
	RailMoveStateHandle.Reset();
}

void UAgLockDoorComponent::HandleRailMoveStateChanged(bool bMoving)
{
	SetLocked(bMoving);
}

void UAgLockDoorComponent::ApplyLockedState(bool bPushCharacters)
{
	if (bLocked)
	{
		if (bPushCharacters)
		{
			PushOverlappingCharactersInward();
		}
		SetCollisionProfileName(UCollisionProfile::BlockAllDynamic_ProfileName);
		SetCollisionResponseToChannel(ECC_AgDamage, ECR_Block);
		SetVisibility(true);
	}
	else
	{
		SetCollisionEnabled(ECollisionEnabled::NoCollision);
		SetVisibility(false);
	}
}

void UAgLockDoorComponent::PushOverlappingCharactersInward() const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	FVector LocalHalfExtent = AgLockDoorComponentPrivate::FallbackHalfExtent;
	FVector LocalCenter = FVector::ZeroVector;
	if (const UStaticMesh* Mesh = GetStaticMesh())
	{
		const FBox LocalBox = Mesh->GetBoundingBox();
		LocalHalfExtent = LocalBox.GetExtent() * GetComponentScale().GetAbs();
		LocalCenter = LocalBox.GetCenter() * GetComponentScale();
	}
	const FTransform WorldTransform = GetComponentTransform();
	const FVector DoorCenter = WorldTransform.TransformPositionNoScale(LocalCenter);
	const FQuat DoorRotation = WorldTransform.GetRotation();
	const FVector InwardDirection = DoorRotation.GetForwardVector();

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(AgLockDoorPush), false, GetOwner());
	World->OverlapMultiByChannel(Overlaps, DoorCenter, DoorRotation, ECC_Pawn, FCollisionShape::MakeBox(LocalHalfExtent), QueryParams);

	TSet<AAgCharacterBase*> PushedCharacters;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AAgCharacterBase* Character = Cast<AAgCharacterBase>(Overlap.GetActor());
		if (!Character || PushedCharacters.Contains(Character))
		{
			continue;
		}
		PushedCharacters.Add(Character);
		const double LocalX = FVector::DotProduct(Character->GetActorLocation() - DoorCenter, InwardDirection);
		const double CapsuleRadius = Character->GetCapsuleComponent()->GetScaledCapsuleRadius();
		const double TargetLocalX = LocalHalfExtent.X + CapsuleRadius + AgLockDoorComponentPrivate::PushClearance;
		if (LocalX < TargetLocalX)
		{
			Character->AddActorWorldOffset(InwardDirection * (TargetLocalX - LocalX), true);
		}
	}
}
