// Copyright Woogle. All Rights Reserved.

#include "AbilitySystem/Tasks/AgAbilityTask_AreaHit.h"
#include "AbilitySystem/AgGameplayAbility.h"
#include "AbilitySystem/AgGameplayEffectContext.h"
#include "AbilitySystem/AgTargeting.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Character/AgCharacterBase.h"
#include "Core/AgCollision.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"

UAbilityTask* FAgAreaHitParams::MakeTask(const FAgTaskContext& Context) const
{
	UAgAbilityTask_AreaHit* Task = UAbilityTask::NewAbilityTask<UAgAbilityTask_AreaHit>(&Context.Ability);
	Task->Params = *this;
	return Task;
}

void UAgAbilityTask_AreaHit::Activate()
{
	AAgCharacterBase* Character = CastChecked<AAgCharacterBase>(GetAvatarActor());
	const UAgGameplayAbility* AgAbility = CastChecked<UAgGameplayAbility>(Ability);
	const TSharedPtr<FAgHitState> HitState = MakeShared<FAgHitState>();
	// 프리셋의 구는 캡슐로 찾으므로, 그중 몸이 범위에 닿은 대상만 칩니다.
	TArray<FOverlapResult> Overlaps;
	GetWorld()->OverlapMultiByChannel(Overlaps, Character->GetActorLocation(), FQuat::Identity, ECC_AgDamage,
		FCollisionShape::MakeSphere(Params.Area.Range), FCollisionQueryParams(SCENE_QUERY_STAT(AgAreaHit), false, Character));
	TSet<const AActor*> Touched;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		Touched.Add(Overlap.GetActor());
	}
	for (AActor* Target : AgTargeting::FindTargets(Params.Area, *Character))
	{
		if (!Touched.Contains(Target))
		{
			continue;
		}
		if (UAbilitySystemComponent* TargetASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Target))
		{
			const FGameplayEffectSpecHandle Spec = AgAbility->MakeDamageSpec(Params.Damage, HitState);
			Spec.Data->GetContext().AddOrigin(Target->GetActorLocation());
			AbilitySystemComponent->ApplyGameplayEffectSpecToTarget(*Spec.Data, TargetASC);
		}
		// 피해가 행동을 끝냈으면 남은 대상은 치지 않습니다.
		if (IsFinished() || !AgAbility->IsActive())
		{
			break;
		}
	}
	EndTask();
}
