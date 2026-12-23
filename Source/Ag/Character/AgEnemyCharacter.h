// Copyright Woogle. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AI/AgPatrolRoute.h"
#include "Character/AgCharacterBase.h"
#include "GameplayTagContainer.h"
#include "AgEnemyCharacter.generated.h"

class APlayerController;
class UAnimMontage;
class UAgNameplateComponent;
class UStateTree;
class UWidgetComponent;
struct FAbilityEndedData;
struct FAgPatternSelection;

UCLASS(Abstract)
class AAgEnemyCharacter : public AAgCharacterBase
{
	GENERATED_BODY()

public:
	AAgEnemyCharacter();

	virtual bool CanLosePP() const override;

	/** 피격 반응, 그로기, 기절, 처형 피격 중입니다. */
	bool IsReacting() const;

	/** 기절 효과를 겁니다. 사망·그로기·처형 중에는 무시하고, PP가 0 이하이면 그로기를 시작합니다. */
	void ApplyStun();

	/** HP가 들어선 페이즈로 아직 전환하지 않았습니다. */
	bool IsPhaseTransitionPending() const;

	/** 페이즈 전환 어빌리티를 발동하고, 발동했으면 페이즈를 올립니다. 그래서 전환이 취소되어도 같은 페이즈로는 다시 전환하지 않습니다. */
	bool StartPhaseTransition();

	bool IsPhaseTransitionActive() const;

	/** 대상과의 거리와 현재 페이즈에서 지금 발동할 수 있는 패턴을 가중치와 함께 모읍니다. 반응형 패턴은 반응 확률이 가중치입니다. */
	void GatherPatterns(float TargetDistance, bool bResponse, TArray<TPair<FName, float>>& OutCandidates) const;

	/** 현재 페이즈에서 쓰고 쿨다운이 끝난 패턴(반응형 패턴 제외)의 발동 가능 거리를 모읍니다. 거리와 대상 찾기는 보지 않습니다. */
	void GatherReadyPatternRanges(TArray<FFloatInterval>& OutRanges) const;

	/** 반응형 패턴을 포함해 패턴을 실행하고 있습니다. */
	bool IsRunningPattern() const;

	virtual bool CanReturnToNonCombat() const
	{
		return true;
	}

	virtual bool HasNameplate() const
	{
		return true;
	}

	AAgPatrolRoute* GetPatrolRoute() const
	{
		return PatrolRoute;
	}

	FName GetGroupId() const
	{
		return GroupId;
	}

	const FTransform& GetHomeTransform() const
	{
		return HomeTransform;
	}

	/** 웨이브의 적이면 참입니다. 플레이어를 늘 인식한 것으로 보아 나타나자마자 전투에 들어가고 비전투로 돌아가지 않습니다. */
	bool AlwaysNoticesTarget() const
	{
		return bAlwaysNoticesTarget;
	}

	/** 스포너가 생성을 마치기 전에 레벨의 배치 값을 줍니다. */
	void SetPlacement(AAgPatrolRoute* InPatrolRoute, FName InGroupId, bool bInAlwaysNoticesTarget);

	virtual void PreInitializeComponents() override;

	virtual void GetActorEyesViewPoint(FVector& OutLocation, FRotator& OutRotation) const override;

	virtual FVector GetTargetLocation(AActor* RequestedBy = nullptr) const override;

#if WITH_EDITOR
	virtual void CheckForErrors() override;
#endif

	UPROPERTY(EditDefaultsOnly, Category = "AI")
	TObjectPtr<UStateTree> AIStateTree;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;

	virtual void Die(const FGameplayEventData& DeathEvent) override;

private:
	/** 현재 HP로 들어선 마지막 페이즈입니다. 전환을 발동해야 현재 페이즈가 됩니다. */
	int32 GetReachedPhase() const;

	/** AI가 고르는 패턴은 패턴 선택 값이 있는 어빌리티입니다. 아니면 없습니다. */
	const FAgPatternSelection* FindPattern(FName Id) const;

	bool CanActivatePattern(FName Id) const;

	void DieWithDeathMotion(UAnimMontage& DeathMontage, float StartPosition);
	void HandleDeathMotionBlendingOut(UAnimMontage* Montage, bool bInterrupted);
	/** 처형 시작으로 그로기가 끝나면 PP 회복은 처형 피격 종료까지 미룹니다. */
	void HandleGroggyChanged(const FGameplayTag Tag, int32 NewCount);

	void HandleGroggyEvent(const FGameplayEventData* Payload);

	void HandleStunChanged(const FGameplayTag Tag, int32 NewCount);

	void HandleAbilityEnded(const FAbilityEndedData& Data);

	void UpdateWorldWidgets();

	/** 네임플레이트 기준점이 화면 안에 있고, 카메라에서 몸 중심까지 벽·지형에 가리지 않았습니다. */
	bool IsNameplateInView(const APlayerController& PlayerController) const;

	// 레벨의 배치 값은 스포너가 갖고, 생성할 때 SetPlacement로 줍니다.
	UPROPERTY(VisibleInstanceOnly, Category = "AI")
	TObjectPtr<AAgPatrolRoute> PatrolRoute;

	/** 같은 이름을 가진 적끼리 플레이어 인식을 나눕니다. 비어 있으면 그룹이 없습니다. */
	UPROPERTY(VisibleInstanceOnly, Category = "AI")
	FName GroupId;

	bool bAlwaysNoticesTarget = false;

	UPROPERTY(VisibleAnywhere, Category = "UI")
	TObjectPtr<UWidgetComponent> LockOnMarker;

	UPROPERTY(VisibleAnywhere, Category = "UI")
	TObjectPtr<UAgNameplateComponent> Nameplate;

	FTransform HomeTransform;

	int32 Phase = 1;

	int32 DeathMotionInstanceId = INDEX_NONE;

	FDelegateHandle GroggyEventHandle;
};
