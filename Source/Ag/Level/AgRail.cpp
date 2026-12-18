// Copyright Woogle. All Rights Reserved.

#include "Level/AgRail.h"

#include "Components/SplineComponent.h"
#include "Level/AgRailCart.h"

#if WITH_EDITOR
#include "EngineUtils.h"
#include "Logging/MessageLog.h"
#include "Logging/TokenizedMessage.h"
#include "Misc/UObjectToken.h"
#endif

AAgRail::AAgRail()
{
	Spline = CreateDefaultSubobject<USplineComponent>(TEXT("Spline"));
	SetRootComponent(Spline);
	Spline->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Spline->SetCanEverAffectNavigation(false);
}

bool AAgRail::IsClosedLoop() const
{
	return Spline->IsClosedLoop();
}

bool AAgRail::IsReverseDirection() const
{
	return bReverseDirection;
}

float AAgRail::GetSpeed() const
{
	return Speed;
}

float AAgRail::GetEndWaitTime() const
{
	return EndWaitTime;
}

float AAgRail::GetSplineLength() const
{
	return Spline->GetSplineLength();
}

float AAgRail::FindClosestDistance(const FVector& WorldLocation) const
{
	const float Key = Spline->FindInputKeyClosestToWorldLocation(WorldLocation);
	return Spline->GetDistanceAlongSplineAtSplineInputKey(Key);
}

FTransform AAgRail::GetTransformAtDistance(float Distance, bool bReverseTangent) const
{
	const FVector Location = Spline->GetLocationAtDistanceAlongSpline(Distance, ESplineCoordinateSpace::World);
	FVector Tangent = Spline->GetDirectionAtDistanceAlongSpline(Distance, ESplineCoordinateSpace::World);
	if (bReverseTangent)
	{
		Tangent = -Tangent;
	}
	const FVector Up = Spline->GetUpVectorAtDistanceAlongSpline(Distance, ESplineCoordinateSpace::World);
	const FQuat Rotation = FRotationMatrix::MakeFromXZ(Tangent, Up).ToQuat();
	return FTransform(Rotation, Location);
}

bool AAgRail::RegisterCart(AAgRailCart& Cart)
{
	if (IsClosedLoop())
	{
		return true;
	}
	if (ShuttleCart.IsValid() && ShuttleCart.Get() != &Cart)
	{
		return false;
	}
	ShuttleCart = &Cart;
	return true;
}

void AAgRail::UnregisterCart(AAgRailCart& Cart)
{
	if (ShuttleCart.Get() == &Cart)
	{
		ShuttleCart.Reset();
	}
}

#if WITH_EDITOR
void AAgRail::CheckForErrors()
{
	Super::CheckForErrors();

	if (IsClosedLoop() || !GetWorld())
	{
		return;
	}
	int32 CartCount = 0;
	for (TActorIterator<AAgRailCart> It(GetWorld()); It; ++It)
	{
		if (It->GetRail() == this)
		{
			++CartCount;
		}
	}
	if (CartCount > 1)
	{
		FMessageLog("MapCheck")
			.Warning()
			->AddToken(FUObjectToken::Create(this))
			->AddToken(FTextToken::Create(FText::FromString(FString::Printf(TEXT("왕복형 레일에 광차가 %d대 연결되어 있습니다. 최대 1대만 배치할 수 있습니다."), CartCount))));
	}
}
#endif
