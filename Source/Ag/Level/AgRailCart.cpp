// Copyright Woogle. All Rights Reserved.

#include "Level/AgRailCart.h"

#include "Ag.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Level/AgRail.h"

#if WITH_EDITOR
#include "Logging/MessageLog.h"
#include "Logging/TokenizedMessage.h"
#include "Misc/UObjectToken.h"
#endif

AAgRailCart::AAgRailCart()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetCollisionProfileName(UCollisionProfile::BlockAllDynamic_ProfileName);
	// 커스텀 콜리전 없이 광차끼리 관통하도록 WorldDynamic 응답만 끕니다.
	Mesh->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Ignore);
}

void AAgRailCart::StartMoving()
{
	if (!IsValid(Rail) || Rail->GetSpeed() <= 0.f || Rail->GetSplineLength() <= 0.f || IsActorTickEnabled())
	{
		return;
	}
	if (!Rail->RegisterCart(*this))
	{
		return;
	}
	RemainingWaitTime = 0.f;
	SetActorTickEnabled(true);
	SetMovingState(true);
}

void AAgRailCart::StopMoving()
{
	RemainingWaitTime = 0.f;
	SetActorTickEnabled(false);
	SetMovingState(false);
}

bool AAgRailCart::IsMoving() const
{
	return bMoving;
}

AAgRail* AAgRailCart::GetRail() const
{
	return Rail;
}

UStaticMeshComponent* AAgRailCart::GetMesh() const
{
	return Mesh;
}

void AAgRailCart::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (!GetWorld() || !GetWorld()->IsGameWorld())
	{
		SnapToRail();
	}
}

void AAgRailCart::BeginPlay()
{
	Super::BeginPlay();

	if (!IsValid(Rail))
	{
		UE_LOG(LogAg, Warning, TEXT("%s: no rail assigned."), *GetName());
		return;
	}
	if (!Rail->RegisterCart(*this))
	{
		UE_LOG(LogAg, Error, TEXT("%s: shuttle rail '%s' already has a cart."), *GetName(), *Rail->GetName());
		return;
	}
	CurrentDistance = Rail->FindClosestDistance(GetActorLocation());
	DirectionSign = Rail->IsReverseDirection() ? -1.f : 1.f;
	ApplyTransformAtDistance(CurrentDistance);

	if (StartMode == EAgRailCartStartMode::AlwaysMove)
	{
		StartMoving();
	}
}

void AAgRailCart::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (IsValid(Rail))
	{
		Rail->UnregisterCart(*this);
	}
	Super::EndPlay(EndPlayReason);
}

void AAgRailCart::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!IsValid(Rail))
	{
		StopMoving();
		return;
	}
	const float Speed = Rail->GetSpeed();
	const float SplineLength = Rail->GetSplineLength();
	if (Speed <= 0.f || SplineLength <= 0.f)
	{
		SetMovingState(false);
		return;
	}
	if (Rail->IsClosedLoop())
	{
		AdvanceLoop(DeltaSeconds, Speed, SplineLength);
	}
	else
	{
		AdvanceShuttle(DeltaSeconds, Speed, SplineLength);
	}
}

#if WITH_EDITOR
void AAgRailCart::PostEditMove(bool bFinished)
{
	Super::PostEditMove(bFinished);

	if (bFinished)
	{
		SnapToRail();
	}
}

void AAgRailCart::CheckForErrors()
{
	Super::CheckForErrors();

	if (!IsValid(Rail))
	{
		FMessageLog("MapCheck")
			.Warning()
			->AddToken(FUObjectToken::Create(this))
			->AddToken(FTextToken::Create(FText::FromString(TEXT("광차에 레일이 지정되지 않았습니다."))));
	}
}
#endif

void AAgRailCart::SnapToRail()
{
	if (!IsValid(Rail) || Rail->GetSplineLength() <= 0.f)
	{
		return;
	}
	const float Distance = Rail->FindClosestDistance(GetActorLocation());
	const FTransform RailTransform = Rail->GetTransformAtDistance(Distance, Rail->IsReverseDirection());
	SetActorLocationAndRotation(RailTransform.GetLocation(), RailTransform.GetRotation(), false);
}

void AAgRailCart::SetMovingState(bool bNewMoving)
{
	if (bMoving == bNewMoving)
	{
		return;
	}
	bMoving = bNewMoving;
	OnMoveStateChanged.Broadcast(bMoving);
}

void AAgRailCart::AdvanceShuttle(float DeltaSeconds, float Speed, float SplineLength)
{
	if (RemainingWaitTime > 0.f)
	{
		RemainingWaitTime -= DeltaSeconds;
		if (RemainingWaitTime > 0.f)
		{
			return;
		}
		DeltaSeconds = -RemainingWaitTime;
		RemainingWaitTime = 0.f;
		DirectionSign = -DirectionSign;
	}
	SetMovingState(true);

	float RemainingMove = Speed * DeltaSeconds;
	while (RemainingMove > 0.f)
	{
		const float TargetEnd = DirectionSign > 0.f ? SplineLength : 0.f;
		const float DistanceToEnd = FMath::Abs(TargetEnd - CurrentDistance);
		if (RemainingMove < DistanceToEnd)
		{
			CurrentDistance += DirectionSign * RemainingMove;
			ApplyTransformAtDistance(CurrentDistance);
			return;
		}

		CurrentDistance = TargetEnd;
		ApplyTransformAtDistance(CurrentDistance);
		const float WaitTime = Rail->GetEndWaitTime();
		if (WaitTime < 0.f)
		{
			StopMoving();
			return;
		}
		if (WaitTime > 0.f)
		{
			RemainingWaitTime = WaitTime;
			SetMovingState(false);
			return;
		}
		DirectionSign = -DirectionSign;
		RemainingMove -= DistanceToEnd;
	}
}

void AAgRailCart::AdvanceLoop(float DeltaSeconds, float Speed, float SplineLength)
{
	SetMovingState(true);
	CurrentDistance = FMath::Fmod(CurrentDistance + DirectionSign * Speed * DeltaSeconds, SplineLength);
	if (CurrentDistance < 0.f)
	{
		CurrentDistance += SplineLength;
	}
	ApplyTransformAtDistance(CurrentDistance);
}

void AAgRailCart::ApplyTransformAtDistance(float Distance)
{
	const FTransform RailTransform = Rail->GetTransformAtDistance(Distance, DirectionSign < 0.f);
	// 다른 물체에 닿아도 설정된 속도와 방향을 유지하도록 스윕 없이 이동합니다.
	SetActorLocationAndRotation(RailTransform.GetLocation(), RailTransform.GetRotation(), false);
}
