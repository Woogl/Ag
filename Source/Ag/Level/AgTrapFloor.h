// Copyright Woogle. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AgTrapFloor.generated.h"

class UBoxComponent;
class UNiagaraSystem;
class UStaticMeshComponent;

/** 플레이어가 닿는 즉시 예고 없이 사라지며 파편 FX를 재생하는 함정 바닥입니다. */
UCLASS()
class AAgTrapFloor : public AActor
{
	GENERATED_BODY()

public:
	AAgTrapFloor();

	UFUNCTION(BlueprintCallable, Category = "TrapFloor")
	bool IsBroken() const;

	UStaticMeshComponent* GetFloorMesh() const;

protected:
	virtual void BeginPlay() override;

private:
	void SyncTriggerVolume();
	void TryTriggerByActor(AActor* OtherActor);
	void TriggerBreak();

	UFUNCTION()
	void HandleTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void HandleFloorHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

	UPROPERTY(VisibleAnywhere, Category = "TrapFloor")
	TObjectPtr<UStaticMeshComponent> FloorMesh;

	UPROPERTY(VisibleAnywhere, Category = "TrapFloor")
	TObjectPtr<UBoxComponent> TriggerVolume;

	UPROPERTY(EditAnywhere, Category = "TrapFloor")
	TObjectPtr<UNiagaraSystem> BreakVFX;

	bool bBroken = false;
};
