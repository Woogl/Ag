// Copyright Woogle. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/AgInteractable.h"
#include "AgWaveDevice.generated.h"

class USphereComponent;
class UStaticMeshComponent;

/**
 * 상호작용하면 이 장치를 조건으로 삼은 퀘스트의 장치 작동 조건을 만족시키는 웨이브 장치입니다. 쓸 수 있는지는 퀘스트의 상태가
 * 정하고, 쓸 수 없는 동안에는 작동한 모습(ActivatedMark)을 보입니다.
 */
UCLASS(Abstract)
class AAgWaveDevice : public AActor, public IAgInteractable
{
	GENERATED_BODY()

public:
	AAgWaveDevice();

	virtual FText GetInteractionText() const override;
	virtual FVector GetInteractionLocation() const override;
	virtual void Interact(AAgPlayerCharacter& Player) override;

#if WITH_EDITOR
	virtual void CheckForErrors() override;
#endif

protected:
	virtual void BeginPlay() override;

private:
	/** 퀘스트의 상태에 맞춰 범위의 충돌과 작동한 모습을 바꿉니다. */
	void UpdateState();

	UPROPERTY(VisibleAnywhere, Category = "WaveDevice")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** 쓸 수 없는 동안 보이는 표시입니다. */
	UPROPERTY(VisibleAnywhere, Category = "WaveDevice")
	TObjectPtr<UStaticMeshComponent> ActivatedMark;

	/** 이 컴포넌트의 위치가 안내 지점이자 범위의 중심입니다. */
	UPROPERTY(VisibleAnywhere, Category = "WaveDevice")
	TObjectPtr<USceneComponent> PromptPoint;

	UPROPERTY(VisibleAnywhere, Category = "WaveDevice")
	TObjectPtr<USphereComponent> InteractionRange;

	/** Quests.json의 DeviceActivated 조건이 가리키는 이 장치의 ID입니다. */
	UPROPERTY(EditInstanceOnly, Category = "WaveDevice", meta = (GetOptions = "Ag.AgQuestSet.GetDeviceIds"))
	FName DeviceId;

	/** 이 장치로 진행하는 퀘스트 모두입니다. 하나라도 진행 중이거나 완료면 장치를 쓸 수 없습니다. */
	UPROPERTY(EditInstanceOnly, Category = "WaveDevice", meta = (GetOptions = "Ag.AgQuestSet.GetQuestIds"))
	TArray<FName> Quests;

	/** 안내에 적는 행동 이름입니다. 문구 표(Content/StringTables/StringTable.csv)의 항목을 고릅니다. */
	UPROPERTY(EditAnywhere, Category = "WaveDevice")
	FText InteractionText;
};
