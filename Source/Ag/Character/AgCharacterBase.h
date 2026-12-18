// Copyright Woogle. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/AgAbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "Engine/EngineTypes.h"
#include "GameFramework/Character.h"
#include "GameplayAbilitySpecHandle.h"
#include "GenericTeamAgentInterface.h"
#include "AgCharacterBase.generated.h"

class UAgAbilitySet;
class UAgAttributeSet;
class UAgCharacterData;
struct FAgAbilityData;
class UMotionWarpingComponent;
class UAgHitPhysicsComponent;
class UAnimMontage;
enum class EAgHitReaction : uint8;
struct FGameplayAbilitySpec;
struct FGameplayEventData;
struct FGameplayTag;
struct FOnAttributeChangeData;

UCLASS(Abstract)
class AAgCharacterBase : public ACharacter, public IAbilitySystemInterface, public IGenericTeamAgentInterface
{
	GENERATED_BODY()

public:
	AAgCharacterBase(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	virtual UAgAbilitySystemComponent* GetAbilitySystemComponent() const override;

	virtual FGenericTeamId GetGenericTeamId() const override;

	UAgAttributeSet* GetAttributeSet() const
	{
		return AttributeSet;
	}

	UAgCharacterData* GetCharacterData() const
	{
		return CharacterData;
	}

	FName GetCharacterDataId() const
	{
		return CharacterDataId;
	}

	FGameplayAbilitySpec* FindAbilitySpec(FName Id) const;

	FName FindAbilityId(const FGameplayAbilitySpecHandle Handle) const;

	/** 데이터를 다시 읽으면 바뀌므로, 받은 포인터는 그 함수 안에서만 씁니다. */
	const FAgAbilityData* FindAbility(const FGameplayAbilitySpecHandle Handle) const;

	/** 이 캐릭터의 어빌리티 목록에 있는 정의만 찾습니다. 데이터를 다시 읽으면 바뀌므로, 받은 포인터는 그 함수 안에서만 씁니다. */
	const FAgAbilityData* FindAbility(FName Id) const;

	UMotionWarpingComponent* GetMotionWarping() const
	{
		return MotionWarping;
	}

	UAgHitPhysicsComponent* GetHitPhysics() const
	{
		return HitPhysics;
	}

	USceneComponent* GetWeaponComponent() const
	{
		return WeaponComponent;
	}

	bool IsDead() const;

	/** 무기, 투사체, 범위 적중이 모두 이 판정을 써야 맞는 대상이 공격 방식마다 갈리지 않습니다. */
	bool CanBeHitBy(const AActor& Attacker) const;

	virtual bool CanLosePP() const
	{
		return false;
	}

	/** 수평 단위 벡터이고, 입력이 없으면 0입니다. */
	virtual FVector GetMoveInputDirection() const
	{
		return FVector::ZeroVector;
	}

	AAgCharacterBase* GetLockOnTarget() const;

	/** 몸의 방향을 돌리지 않는 동안입니다(몸 전체 몽타주를 재생하는 행동, 그로기, 사망). */
	bool IsFacingFixed() const;

	/** 그 위치가 등 쪽 90° 안입니다. 백어택, 등 쪽 움찔, 등 뒤의 대상에게 돌지 않는 행동이 같은 판정을 씁니다. */
	bool IsBehind(const FVector& Location) const;

	void Kill();

	void ApplyEnvironmentDamage(AActor& Causer, float HPDamage, float PPDamage, EAgHitReaction HitReaction, const FVector& HitLocation);

	void SetTimeCompensation(float Compensation);

	/** 몽타주 루트 모션이 있으면 엔진이 루트 모션 소스와 띄운 수평 속도를 덮어쓰므로, 모션 밖에서 움직이는 Task가 그동안 끕니다. */
	void PushDisableMontageRootMotion();
	void PopDisableMontageRootMotion();

	virtual void PreInitializeComponents() override;
	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual void PossessedBy(AController* NewController) override;

	virtual void Landed(const FHitResult& Hit) override;

	virtual void LaunchCharacter(FVector LaunchVelocity, bool bXYOverride, bool bZOverride) override;

	virtual void OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PreviousCustomMode = 0) override;
	virtual void NotifyJumpApex() override;
	virtual void MoveBlockedBy(const FHitResult& Impact) override;

	virtual void FellOutOfWorld(const UDamageType& DamageType) override;

protected:
	virtual void ApplyDeathState();

	/** 승패는 게임 모드가 정하므로, 죽은 캐릭터가 게임 모드에 직접 알립니다. */
	void NotifyGameModeOfDeath();

	void StartRagdoll(const FVector& PushVelocity);

	/** 살아 있는 캐릭터가 사망 이벤트를 받으면 한 번 불립니다. */
	virtual void Die(const FGameplayEventData& DeathEvent);

	UPROPERTY(EditDefaultsOnly, Category = "Data", meta = (GetOptions = "GetCharacterDataIds"))
	FName CharacterDataId;

	UPROPERTY(Transient)
	TObjectPtr<UAgCharacterData> CharacterData;

	/** 이 캐릭터가 붙잡고 있는 동안 어빌리티가 가리키는 에셋이 메모리에 남습니다. 같은 종류의 캐릭터가 함께 씁니다. */
	UPROPERTY(Transient)
	TObjectPtr<UAgAbilitySet> AbilitySet;

private:
	void SendEventToSelf(const FGameplayTag& EventTag);

	void HandleDeathEvent(const FGameplayEventData* Payload);

	void GrantAbilities();

	void ApplyEffects();

	UFUNCTION()
	TArray<FString> GetCharacterDataIds() const;

	void InitializeAttributes();

	void HandleMOVChanged(const FOnAttributeChangeData& Data);

	void HandleHitstopChanged(const FGameplayTag Tag, int32 NewCount);

	void HandlePassThroughChanged(const FGameplayTag Tag, int32 NewCount);

	void HandleHiddenChanged(const FGameplayTag Tag, int32 NewCount);

	void HandleDamageCapsuleTagChanged(const FGameplayTag Tag, int32 NewCount);

	void UpdateTimeDilation();

	float TimeCompensation = 1.f;

	FTransform ClampRootMotion(const FTransform& WorldRootMotion, UCharacterMovementComponent* Movement, float DeltaSeconds);

	void DisableRootMotionMontage();

	/** 끄는 동안 새로 시작한 재생(넉업 정점의 블렌드 전환 등)이 루트 모션을 가져가므로 그 재생도 끕니다. */
	UFUNCTION()
	void HandleMontageStarted(UAnimMontage* Montage);

	int32 MontageRootMotionDisableCount = 0;

	int32 RootMotionDisabledMontageId = INDEX_NONE;

	UPROPERTY(VisibleAnywhere, Category = "Abilities")
	TObjectPtr<UAgAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY()
	TObjectPtr<UAgAttributeSet> AttributeSet;

	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> WeaponComponent;

	UPROPERTY(VisibleAnywhere, Category = "Movement")
	TObjectPtr<UMotionWarpingComponent> MotionWarping;

	UPROPERTY(VisibleAnywhere, Category = "Animation")
	TObjectPtr<UAgHitPhysicsComponent> HitPhysics;

	TMap<FGameplayAbilitySpecHandle, FName> AbilityIds;

	TEnumAsByte<ECollisionResponse> PawnResponse = ECR_Block;

	FDelegateHandle DeathEventHandle;
};
