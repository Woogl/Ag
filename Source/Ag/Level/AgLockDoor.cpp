// Copyright Woogle. All Rights Reserved.

#include "Level/AgLockDoor.h"

#include "Character/AgCharacterBase.h"
#include "Character/AgPlayerCharacter.h"
#include "Combat/AgCombatSubsystem.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/AgCollision.h"
#include "Engine/CollisionProfile.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Game/AgSaveSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Level/AgRail.h"

#if WITH_EDITORONLY_DATA
#include "Components/ArrowComponent.h"
#endif

#if WITH_EDITOR
#include "AI/AgPatrolRoute.h"
#include "Data/AgQuestData.h"
#include "Logging/MessageLog.h"
#include "Logging/TokenizedMessage.h"
#endif

namespace AgLockDoorPrivate
{
	constexpr float PushClearance = 5.f;
	const FVector FallbackHalfExtent(20.f, 100.f, 150.f);
	const FVector DefaultInsideVolumeExtent(200.f, 200.f, 150.f);
	const FVector DefaultInsideVolumeOffset(200.f, 0.f, 150.f);

	bool IsSphereInsideBox(const FVector& LocalCenter, float Radius, const FVector& BoxExtent)
	{
		return FMath::Abs(LocalCenter.X) + Radius <= BoxExtent.X && FMath::Abs(LocalCenter.Y) + Radius <= BoxExtent.Y &&
		       FMath::Abs(LocalCenter.Z) + Radius <= BoxExtent.Z;
	}
} // namespace AgLockDoorPrivate

AAgLockDoor::AAgLockDoor()
{
	// 열림 확정(동시 풀림·잠김 방지)을 같은 프레임 말미에 처리하기 위해 PostUpdateWork 틱 그룹을 씁니다.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent->SetMobility(EComponentMobility::Movable);

	DoorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DoorMesh"));
	DoorMesh->SetupAttachment(RootComponent);
	DoorMesh->SetMobility(EComponentMobility::Movable);
	DoorMesh->SetCanEverAffectNavigation(false);
	DoorMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	DoorMesh->SetVisibility(false);

	InsideVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("InsideVolume"));
	InsideVolume->SetupAttachment(RootComponent);
	InsideVolume->SetMobility(EComponentMobility::Movable);
	InsideVolume->SetBoxExtent(AgLockDoorPrivate::DefaultInsideVolumeExtent);
	InsideVolume->SetRelativeLocation(AgLockDoorPrivate::DefaultInsideVolumeOffset);
	InsideVolume->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	InsideVolume->SetCanEverAffectNavigation(false);

#if WITH_EDITORONLY_DATA
	InwardArrow = CreateEditorOnlyDefaultSubobject<UArrowComponent>(TEXT("InwardArrow"));
	if (InwardArrow)
	{
		InwardArrow->SetupAttachment(RootComponent);
		InwardArrow->SetArrowColor(FColor::Cyan);
		InwardArrow->ArrowSize = 1.5f;
	}
#endif
}

bool AAgLockDoor::IsLocked() const
{
	return bDoorLocked;
}

void AAgLockDoor::SetRail(AAgRail* InRail)
{
	TArray<FAgLockCondition> NewConditions;
	if (InRail)
	{
		FAgLockCondition& Condition = NewConditions.AddDefaulted_GetRef();
		Condition.Type = EAgLockConditionType::CartMoving;
		Condition.Rail = InRail;
	}
	SetConditions(NewConditions);
}

void AAgLockDoor::SetConditions(const TArray<FAgLockCondition>& InConditions)
{
	const bool bWorldBegunPlay = HasActorBegunPlay() || (GetWorld() && GetWorld()->HasBegunPlay());
	if (bWorldBegunPlay)
	{
		UnbindConditions();
	}
	Conditions = InConditions;
	if (bWorldBegunPlay)
	{
		BindConditions();
		EvaluateLockState(true);
	}
}

const TArray<FAgLockCondition>& AAgLockDoor::GetConditions() const
{
	return Conditions;
}

void AAgLockDoor::UnlockQuestCondition(FName QuestId)
{
	if (QuestId.IsNone())
	{
		return;
	}
	bool bChanged = false;
	for (int32 Index = 0; Index < Conditions.Num() && Index < ConditionStates.Num(); ++Index)
	{
		if (Conditions[Index].Type == EAgLockConditionType::Quest && Conditions[Index].QuestId == QuestId && ConditionStates[Index].bLocked)
		{
			ConditionStates[Index].bLocked = false;
			bChanged = true;
		}
	}
	if (bChanged)
	{
		EvaluateLockState(true);
	}
}

UStaticMeshComponent* AAgLockDoor::GetDoorMesh() const
{
	return DoorMesh;
}

UBoxComponent* AAgLockDoor::GetInsideVolume() const
{
	return InsideVolume;
}

void AAgLockDoor::BeginPlay()
{
	Super::BeginPlay();

	UnbindConditions();
	BindConditions();
	bPendingUnlock = false;
	bDoorLocked = HasAnyLockedCondition();
	ApplyLockedState(false);
	UpdateTickEnabled();
}

void AAgLockDoor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnbindConditions();
	Super::EndPlay(EndPlayReason);
}

void AAgLockDoor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	UAgCombatSubsystem* CombatSubsystem = GetWorld() ? GetWorld()->GetSubsystem<UAgCombatSubsystem>() : nullptr;
	if (CombatSubsystem)
	{
		bool bNewlyLocked = false;
		for (int32 Index = 0; Index < Conditions.Num() && Index < ConditionStates.Num(); ++Index)
		{
			const FAgLockCondition& Condition = Conditions[Index];
			FConditionRuntimeState& State = ConditionStates[Index];
			if (Condition.Type == EAgLockConditionType::GroupCombat && !State.bLocked && !Condition.GroupId.IsNone() &&
				CombatSubsystem->IsGroupInCombat(Condition.GroupId) && IsPlayerCapsuleFullyInside())
			{
				State.bLocked = true;
				bNewlyLocked = true;
			}
		}
		if (bNewlyLocked)
		{
			EvaluateLockState(true);
		}
	}

	if (bPendingUnlock)
	{
		bPendingUnlock = false;
		if (!HasAnyLockedCondition() && bDoorLocked)
		{
			bDoorLocked = false;
			ApplyLockedState(false);
		}
	}

	UpdateTickEnabled();
}

#if WITH_EDITOR
void AAgLockDoor::CheckForErrors()
{
	Super::CheckForErrors();

	// 열차 같은 부모 액터에 ChildActor로 붙은 잠금 문은 실행 시 부모가 조건을 연결합니다.
	if (GetParentActor())
	{
		return;
	}
	TArray<TSharedRef<FTokenizedMessage>> Messages;
	if (Conditions.IsEmpty())
	{
		Messages.Add(AAgPatrolRoute::MakeWarning(*this, TEXT("No lock conditions are set, so this lock door will always stay open.")));
	}
	for (int32 Index = 0; Index < Conditions.Num(); ++Index)
	{
		const FAgLockCondition& Condition = Conditions[Index];
		if (Condition.Type == EAgLockConditionType::GroupCombat && Condition.GroupId.IsNone())
		{
			Messages.Add(AAgPatrolRoute::MakeWarning(*this, FString::Printf(TEXT("Condition %d (GroupCombat) has no GroupId."), Index + 1)));
		}
		else if (Condition.Type == EAgLockConditionType::CartMoving && !Condition.Rail)
		{
			Messages.Add(AAgPatrolRoute::MakeWarning(*this, FString::Printf(TEXT("Condition %d (CartMoving) has no Rail."), Index + 1)));
		}
		else if (Condition.Type == EAgLockConditionType::Quest && Condition.QuestId.IsNone())
		{
			Messages.Add(AAgPatrolRoute::MakeWarning(*this, FString::Printf(TEXT("Condition %d (Quest) has no QuestId."), Index + 1)));
		}
		else if (Condition.Type == EAgLockConditionType::Quest)
		{
			const FAgQuestData* Quest = UAgQuestSet::FindQuest(Condition.QuestId);
			if (!Quest)
			{
				Messages.Add(AAgPatrolRoute::MakeWarning(*this, FString::Printf(TEXT("Quest '%s' is missing in Quests.json."), *Condition.QuestId.ToString())));
			}
			else if (!Quest->HasResult(EAgQuestResultType::UnlockDoor))
			{
				Messages.Add(AAgPatrolRoute::MakeWarning(*this, FString::Printf(TEXT("Quest '%s' has no UnlockDoor result, so this door never opens."), *Condition.QuestId.ToString())));
			}
			if (GetIsSpatiallyLoaded())
			{
				Messages.Add(AAgPatrolRoute::MakeWarning(*this, TEXT("Turn off Is Spatially Loaded. An unloaded door misses the quest result.")));
			}
		}
	}
	FMessageLog(TEXT("MapCheck")).AddMessages(Messages);
}
#endif

void AAgLockDoor::BindConditions()
{
	ConditionStates.Reset();
	ConditionStates.SetNum(Conditions.Num());

	UWorld* World = GetWorld();
	UAgCombatSubsystem* CombatSubsystem = World ? World->GetSubsystem<UAgCombatSubsystem>() : nullptr;
	bool bHasGroupCombat = false;

	for (int32 Index = 0; Index < Conditions.Num(); ++Index)
	{
		const FAgLockCondition& Condition = Conditions[Index];
		FConditionRuntimeState& State = ConditionStates[Index];

		if (Condition.Type == EAgLockConditionType::GroupCombat)
		{
			bHasGroupCombat = true;
			if (CombatSubsystem && !Condition.GroupId.IsNone() && CombatSubsystem->IsGroupInCombat(Condition.GroupId) && IsPlayerCapsuleFullyInside())
			{
				State.bLocked = true;
			}
		}
		else if (Condition.Type == EAgLockConditionType::CartMoving)
		{
			if (Condition.Rail)
			{
				State.RailHandle = Condition.Rail->OnMoveStateChanged.AddUObject(this, &ThisClass::HandleRailMoveStateChanged, Index);
				State.bLocked = Condition.Rail->IsMoving();
			}
		}
		else if (Condition.Type == EAgLockConditionType::Quest)
		{
			if (World && !Condition.QuestId.IsNone())
			{
				State.bLocked = !UAgSaveSubsystem::Get(this).IsQuestCompleted(*World, Condition.QuestId);
			}
		}
	}

	if (bHasGroupCombat && CombatSubsystem)
	{
		GroupCombatEnteredHandle = CombatSubsystem->OnGroupCombatEntered.AddUObject(this, &ThisClass::HandleGroupCombatEntered);
		GroupDefeatedHandle = CombatSubsystem->OnGroupDefeated.AddUObject(this, &ThisClass::HandleGroupDefeatedOrReset);
		GroupResetHandle = CombatSubsystem->OnGroupReset.AddUObject(this, &ThisClass::HandleGroupDefeatedOrReset);
	}
}

void AAgLockDoor::UnbindConditions()
{
	if (UWorld* World = GetWorld())
	{
		if (UAgCombatSubsystem* CombatSubsystem = World->GetSubsystem<UAgCombatSubsystem>())
		{
			if (GroupCombatEnteredHandle.IsValid())
			{
				CombatSubsystem->OnGroupCombatEntered.Remove(GroupCombatEnteredHandle);
			}
			if (GroupDefeatedHandle.IsValid())
			{
				CombatSubsystem->OnGroupDefeated.Remove(GroupDefeatedHandle);
			}
			if (GroupResetHandle.IsValid())
			{
				CombatSubsystem->OnGroupReset.Remove(GroupResetHandle);
			}
		}
	}
	GroupCombatEnteredHandle.Reset();
	GroupDefeatedHandle.Reset();
	GroupResetHandle.Reset();

	for (int32 Index = 0; Index < Conditions.Num() && Index < ConditionStates.Num(); ++Index)
	{
		if (Conditions[Index].Rail && ConditionStates[Index].RailHandle.IsValid())
		{
			Conditions[Index].Rail->OnMoveStateChanged.Remove(ConditionStates[Index].RailHandle);
		}
		ConditionStates[Index].RailHandle.Reset();
	}
	ConditionStates.Reset();
}

void AAgLockDoor::HandleGroupCombatEntered(FName GroupId)
{
	bool bMatched = false;
	bool bNewlyLocked = false;
	for (int32 Index = 0; Index < Conditions.Num() && Index < ConditionStates.Num(); ++Index)
	{
		if (Conditions[Index].Type != EAgLockConditionType::GroupCombat || Conditions[Index].GroupId != GroupId || ConditionStates[Index].bLocked)
		{
			continue;
		}
		bMatched = true;
		if (IsPlayerCapsuleFullyInside())
		{
			ConditionStates[Index].bLocked = true;
			bNewlyLocked = true;
		}
	}
	if (bNewlyLocked)
	{
		EvaluateLockState(true);
	}
	else if (bMatched)
	{
		UpdateTickEnabled();
	}
}

void AAgLockDoor::HandleGroupDefeatedOrReset(FName GroupId)
{
	bool bChanged = false;
	for (int32 Index = 0; Index < Conditions.Num() && Index < ConditionStates.Num(); ++Index)
	{
		if (Conditions[Index].Type == EAgLockConditionType::GroupCombat && Conditions[Index].GroupId == GroupId && ConditionStates[Index].bLocked)
		{
			ConditionStates[Index].bLocked = false;
			bChanged = true;
		}
	}
	if (bChanged)
	{
		EvaluateLockState(true);
	}
}

void AAgLockDoor::HandleRailMoveStateChanged(bool bMoving, int32 ConditionIndex)
{
	if (!ConditionStates.IsValidIndex(ConditionIndex) || ConditionStates[ConditionIndex].bLocked == bMoving)
	{
		return;
	}
	ConditionStates[ConditionIndex].bLocked = bMoving;
	EvaluateLockState(true);
}

void AAgLockDoor::EvaluateLockState(bool bPushCharacters)
{
	if (HasAnyLockedCondition())
	{
		bPendingUnlock = false;
		if (!bDoorLocked)
		{
			bDoorLocked = true;
			ApplyLockedState(bPushCharacters);
		}
	}
	else if (bDoorLocked)
	{
		// 같은 프레임 안에서 다른 조건이 곧바로 잠기면 문이 한순간도 열리지 않도록, 열림은 틱 말미에서 확정합니다.
		bPendingUnlock = true;
	}
	UpdateTickEnabled();
}

void AAgLockDoor::ApplyLockedState(bool bPushCharacters)
{
	if (bDoorLocked)
	{
		if (bPushCharacters)
		{
			PushOverlappingCharactersInward();
		}
		DoorMesh->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		DoorMesh->SetCollisionResponseToChannel(ECC_AgDamage, ECR_Block);
		DoorMesh->SetVisibility(true);
	}
	else
	{
		DoorMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		DoorMesh->SetVisibility(false);
	}
}

void AAgLockDoor::UpdateTickEnabled()
{
	if (bPendingUnlock)
	{
		SetActorTickEnabled(true);
		return;
	}
	const UAgCombatSubsystem* CombatSubsystem = GetWorld() ? GetWorld()->GetSubsystem<UAgCombatSubsystem>() : nullptr;
	bool bNeedsWatch = false;
	if (CombatSubsystem)
	{
		for (int32 Index = 0; Index < Conditions.Num() && Index < ConditionStates.Num(); ++Index)
		{
			const FAgLockCondition& Condition = Conditions[Index];
			if (Condition.Type == EAgLockConditionType::GroupCombat && !ConditionStates[Index].bLocked && !Condition.GroupId.IsNone() &&
				CombatSubsystem->IsGroupInCombat(Condition.GroupId))
			{
				bNeedsWatch = true;
				break;
			}
		}
	}
	SetActorTickEnabled(bNeedsWatch);
}

bool AAgLockDoor::HasAnyLockedCondition() const
{
	return ConditionStates.ContainsByPredicate([](const FConditionRuntimeState& State)
	{ return State.bLocked; });
}

bool AAgLockDoor::IsPlayerCapsuleFullyInside() const
{
	if (!InsideVolume)
	{
		return false;
	}
	const AAgPlayerCharacter* Player = Cast<AAgPlayerCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
	if (!Player)
	{
		return false;
	}
	const UCapsuleComponent* Capsule = Player->GetCapsuleComponent();
	const float Radius = Capsule->GetScaledCapsuleRadius();
	const float HalfHeight = Capsule->GetScaledCapsuleHalfHeight();
	const float CylinderHalfHeight = FMath::Max(0.f, HalfHeight - Radius);
	const FVector Center = Player->GetActorLocation();
	const FTransform VolumeTransform = InsideVolume->GetComponentTransform();
	const FVector Extent = InsideVolume->GetScaledBoxExtent();

	const FVector TopLocal = VolumeTransform.InverseTransformPositionNoScale(Center + FVector(0., 0., CylinderHalfHeight));
	const FVector BottomLocal = VolumeTransform.InverseTransformPositionNoScale(Center - FVector(0., 0., CylinderHalfHeight));
	return AgLockDoorPrivate::IsSphereInsideBox(TopLocal, Radius, Extent) && AgLockDoorPrivate::IsSphereInsideBox(BottomLocal, Radius, Extent);
}

void AAgLockDoor::PushOverlappingCharactersInward() const
{
	UWorld* World = GetWorld();
	if (!World || !DoorMesh)
	{
		return;
	}
	FVector LocalHalfExtent = AgLockDoorPrivate::FallbackHalfExtent;
	FVector LocalCenter = FVector::ZeroVector;
	if (const UStaticMesh* Mesh = DoorMesh->GetStaticMesh())
	{
		const FBox LocalBox = Mesh->GetBoundingBox();
		LocalHalfExtent = LocalBox.GetExtent() * DoorMesh->GetComponentScale().GetAbs();
		LocalCenter = LocalBox.GetCenter() * DoorMesh->GetComponentScale();
	}
	const FTransform MeshTransform = DoorMesh->GetComponentTransform();
	const FVector DoorCenter = MeshTransform.TransformPositionNoScale(LocalCenter);
	const FQuat MeshRotation = MeshTransform.GetRotation();
	const FVector InwardDirection = GetActorForwardVector();
	const double HalfThicknessAlongInward = FMath::Abs(FVector::DotProduct(MeshRotation.GetAxisX(), InwardDirection)) * LocalHalfExtent.X +
	                                        FMath::Abs(FVector::DotProduct(MeshRotation.GetAxisY(), InwardDirection)) * LocalHalfExtent.Y +
	                                        FMath::Abs(FVector::DotProduct(MeshRotation.GetAxisZ(), InwardDirection)) * LocalHalfExtent.Z;

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(AgLockDoorPush), false, this);
	World->OverlapMultiByChannel(Overlaps, DoorCenter, MeshRotation, ECC_Pawn, FCollisionShape::MakeBox(LocalHalfExtent), QueryParams);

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
		const double TargetLocalX = HalfThicknessAlongInward + CapsuleRadius + AgLockDoorPrivate::PushClearance;
		if (LocalX < TargetLocalX)
		{
			Character->AddActorWorldOffset(InwardDirection * (TargetLocalX - LocalX), true);
		}
	}
}
