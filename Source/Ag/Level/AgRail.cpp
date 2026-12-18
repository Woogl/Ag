// Copyright Woogle. All Rights Reserved.

#include "Level/AgRail.h"

#include "Ag.h"
#include "Character/AgCharacterBase.h"
#include "Components/SplineComponent.h"
#include "TimerManager.h"

#if WITH_EDITOR
#include "Logging/MessageLog.h"
#include "Logging/TokenizedMessage.h"
#include "Misc/UObjectToken.h"
#endif

AAgRail::AAgRail()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	Spline = CreateDefaultSubobject<USplineComponent>(TEXT("Spline"));
	SetRootComponent(Spline);
	Spline->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Spline->SetCanEverAffectNavigation(false);
}

void AAgRail::StartMoving()
{
	if (Speed <= 0.f || GetSplineLength() <= 0.f || IsActorTickEnabled())
	{
		return;
	}
	RemainingWaitTime = 0.f;
	SetActorTickEnabled(true);
	SetMovingState(true);
}

void AAgRail::StopMoving()
{
	RemainingWaitTime = 0.f;
	SetActorTickEnabled(false);
	SetMovingState(false);
}

void AAgRail::ResetToStart()
{
	StopMoving();
	DirectionSign = bReverseDirection ? -1.f : 1.f;
	const float SplineLength = GetSplineLength();
	for (FCartState& State : CartStates)
	{
		State.CurrentDistance = State.InitialDistance;
		if (AActor* Cart = State.Cart.Get())
		{
			if (SplineLength > 0.f)
			{
				ApplyTransformAtDistance(*Cart, State.CurrentDistance, false);
			}
		}
	}
}

bool AAgRail::IsMoving() const
{
	return bMoving;
}

bool AAgRail::IsAtStart() const
{
	if (bMoving || IsActorTickEnabled())
	{
		return false;
	}
	for (const FCartState& State : CartStates)
	{
		if (State.Cart.IsValid() && !FMath::IsNearlyEqual(State.CurrentDistance, State.InitialDistance, KINDA_SMALL_NUMBER))
		{
			return false;
		}
	}
	return true;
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

bool AAgRail::RegisterCart(AActor* Cart)
{
	if (!IsValid(Cart))
	{
		return false;
	}
	if (FindCartState(Cart))
	{
		return true;
	}
	if (!IsClosedLoop())
	{
		for (const FCartState& Existing : CartStates)
		{
			if (Existing.Cart.IsValid())
			{
				UE_LOG(LogAg, Error, TEXT("%s: shuttle rail already has a cart ('%s'), ignoring '%s'."),
					*GetName(), *Existing.Cart->GetName(), *Cart->GetName());
				return false;
			}
		}
	}

	FCartState& State = CartStates.AddDefaulted_GetRef();
	State.Cart = Cart;
	State.CurrentDistance = GetSplineLength() > 0.f ? FindClosestDistance(Cart->GetActorLocation()) : 0.f;
	State.InitialDistance = State.CurrentDistance;
	// 광차 위의 캐릭터 이동 컴포넌트가 레일 이동을 같은 프레임에 따라가도록 레일이 광차보다 먼저 틱하게 합니다.
	Cart->AddTickPrerequisiteActor(this);
	if (USceneComponent* CartRoot = Cart->GetRootComponent())
	{
		CartRoot->PrimaryComponentTick.AddPrerequisite(this, PrimaryActorTick);
	}
	if (GetSplineLength() > 0.f)
	{
		ApplyTransformAtDistance(*Cart, State.CurrentDistance, false);
	}
	Cart->OnActorBeginOverlap.AddDynamic(this, &ThisClass::HandleCartBeginOverlap);
	Cart->OnActorEndOverlap.AddDynamic(this, &ThisClass::HandleCartEndOverlap);

	if (bMoving && HasEnvironmentDamage())
	{
		ApplyToOverlappingCharacters(State);
	}
	return true;
}

void AAgRail::UnregisterCart(AActor* Cart)
{
	if (!Cart)
	{
		return;
	}
	Cart->RemoveTickPrerequisiteActor(this);
	if (USceneComponent* CartRoot = Cart->GetRootComponent())
	{
		CartRoot->PrimaryComponentTick.RemovePrerequisite(this, PrimaryActorTick);
	}
	Cart->OnActorBeginOverlap.RemoveDynamic(this, &ThisClass::HandleCartBeginOverlap);
	Cart->OnActorEndOverlap.RemoveDynamic(this, &ThisClass::HandleCartEndOverlap);
	CartStates.RemoveAll([Cart](const FCartState& State)
	{ return State.Cart.Get() == Cart; });
}

void AAgRail::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (GetWorld() && GetWorld()->IsGameWorld())
	{
		return;
	}
	if (GetSplineLength() <= 0.f)
	{
		return;
	}
	for (AActor* Cart : Carts)
	{
		if (IsValid(Cart))
		{
			const float Distance = FindClosestDistance(Cart->GetActorLocation());
			const FTransform RailTransform = GetTransformAtDistance(Distance, bReverseDirection);
			Cart->SetActorLocationAndRotation(RailTransform.GetLocation(), RailTransform.GetRotation(), false);
		}
	}
}

void AAgRail::BeginPlay()
{
	Super::BeginPlay();

	DirectionSign = bReverseDirection ? -1.f : 1.f;
	for (AActor* Cart : Carts)
	{
		if (IsValid(Cart))
		{
			RegisterCart(Cart);
		}
	}
	if (StartMode == EAgRailStartMode::AlwaysMove)
	{
		StartMoving();
	}
}

void AAgRail::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PendingTimerHandle);
	}
	for (FCartState& State : CartStates)
	{
		if (AActor* Cart = State.Cart.Get())
		{
			Cart->RemoveTickPrerequisiteActor(this);
			if (USceneComponent* CartRoot = Cart->GetRootComponent())
			{
				CartRoot->PrimaryComponentTick.RemovePrerequisite(this, PrimaryActorTick);
			}
			Cart->OnActorBeginOverlap.RemoveDynamic(this, &ThisClass::HandleCartBeginOverlap);
			Cart->OnActorEndOverlap.RemoveDynamic(this, &ThisClass::HandleCartEndOverlap);
		}
	}
	CartStates.Reset();
	Super::EndPlay(EndPlayReason);
}

void AAgRail::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const float SplineLength = GetSplineLength();
	if (Speed <= 0.f || SplineLength <= 0.f)
	{
		SetMovingState(false);
		return;
	}
	if (IsClosedLoop())
	{
		AdvanceLoop(DeltaSeconds, SplineLength);
	}
	else
	{
		AdvanceShuttle(DeltaSeconds, SplineLength);
	}
}

#if WITH_EDITOR
void AAgRail::CheckForErrors()
{
	Super::CheckForErrors();

	if (IsClosedLoop())
	{
		return;
	}
	int32 CartCount = 0;
	for (const TObjectPtr<AActor>& Cart : Carts)
	{
		if (IsValid(Cart))
		{
			++CartCount;
		}
	}
	if (CartCount > 1)
	{
		FMessageLog("MapCheck")
			.Warning()
			->AddToken(FUObjectToken::Create(this))
			->AddToken(FTextToken::Create(FText::FromString(FString::Printf(TEXT("왕복형 레일에 액터가 %d대 연결되어 있습니다. 최대 1대만 배치할 수 있습니다."), CartCount))));
	}
}
#endif

bool AAgRail::HasEnvironmentDamage() const
{
	return HPDamage > 0.f || PPDamage > 0.f || HitReaction != EAgHitReaction::None;
}

AAgRail::FCartState* AAgRail::FindCartState(const AActor* Cart)
{
	if (!Cart)
	{
		return nullptr;
	}
	for (FCartState& State : CartStates)
	{
		if (State.Cart.Get() == Cart)
		{
			return &State;
		}
	}
	return nullptr;
}

void AAgRail::SetMovingState(bool bNewMoving)
{
	if (bMoving == bNewMoving)
	{
		return;
	}
	bMoving = bNewMoving;
	for (FCartState& State : CartStates)
	{
		State.HitCharacters.Reset();
		State.PendingCharacters.Reset();
	}
	if (bMoving && HasEnvironmentDamage())
	{
		for (FCartState& State : CartStates)
		{
			ApplyToOverlappingCharacters(State);
		}
	}
	OnMoveStateChanged.Broadcast(bMoving);
}

void AAgRail::AdvanceShuttle(float DeltaSeconds, float SplineLength)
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

	FCartState* State = nullptr;
	for (FCartState& Candidate : CartStates)
	{
		if (Candidate.Cart.IsValid())
		{
			State = &Candidate;
			break;
		}
	}
	if (!State)
	{
		return;
	}
	AActor& Cart = *State->Cart.Get();

	float RemainingMove = Speed * DeltaSeconds;
	while (RemainingMove > 0.f)
	{
		const float TargetEnd = DirectionSign > 0.f ? SplineLength : 0.f;
		const float DistanceToEnd = FMath::Abs(TargetEnd - State->CurrentDistance);
		if (RemainingMove < DistanceToEnd)
		{
			State->CurrentDistance += DirectionSign * RemainingMove;
			ApplyTransformAtDistance(Cart, State->CurrentDistance, true);
			return;
		}

		State->CurrentDistance = TargetEnd;
		ApplyTransformAtDistance(Cart, State->CurrentDistance, true);
		if (EndWaitTime < 0.f)
		{
			StopMoving();
			return;
		}
		if (EndWaitTime > 0.f)
		{
			RemainingWaitTime = EndWaitTime;
			SetMovingState(false);
			return;
		}
		DirectionSign = -DirectionSign;
		RemainingMove -= DistanceToEnd;
	}
}

void AAgRail::AdvanceLoop(float DeltaSeconds, float SplineLength)
{
	SetMovingState(true);
	for (FCartState& State : CartStates)
	{
		AActor* Cart = State.Cart.Get();
		if (!Cart)
		{
			continue;
		}
		State.CurrentDistance = FMath::Fmod(State.CurrentDistance + DirectionSign * Speed * DeltaSeconds, SplineLength);
		if (State.CurrentDistance < 0.f)
		{
			State.CurrentDistance += SplineLength;
		}
		ApplyTransformAtDistance(*Cart, State.CurrentDistance, true);
	}
}

void AAgRail::ApplyTransformAtDistance(AActor& Cart, float Distance, bool bNotifyMoved) const
{
	const FTransform OldTransform = Cart.GetActorTransform();
	const FTransform RailTransform = GetTransformAtDistance(Distance, bReverseDirection);
	// 다른 물체에 닿아도 설정된 속도와 방향을 유지하도록 스윕 없이 이동합니다.
	Cart.SetActorLocationAndRotation(RailTransform.GetLocation(), RailTransform.GetRotation(), false);
	if (bNotifyMoved)
	{
		OnCartMoved.Broadcast(&Cart, OldTransform, Cart.GetActorTransform());
	}
}

void AAgRail::ApplyToOverlappingCharacters(FCartState& State)
{
	AActor* Cart = State.Cart.Get();
	if (!Cart)
	{
		return;
	}
	Cart->UpdateOverlaps();
	TArray<AActor*> OverlappingActors;
	Cart->GetOverlappingActors(OverlappingActors, AAgCharacterBase::StaticClass());
	for (AActor* Actor : OverlappingActors)
	{
		if (AAgCharacterBase* Character = Cast<AAgCharacterBase>(Actor))
		{
			TryApplyDamage(State, *Character);
		}
	}
}

void AAgRail::TryApplyDamage(FCartState& State, AAgCharacterBase& Character)
{
	AActor* Cart = State.Cart.Get();
	if (!bMoving || !HasEnvironmentDamage() || !Cart || Character.IsDead() || State.HitCharacters.Contains(&Character))
	{
		return;
	}
	// 게임 시작 시 BeginPlay 순서에 따라 캐릭터 스탯·어빌리티가 아직 초기화되지 않았을 수 있어 다음 틱으로 보류합니다.
	if (!Character.HasActorBegunPlay())
	{
		State.PendingCharacters.Add(&Character);
		SchedulePendingProcessing();
		return;
	}
	State.HitCharacters.Add(&Character);
	Character.ApplyEnvironmentDamage(*Cart, HPDamage, PPDamage, HitReaction, Character.GetActorLocation());
}

void AAgRail::SchedulePendingProcessing()
{
	if (UWorld* World = GetWorld())
	{
		if (!PendingTimerHandle.IsValid())
		{
			PendingTimerHandle = World->GetTimerManager().SetTimerForNextTick(this, &ThisClass::ProcessPendingCharacters);
		}
	}
}

void AAgRail::ProcessPendingCharacters()
{
	PendingTimerHandle.Invalidate();
	if (!bMoving || !HasEnvironmentDamage())
	{
		for (FCartState& State : CartStates)
		{
			State.PendingCharacters.Reset();
		}
		return;
	}
	for (FCartState& State : CartStates)
	{
		AActor* Cart = State.Cart.Get();
		TArray<TWeakObjectPtr<AAgCharacterBase>> Pending = State.PendingCharacters.Array();
		State.PendingCharacters.Reset();
		if (!Cart)
		{
			continue;
		}
		for (const TWeakObjectPtr<AAgCharacterBase>& WeakCharacter : Pending)
		{
			if (AAgCharacterBase* Character = WeakCharacter.Get())
			{
				if (Cart->IsOverlappingActor(Character))
				{
					TryApplyDamage(State, *Character);
				}
			}
		}
	}
}

void AAgRail::HandleCartBeginOverlap(AActor* OverlappedActor, AActor* OtherActor)
{
	AAgCharacterBase* Character = Cast<AAgCharacterBase>(OtherActor);
	FCartState* State = FindCartState(OverlappedActor);
	if (Character && State)
	{
		TryApplyDamage(*State, *Character);
	}
}

void AAgRail::HandleCartEndOverlap(AActor* OverlappedActor, AActor* OtherActor)
{
	AAgCharacterBase* Character = Cast<AAgCharacterBase>(OtherActor);
	FCartState* State = FindCartState(OverlappedActor);
	if (Character && State && !OverlappedActor->IsOverlappingActor(Character))
	{
		State->HitCharacters.Remove(Character);
		State->PendingCharacters.Remove(Character);
	}
}
