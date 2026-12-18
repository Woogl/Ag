// Copyright Woogle. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Data/AgAttackData.h"
#include "GameFramework/Actor.h"
#include "AgRail.generated.h"

class AAgCharacterBase;
class USplineComponent;

UENUM(BlueprintType)
enum class EAgRailStartMode : uint8
{
	AlwaysMove,
	Interaction,
};

DECLARE_MULTICAST_DELEGATE_OneParam(FAgRailMoveStateChanged, bool /* bMoving */);
DECLARE_MULTICAST_DELEGATE_ThreeParams(FAgRailCartMoved, AActor* /* Cart */, const FTransform& /* OldTransform */, const FTransform& /* NewTransform */);

/** 연결된 액터들을 스플라인을 따라 움직이는 레일입니다. Closed Loop가 꺼져 있으면 왕복형, 켜져 있으면 순환형입니다. */
UCLASS()
class AAgRail : public AActor
{
	GENERATED_BODY()

public:
	AAgRail();

	/** 주행을 시작합니다. 속도가 0이거나 이미 실행 중이면 무시합니다. */
	UFUNCTION(BlueprintCallable, Category = "Rail")
	void StartMoving();

	/** 주행을 멈춥니다. */
	UFUNCTION(BlueprintCallable, Category = "Rail")
	void StopMoving();

	/** 주행을 멈추고 모든 광차를 처음 배치된 시작 위치로 되돌립니다. */
	UFUNCTION(BlueprintCallable, Category = "Rail")
	void ResetToStart();

	UFUNCTION(BlueprintCallable, Category = "Rail")
	bool IsMoving() const;

	UFUNCTION(BlueprintCallable, Category = "Rail")
	bool IsAtStart() const;

	bool IsClosedLoop() const;
	bool IsReverseDirection() const;
	float GetSpeed() const;
	float GetEndWaitTime() const;
	float GetSplineLength() const;
	float FindClosestDistance(const FVector& WorldLocation) const;
	FTransform GetTransformAtDistance(float Distance, bool bReverseTangent = false) const;

	/** 레일에 이동할 액터를 등록합니다. 왕복형에 이미 다른 액터가 있으면 false를 반환합니다. */
	UFUNCTION(BlueprintCallable, Category = "Rail")
	bool RegisterCart(AActor* Cart);

	UFUNCTION(BlueprintCallable, Category = "Rail")
	void UnregisterCart(AActor* Cart);

	FAgRailMoveStateChanged OnMoveStateChanged;
	FAgRailCartMoved OnCartMoved;

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;
#if WITH_EDITOR
	virtual void CheckForErrors() override;
#endif

private:
	struct FCartState
	{
		TWeakObjectPtr<AActor> Cart;
		float InitialDistance = 0.f;
		float CurrentDistance = 0.f;
		TSet<TWeakObjectPtr<AAgCharacterBase>> HitCharacters;
		TSet<TWeakObjectPtr<AAgCharacterBase>> PendingCharacters;
	};

	bool HasEnvironmentDamage() const;
	FCartState* FindCartState(const AActor* Cart);
	void SetMovingState(bool bNewMoving);
	void AdvanceShuttle(float DeltaSeconds, float SplineLength);
	void AdvanceLoop(float DeltaSeconds, float SplineLength);
	void ApplyTransformAtDistance(AActor& Cart, float Distance, bool bNotifyMoved = false) const;
	void ApplyToOverlappingCharacters(FCartState& State);
	void TryApplyDamage(FCartState& State, AAgCharacterBase& Character);
	void SchedulePendingProcessing();
	void ProcessPendingCharacters();

	UFUNCTION()
	void HandleCartBeginOverlap(AActor* OverlappedActor, AActor* OtherActor);

	UFUNCTION()
	void HandleCartEndOverlap(AActor* OverlappedActor, AActor* OtherActor);

	UPROPERTY(VisibleAnywhere, Category = "Rail")
	TObjectPtr<USplineComponent> Spline;

	/** 레일 위를 주행할 액터 목록입니다. 왕복형은 최대 1대, 순환형은 여러 대를 지정할 수 있습니다. */
	UPROPERTY(EditInstanceOnly, Category = "Rail")
	TArray<TObjectPtr<AActor>> Carts;

	UPROPERTY(EditAnywhere, Category = "Rail")
	EAgRailStartMode StartMode = EAgRailStartMode::AlwaysMove;

	/** 켜면 스플라인 점 순서의 반대 방향을 첫 주행 방향으로 사용합니다. */
	UPROPERTY(EditAnywhere, Category = "Rail")
	bool bReverseDirection = false;

	/** 주행 속도(cm/s). 0이면 정지 상태를 유지합니다. */
	UPROPERTY(EditAnywhere, Category = "Rail", meta = (ClampMin = "0.0"))
	float Speed = 0.f;

	/** 왕복형 끝점 대기 시간(초). 0이면 즉시 출발, 음수면 끝점에 계속 정차합니다. */
	UPROPERTY(EditAnywhere, Category = "Rail")
	float EndWaitTime = 0.f;

	/** 주행 중 접촉 시 적용할 고정 HP 피해량입니다. */
	UPROPERTY(EditAnywhere, Category = "EnvironmentDamage", meta = (ClampMin = "0.0"))
	float HPDamage = 0.f;

	/** 주행 중 접촉 시 적용할 고정 PP 피해량입니다. */
	UPROPERTY(EditAnywhere, Category = "EnvironmentDamage", meta = (ClampMin = "0.0"))
	float PPDamage = 0.f;

	/** 주행 중 접촉 시 적용할 피격 반응입니다. HP·PP 피해가 모두 0이고 None이면 환경 대미지를 적용하지 않습니다. */
	UPROPERTY(EditAnywhere, Category = "EnvironmentDamage")
	EAgHitReaction HitReaction = EAgHitReaction::None;

	TArray<FCartState> CartStates;
	float DirectionSign = 1.f;
	float RemainingWaitTime = 0.f;
	bool bMoving = false;
	FTimerHandle PendingTimerHandle;
};
