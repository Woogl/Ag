// Copyright Woogle. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AgRailCart.generated.h"

class AAgRail;
class UStaticMeshComponent;

UENUM(BlueprintType)
enum class EAgRailCartStartMode : uint8
{
	AlwaysMove,
	Interaction,
};

DECLARE_MULTICAST_DELEGATE_OneParam(FAgRailCartMoveStateChanged, bool /* bMoving */);

/** 레일 위를 주행하는 광차입니다. */
UCLASS()
class AAgRailCart : public AActor
{
	GENERATED_BODY()

public:
	AAgRailCart();

	/** 주행을 시작합니다. 속도가 0이거나 이미 실행 중이면 무시합니다. */
	UFUNCTION(BlueprintCallable, Category = "Rail")
	void StartMoving();

	/** 주행을 멈춥니다. */
	UFUNCTION(BlueprintCallable, Category = "Rail")
	void StopMoving();

	UFUNCTION(BlueprintCallable, Category = "Rail")
	bool IsMoving() const;
	AAgRail* GetRail() const;
	UStaticMeshComponent* GetMesh() const;

	FAgRailCartMoveStateChanged OnMoveStateChanged;

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;
#if WITH_EDITOR
	virtual void PostEditMove(bool bFinished) override;
	virtual void CheckForErrors() override;
#endif

private:
	void SnapToRail();
	void SetMovingState(bool bNewMoving);
	void AdvanceShuttle(float DeltaSeconds, float Speed, float SplineLength);
	void AdvanceLoop(float DeltaSeconds, float Speed, float SplineLength);
	void ApplyTransformAtDistance(float Distance);

	UPROPERTY(VisibleAnywhere, Category = "Rail")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(EditInstanceOnly, Category = "Rail")
	TObjectPtr<AAgRail> Rail;

	UPROPERTY(EditAnywhere, Category = "Rail")
	EAgRailCartStartMode StartMode = EAgRailCartStartMode::AlwaysMove;

	float CurrentDistance = 0.f;
	float DirectionSign = 1.f;
	float RemainingWaitTime = 0.f;
	bool bMoving = false;
};
