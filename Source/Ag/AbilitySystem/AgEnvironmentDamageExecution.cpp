// Copyright Woogle. All Rights Reserved.

#include "AbilitySystem/AgEnvironmentDamageExecution.h"

#include "AbilitySystem/AgAttributeSet.h"
#include "AbilitySystem/AgGameplayEffectContext.h"
#include "AbilitySystemComponent.h"
#include "Character/AgCharacterBase.h"
#include "Core/AgGameplayTags.h"
#include "Data/AgCharacterData.h"

namespace AgEnvironmentDamageExecutionPrivate
{
	void AddOutput(FGameplayEffectCustomExecutionOutput& Output, const FGameplayAttribute& Attribute, float Change)
	{
		if (Change != 0.f)
		{
			Output.AddOutputModifier(FGameplayModifierEvaluatedData(Attribute, EGameplayModOp::AddBase, Change));
		}
	}

	bool IsInvincible(const FGameplayTagContainer& TargetTags, const AAgCharacterBase& Target)
	{
		if (!TargetTags.HasTag(AgGameplayTags::State_Invincible))
		{
			return false;
		}
		// 누워 있는 동안의 무적은 하위 태그로만 붙으므로, 부모 태그를 직접 가진 효과가 없으면 그 무적뿐이고 플레이어만 지킵니다.
		if (TargetTags.HasTagExact(AgGameplayTags::State_Invincible))
		{
			return true;
		}
		return Target.GetCharacterData()->Team == EAgTeam::Player;
	}
} // namespace AgEnvironmentDamageExecutionPrivate

void UAgEnvironmentDamageExecution::Execute_Implementation(const FGameplayEffectCustomExecutionParameters& ExecutionParams, FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const
{
	FGameplayEffectSpec& Spec = *ExecutionParams.GetOwningSpecForPreExecuteMod();
	const FGameplayTagContainer& TargetTags = Spec.CapturedTargetTags.GetActorTags();
	const AAgCharacterBase& Target = *CastChecked<AAgCharacterBase>(ExecutionParams.GetTargetAbilitySystemComponent()->GetAvatarActor());

	if (TargetTags.HasTag(AgGameplayTags::State_PerfectDodgeWindow))
	{
		Spec.AddDynamicAssetTag(AgGameplayTags::Effect_Damage_Result_PerfectDodge);
		return;
	}
	if (AgEnvironmentDamageExecutionPrivate::IsInvincible(TargetTags, Target))
	{
		return;
	}

	const FGameplayEffectContext* Context = Spec.GetContext().Get();
	const FAgGameplayEffectContext* AgContext =
		Context && Context->GetScriptStruct()->IsChildOf(FAgGameplayEffectContext::StaticStruct())
			? static_cast<const FAgGameplayEffectContext*>(Context)
			: nullptr;
	const int32 HPDamage = AgContext ? FMath::Max(0, FMath::RoundToInt(AgContext->FixedHPDamage)) : 0;
	const int32 PPDamage = AgContext ? FMath::Max(0, FMath::RoundToInt(AgContext->FixedPPDamage)) : 0;

	// 사망 판정이 그로기 판정보다 먼저이도록 HP를 먼저 낮춥니다.
	Spec.AddDynamicAssetTag(AgGameplayTags::Effect_Damage_Result_Hit);
	AgEnvironmentDamageExecutionPrivate::AddOutput(OutExecutionOutput, UAgAttributeSet::GetHPAttribute(), -HPDamage);
	AgEnvironmentDamageExecutionPrivate::AddOutput(OutExecutionOutput, UAgAttributeSet::GetPPAttribute(), -PPDamage);
}
