// Copyright Woogle. All Rights Reserved.

#include "AbilitySystem/AgAttributeSet.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "Character/AgCharacterBase.h"
#include "Core/AgGameplayTags.h"
#include "GameplayEffectExtension.h"

namespace AgAttributeSetPrivate
{
	/** 받는 쪽이 Instigator를 밀려나는 기준으로 쓰므로 공격자 대신 EffectCauser(공격자 또는 투사체)를 넘깁니다. */
	void SendJudgmentEvent(AActor* Character, const FGameplayTag& EventTag, const FGameplayEffectSpec& Spec)
	{
		FGameplayEventData Payload;
		Payload.EventTag = EventTag;
		Payload.Target = Character;
		Payload.Instigator = Spec.GetContext().GetEffectCauser();
		Payload.ContextHandle = Spec.GetContext();
		UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(Character, EventTag, Payload);
	}
}

void UAgAttributeSet::PreAttributeBaseChange(const FGameplayAttribute& Attribute, float& NewValue) const
{
	Super::PreAttributeBaseChange(Attribute, NewValue);

	// 즉시·주기 효과(대미지, 비용, 리젠)는 기본값을 바꿉니다. 최대값에서도 리젠이 더해져 기본값이 최대값을 넘으면
	// 넘친 만큼 다음 감소가 묻히므로 범위로 자릅니다.
	ClampToRange(Attribute, NewValue);

	// PP를 줄이는 효과마다 조건을 두지 않도록, PP를 잃을 수 없는 캐릭터의 감소는 여기서 막습니다.
	if (Attribute == GetPPAttribute() && NewValue < PP.GetBaseValue() && !CastChecked<AAgCharacterBase>(GetOwningActor())->CanLosePP())
	{
		NewValue = PP.GetBaseValue();
	}
}

void UAgAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);

	ClampToRange(Attribute, NewValue);
}

void UAgAttributeSet::PostAttributeChange(const FGameplayAttribute& Attribute, float OldValue, float NewValue)
{
	Super::PostAttributeChange(Attribute, OldValue, NewValue);

	FGameplayAttribute Current;
	if (Attribute == GetMaxHPAttribute())
	{
		Current = GetHPAttribute();
	}
	else if (Attribute == GetMaxMPAttribute())
	{
		Current = GetMPAttribute();
	}
	else if (Attribute == GetMaxUPAttribute())
	{
		Current = GetUPAttribute();
	}
	else if (Attribute == GetMaxPPAttribute())
	{
		Current = GetPPAttribute();
	}
	UAbilitySystemComponent* ASC = GetOwningAbilitySystemComponent();
	if (Current.IsValid() && NewValue < OldValue && ASC->GetNumericAttributeBase(Current) > NewValue)
	{
		ASC->SetNumericAttributeBase(Current, NewValue);
	}
}

void UAgAttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	// PP 감소를 막아도 실행 뒤 콜백은 불리므로, 그로기는 PP를 잃을 수 있을 때만 판정합니다.
	const AAgCharacterBase* Character = CastChecked<AAgCharacterBase>(GetOwningActor());
	if (Data.EvaluatedData.Attribute == GetHPAttribute() && GetHP() <= 0.f)
	{
		AgAttributeSetPrivate::SendJudgmentEvent(GetOwningActor(), AgGameplayTags::Event_Death, Data.EffectSpec);
	}
	else if (Data.EvaluatedData.Attribute == GetPPAttribute() && GetPP() <= 0.f && Character->CanLosePP())
	{
		AgAttributeSetPrivate::SendJudgmentEvent(GetOwningActor(), AgGameplayTags::Event_Groggy, Data.EffectSpec);
	}
}

void UAgAttributeSet::ClampToRange(const FGameplayAttribute& Attribute, float& Value) const
{
	if (Attribute == GetHPAttribute())
	{
		Value = FMath::Clamp(Value, 0.f, GetMaxHP());
	}
	else if (Attribute == GetMPAttribute())
	{
		Value = FMath::Clamp(Value, 0.f, GetMaxMP());
	}
	else if (Attribute == GetUPAttribute())
	{
		Value = FMath::Clamp(Value, 0.f, GetMaxUP());
	}
	else if (Attribute == GetPPAttribute())
	{
		Value = FMath::Clamp(Value, 0.f, GetMaxPP());
	}
	else
	{
		Value = FMath::Max(Value, 0.f);
	}
}
