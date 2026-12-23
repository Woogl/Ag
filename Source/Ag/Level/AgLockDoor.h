// Copyright Woogle. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AgLockDoor.generated.h"

class AAgRail;
class UArrowComponent;
class UBoxComponent;
class UStaticMeshComponent;

UENUM(BlueprintType)
enum class EAgLockConditionType : uint8
{
	GroupCombat,
	CartMoving,
	Quest,
};

USTRUCT(BlueprintType)
struct FAgLockCondition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LockDoor")
	EAgLockConditionType Type = EAgLockConditionType::GroupCombat;

	/** 그룹 전투 조건에 연결할 적 그룹 이름입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LockDoor", meta = (EditCondition = "Type == EAgLockConditionType::GroupCombat", EditConditionHides))
	FName GroupId;

	/** 광차 주행 조건에 연결할 레일입니다. */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "LockDoor", meta = (EditCondition = "Type == EAgLockConditionType::CartMoving", EditConditionHides))
	TObjectPtr<AAgRail> Rail;

	/** 퀘스트 조건에 연결할 퀘스트 ID입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LockDoor", meta = (EditCondition = "Type == EAgLockConditionType::Quest", EditConditionHides, GetOptions = "Ag.AgQuestSet.GetQuestIds"))
	FName QuestId;
};

/**
 * 지정한 조건을 만족하는 동안 닫혀 이동·시선·공격·투사체를 벽과 같이 막는 잠금 문입니다.
 * 액터의 로컬 +X 방향이 안쪽(문이 닫힐 때 플레이어를 가두고 캐릭터를 밀어내는 방향)입니다.
 */
UCLASS()
class AAgLockDoor : public AActor
{
	GENERATED_BODY()

public:
	AAgLockDoor();

	UFUNCTION(BlueprintCallable, Category = "LockDoor")
	bool IsLocked() const;

	/** 광차 주행 조건 하나만 쓰도록 설정합니다. 열차 입구 문 연동에 사용합니다. */
	UFUNCTION(BlueprintCallable, Category = "LockDoor")
	void SetRail(AAgRail* InRail);

	UFUNCTION(BlueprintCallable, Category = "LockDoor")
	void SetConditions(const TArray<FAgLockCondition>& InConditions);

	const TArray<FAgLockCondition>& GetConditions() const;

	/** 대상 퀘스트의 '잠금 풀기' 결과가 이 문에 적용될 때 호출합니다. */
	UFUNCTION(BlueprintCallable, Category = "LockDoor")
	void UnlockQuestCondition(FName QuestId);

	UStaticMeshComponent* GetDoorMesh() const;
	UBoxComponent* GetInsideVolume() const;

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;
#if WITH_EDITOR
	virtual void CheckForErrors() override;
#endif

private:
	struct FConditionRuntimeState
	{
		bool bLocked = false;
		FDelegateHandle RailHandle;
	};

	void BindConditions();
	void UnbindConditions();
	void HandleGroupCombatEntered(FName GroupId);
	void HandleGroupDefeatedOrReset(FName GroupId);
	void HandleRailMoveStateChanged(bool bMoving, int32 ConditionIndex);
	void EvaluateLockState(bool bPushCharacters);
	void ApplyLockedState(bool bPushCharacters);
	void UpdateTickEnabled();
	bool HasAnyLockedCondition() const;
	bool IsPlayerCapsuleFullyInside() const;
	void PushOverlappingCharactersInward() const;

	UPROPERTY(VisibleAnywhere, Category = "LockDoor")
	TObjectPtr<UStaticMeshComponent> DoorMesh;

	/** 그룹 전투 조건에서 플레이어가 안쪽에 들어왔는지 판정하는 공간입니다. */
	UPROPERTY(VisibleAnywhere, Category = "LockDoor")
	TObjectPtr<UBoxComponent> InsideVolume;

	/** 문에 연결된 잠금 조건 목록입니다. 하나라도 잠긴 동안 문이 닫혀 있고, 모두 풀려야 열립니다. */
	UPROPERTY(EditInstanceOnly, Category = "LockDoor")
	TArray<FAgLockCondition> Conditions;

#if WITH_EDITORONLY_DATA
	UPROPERTY()
	TObjectPtr<UArrowComponent> InwardArrow;
#endif

	TArray<FConditionRuntimeState> ConditionStates;
	FDelegateHandle GroupCombatEnteredHandle;
	FDelegateHandle GroupDefeatedHandle;
	FDelegateHandle GroupResetHandle;
	bool bDoorLocked = false;
	bool bPendingUnlock = false;
};
