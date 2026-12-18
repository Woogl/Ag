// Copyright Woogle. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "AgLockDoorComponent.generated.h"

class AAgRail;

/**
 * 지정한 조건(광차 주행 등)을 만족하는 동안 닫혀 이동·시선·공격·투사체를 막는 잠금 문 컴포넌트입니다.
 * 로컬 +X 방향이 안쪽(문이 닫힐 때 캐릭터를 밀어내는 방향)입니다.
 */
UCLASS(ClassGroup = (Ag), meta = (BlueprintSpawnableComponent))
class UAgLockDoorComponent : public UStaticMeshComponent
{
	GENERATED_BODY()

public:
	UAgLockDoorComponent();

	bool IsLocked() const;
	void SetRail(AAgRail* InRail);
	void SetLocked(bool bNewLocked);

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void BindRail(AAgRail* InRail);
	void UnbindRail();
	void HandleRailMoveStateChanged(bool bMoving);
	void ApplyLockedState(bool bPushCharacters);
	void PushOverlappingCharactersInward() const;

	/** 광차 주행 잠금 조건에 연결할 레일입니다. */
	UPROPERTY(EditInstanceOnly, Category = "LockDoor")
	TObjectPtr<AAgRail> Rail;

	FDelegateHandle RailMoveStateHandle;
	bool bLocked = false;
};
