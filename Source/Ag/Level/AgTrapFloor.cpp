// Copyright Woogle. All Rights Reserved.

#include "Level/AgTrapFloor.h"

#include "Character/AgPlayerCharacter.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"

namespace AgTrapFloorPrivate
{
	// CharacterMovementComponent의 바닥 부상 거리(MAX_FLOOR_DIST = 2.4cm)를 덮어 걸어서 진입할 때도 즉시 겹치게 합니다.
	constexpr float TriggerTopMargin = 4.f;
	const FName BoxExtentParameter(TEXT("BoxExtent"));
} // namespace AgTrapFloorPrivate

AAgTrapFloor::AAgTrapFloor()
{
	PrimaryActorTick.bCanEverTick = false;

	FloorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FloorMesh"));
	SetRootComponent(FloorMesh);
	FloorMesh->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	FloorMesh->SetNotifyRigidBodyCollision(true);

	TriggerVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerVolume"));
	TriggerVolume->SetupAttachment(FloorMesh);
	TriggerVolume->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TriggerVolume->SetCollisionObjectType(ECC_WorldDynamic);
	TriggerVolume->SetCollisionResponseToAllChannels(ECR_Ignore);
	TriggerVolume->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	TriggerVolume->SetGenerateOverlapEvents(true);
	TriggerVolume->SetCanEverAffectNavigation(false);
}

bool AAgTrapFloor::IsBroken() const
{
	return bBroken;
}

UStaticMeshComponent* AAgTrapFloor::GetFloorMesh() const
{
	return FloorMesh;
}

void AAgTrapFloor::BeginPlay()
{
	Super::BeginPlay();
	SyncTriggerVolume();

	TriggerVolume->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::HandleTriggerBeginOverlap);
	FloorMesh->OnComponentHit.AddDynamic(this, &ThisClass::HandleFloorHit);

	TriggerVolume->UpdateOverlaps();
	TArray<AActor*> OverlappingPlayers;
	TriggerVolume->GetOverlappingActors(OverlappingPlayers, AAgPlayerCharacter::StaticClass());
	if (!OverlappingPlayers.IsEmpty())
	{
		TriggerBreak();
	}
}

void AAgTrapFloor::SyncTriggerVolume()
{
	const UStaticMesh* StaticMesh = FloorMesh->GetStaticMesh();
	if (!StaticMesh)
	{
		return;
	}

	const FBox LocalBounds = StaticMesh->GetBoundingBox();
	const FVector Center = LocalBounds.GetCenter();
	const FVector HalfExtent = LocalBounds.GetExtent();
	const float ScaleZ = FMath::Abs(FloorMesh->GetComponentScale().Z);
	const float LocalTopMargin = ScaleZ > KINDA_SMALL_NUMBER ? AgTrapFloorPrivate::TriggerTopMargin / ScaleZ : AgTrapFloorPrivate::TriggerTopMargin;

	TriggerVolume->SetRelativeLocation(FVector(Center.X, Center.Y, Center.Z + LocalTopMargin * 0.5f));
	TriggerVolume->SetBoxExtent(FVector(HalfExtent.X, HalfExtent.Y, HalfExtent.Z + LocalTopMargin * 0.5f));
}

void AAgTrapFloor::TryTriggerByActor(AActor* OtherActor)
{
	if (!bBroken && OtherActor && OtherActor->IsA<AAgPlayerCharacter>())
	{
		TriggerBreak();
	}
}

void AAgTrapFloor::TriggerBreak()
{
	if (bBroken)
	{
		return;
	}
	bBroken = true;

	// 충돌을 끄기 전에 바닥 위에 있던 캐릭터를 모아 정지 상태여도 즉시 낙하 판정을 다시 받게 합니다.
	TArray<AActor*> OverlappingCharacters;
	TriggerVolume->GetOverlappingActors(OverlappingCharacters, ACharacter::StaticClass());

	if (BreakVFX)
	{
		if (UNiagaraComponent* SpawnedVFX = UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, BreakVFX, FloorMesh->Bounds.Origin, FloorMesh->GetComponentRotation()))
		{
			SpawnedVFX->SetVariableVec3(AgTrapFloorPrivate::BoxExtentParameter, FloorMesh->Bounds.BoxExtent);
		}
	}

	FloorMesh->SetVisibility(false, true);
	FloorMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	TriggerVolume->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	for (AActor* Actor : OverlappingCharacters)
	{
		if (ACharacter* Character = Cast<ACharacter>(Actor))
		{
			if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
			{
				Movement->bForceNextFloorCheck = true;
			}
		}
	}
}

void AAgTrapFloor::HandleTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	TryTriggerByActor(OtherActor);
}

void AAgTrapFloor::HandleFloorHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	TryTriggerByActor(OtherActor);
}
