// Copyright Woogle. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/AgInteractable.h"
#include "AgTrain.generated.h"

class AAgCharacterBase;
class AAgEnemySpawner;
class AAgLockDoor;
class AAgPlayerCharacter;
class AAgRail;
class UBoxComponent;
class USphereComponent;
class UStaticMeshComponent;

/**
 * 레일 위를 주행하는 열차입니다. 차체, 입구 문(잠금 문), 뒷문, 출발 장치를 모두 포함하며,
 * 주행 중 내부 공중 캐릭터가 열차와 함께 움직이도록 보정하고 휴식·재시작 시 상태를 복원합니다.
 */
UCLASS()
class AAgTrain : public AActor, public IAgInteractable
{
	GENERATED_BODY()

public:
	AAgTrain();

	bool CanStart(const AAgPlayerCharacter& Player) const;

	UFUNCTION(BlueprintCallable, Category = "Train")
	void StartTrain();

	/** 체크포인트에서 휴식할 때 열차를 시작 위치로 되돌리고, 적 처치 저장 여부에 따라 재탑승·출발 전 상태를 적용합니다. */
	UFUNCTION(BlueprintCallable, Category = "Train")
	void ResetOnRest();

	bool IsCharacterInside(const AAgCharacterBase& Character) const;

	UFUNCTION(BlueprintCallable, Category = "Train")
	bool IsRearDoorOpen() const;

	UFUNCTION(BlueprintCallable, Category = "Train")
	bool IsEntranceDoorLocked() const;

	AAgRail* GetRail() const
	{
		return Rail;
	}

	UFUNCTION(BlueprintCallable, Category = "Train")
	void SetRail(AAgRail* InRail);

	UFUNCTION(BlueprintCallable, Category = "Train")
	void SetEnemySpawner(AAgEnemySpawner* InEnemySpawner);

	virtual FText GetInteractionText() const override;
	virtual FVector GetInteractionLocation() const override;
	virtual bool CanInteract(const AAgPlayerCharacter& Player) const override;
	virtual void Interact(AAgPlayerCharacter& Player) override;

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void SetRearDoorOpen(bool bOpen);
	void ApplyStateFromProgress();
	void UpdateStartInteractionCollision();
	void HandleCartMoved(AActor* Cart, const FTransform& OldTransform, const FTransform& NewTransform);
	void HandleRailMoveStateChanged(bool bMoving);
	bool IsBasedOnTrain(const AAgCharacterBase& Character) const;

	/** 차체·바닥·벽·지붕 메시입니다. */
	UPROPERTY(VisibleAnywhere, Category = "Train")
	TObjectPtr<UStaticMeshComponent> BodyMesh;

	/** 열차 내부 공간을 나타내는 판정 볼륨입니다. */
	UPROPERTY(VisibleAnywhere, Category = "Train")
	TObjectPtr<UBoxComponent> InteriorVolume;

	/** 플레이어가 타고 내리는 입구 문(잠금 문)이 붙는 기준점입니다. 로컬 +X가 열차 안쪽입니다. */
	UPROPERTY(VisibleAnywhere, Category = "Train")
	TObjectPtr<USceneComponent> EntranceDoorPoint;

	/** 입구 문으로 생성할 잠금 문 클래스입니다. */
	UPROPERTY(EditDefaultsOnly, Category = "Train")
	TSubclassOf<AAgLockDoor> EntranceDoorClass;

	/** 열차 내부와 뒤쪽 적 공간 사이의 뒷문입니다. */
	UPROPERTY(VisibleAnywhere, Category = "Train")
	TObjectPtr<UStaticMeshComponent> RearDoorMesh;

	/** 출발 장치의 기준점입니다. 메시 크기를 바꿔도 안내 지점과 상호작용 범위가 유지되도록 분리합니다. */
	UPROPERTY(VisibleAnywhere, Category = "Train")
	TObjectPtr<USceneComponent> StartDeviceRoot;

	/** 열차 내부에 배치하는 출발 장치 메시입니다. */
	UPROPERTY(VisibleAnywhere, Category = "Train")
	TObjectPtr<UStaticMeshComponent> StartDeviceMesh;

	/** 출발 장치의 안내 지점입니다(장치 바닥에서 1.2m 높이). */
	UPROPERTY(VisibleAnywhere, Category = "Train")
	TObjectPtr<USceneComponent> StartPromptPoint;

	/** 출발 장치의 상호작용 범위 구입니다(안내 지점 중심 반지름 2m). */
	UPROPERTY(VisibleAnywhere, Category = "Train")
	TObjectPtr<USphereComponent> StartInteractionRange;

	/** 이 열차가 주행하는 왕복형 레일입니다. */
	UPROPERTY(EditInstanceOnly, Category = "Train")
	TObjectPtr<AAgRail> Rail;

	/** 열차 뒤쪽 공간의 적(슈퍼 테러리스트) 스포너입니다. */
	UPROPERTY(EditInstanceOnly, Category = "Train")
	TObjectPtr<AAgEnemySpawner> EnemySpawner;

	/** 출발 장치 안내에 적는 행동 이름입니다. 문구 표(Content/StringTables/StringTable.csv)의 항목을 고릅니다. */
	UPROPERTY(EditAnywhere, Category = "Train")
	FText InteractionText;

	UPROPERTY(Transient)
	TObjectPtr<AAgLockDoor> EntranceDoor;

	FDelegateHandle CartMovedHandle;
	FDelegateHandle RailMoveStateHandle;
	bool bRearDoorOpen = false;
};
