// Copyright Woogle. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/AgInteractable.h"
#include "AgTreasureChest.generated.h"

class USphereComponent;
class UStaticMeshComponent;

/**
 * 상호작용하면 뚜껑이 열리고 안에 든 아이템을 주는 보물상자입니다. 최대 보유 수 때문에 다 가져가지 못한 아이템은 상자에 남아
 * 다시 열 수 있고, 남은 아이템이 없으면 상호작용 후보에서 빠집니다. 남은 아이템은 저장 서브시스템에 두므로 던전을 다시 열어도
 * 이어집니다. 범위는 구의 반지름이, 안내 지점은 PromptPoint의 위치가, 내용물은 레벨에 놓은 인스턴스의 Items가 정합니다.
 */
UCLASS(Abstract)
class AAgTreasureChest : public AActor, public IAgInteractable
{
	GENERATED_BODY()

public:
	AAgTreasureChest();

	virtual FText GetInteractionText() const override;
	virtual FVector GetInteractionLocation() const override;
	virtual void Interact(AAgPlayerCharacter& Player) override;

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

private:
	/** 저장에 남은 아이템이 있으면 그것을, 연 적 없는 상자면 내용물을 돌려줍니다. 아이템 데이터에 없는 아이템은 뺍니다. */
	TMap<FName, int32> GetRemainingItems() const;

	/** 남은 아이템에 맞춰 범위의 충돌과 남은 아이템 표시를 바꿉니다. */
	void UpdateState(const TMap<FName, int32>& Remaining);

	UFUNCTION()
	TArray<FString> GetItemIds() const;

	UPROPERTY(VisibleAnywhere, Category = "TreasureChest")
	TObjectPtr<UStaticMeshComponent> Body;

	/** 뚜껑이 도는 축입니다. 이 컴포넌트의 회전이 OpenRotation까지 바뀝니다. */
	UPROPERTY(VisibleAnywhere, Category = "TreasureChest")
	TObjectPtr<USceneComponent> LidHinge;

	UPROPERTY(VisibleAnywhere, Category = "TreasureChest")
	TObjectPtr<UStaticMeshComponent> Lid;

	/** 아이템이 남은 연 상자에만 보입니다. */
	UPROPERTY(VisibleAnywhere, Category = "TreasureChest")
	TObjectPtr<UStaticMeshComponent> RemainingMark;

	/** 이 컴포넌트의 위치가 안내 지점이자 범위의 중심입니다. */
	UPROPERTY(VisibleAnywhere, Category = "TreasureChest")
	TObjectPtr<USceneComponent> PromptPoint;

	UPROPERTY(VisibleAnywhere, Category = "TreasureChest")
	TObjectPtr<USphereComponent> InteractionRange;

	/** 상자에 든 아이템 ID와 수입니다. */
	UPROPERTY(EditInstanceOnly, Category = "TreasureChest", meta = (GetKeyOptions = "GetItemIds"))
	TMap<FName, int32> Items;

	/** 안내에 적는 행동 이름입니다. 문구 표(Content/StringTables/StringTable.csv)의 항목을 고릅니다. */
	UPROPERTY(EditAnywhere, Category = "TreasureChest")
	FText InteractionText;

	/** 다 열린 뚜껑 축의 상대 회전입니다. */
	UPROPERTY(EditDefaultsOnly, Category = "TreasureChest")
	FRotator OpenRotation;

	/** 뚜껑이 다 열리기까지의 초입니다. */
	UPROPERTY(EditDefaultsOnly, Category = "TreasureChest")
	float OpenTime = 1.f;

	/** 뚜껑이 열리기 시작한 뒤 지난 초입니다. */
	float OpenElapsed = 0.f;
};
