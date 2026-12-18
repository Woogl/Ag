// Copyright Woogle. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AgRail.generated.h"

class AAgRailCart;
class USplineComponent;

/** 광차가 따라 움직이는 스플라인 레일입니다. 스플라인의 Closed Loop가 꺼져 있으면 왕복형, 켜져 있으면 순환형입니다. */
UCLASS()
class AAgRail : public AActor
{
	GENERATED_BODY()

public:
	AAgRail();

	bool IsClosedLoop() const;
	bool IsReverseDirection() const;
	float GetSpeed() const;
	float GetEndWaitTime() const;

	float GetSplineLength() const;
	float FindClosestDistance(const FVector& WorldLocation) const;
	FTransform GetTransformAtDistance(float Distance, bool bReverseTangent = false) const;

	/** 왕복형 레일에 광차를 등록합니다. 이미 다른 광차가 있으면 false를 반환합니다. 순환형은 항상 true입니다. */
	bool RegisterCart(AAgRailCart& Cart);
	void UnregisterCart(AAgRailCart& Cart);

#if WITH_EDITOR
	virtual void CheckForErrors() override;
#endif

private:
	UPROPERTY(VisibleAnywhere, Category = "Rail")
	TObjectPtr<USplineComponent> Spline;

	/** 켜면 스플라인 점 순서의 반대 방향을 첫 주행 방향으로 사용합니다. */
	UPROPERTY(EditAnywhere, Category = "Rail")
	bool bReverseDirection = false;

	/** 주행 속도(cm/s). 0이면 정지 상태를 유지합니다. */
	UPROPERTY(EditAnywhere, Category = "Rail", meta = (ClampMin = "0.0"))
	float Speed = 0.f;

	/** 왕복형 끝점 대기 시간(초). 0이면 즉시 출발, 음수면 끝점에 계속 정차합니다. */
	UPROPERTY(EditAnywhere, Category = "Rail")
	float EndWaitTime = 0.f;

	TWeakObjectPtr<AAgRailCart> ShuttleCart;
};
