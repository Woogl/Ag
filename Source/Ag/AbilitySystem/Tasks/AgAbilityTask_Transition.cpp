// Copyright Woogle. All Rights Reserved.

#include "AbilitySystem/Tasks/AgAbilityTask_Transition.h"

#include "AbilitySystem/AgGameplayAbility.h"
#include "AbilitySystem/Tasks/AgAbilityTask_PlayMontage.h"
#include "AbilitySystemComponent.h"
#include "Animation/AnimMontage.h"
#include "Engine/World.h"
#include "GameplayEffect.h"
#include "TimerManager.h"

UAbilityTask* FAgTransitionParams::MakeTask(const FAgTaskContext& Context) const
{
	UAgAbilityTask_Transition* Task = UAbilityTask::NewAbilityTask<UAgAbilityTask_Transition>(&Context.Ability);
	Task->Params = *this;
	Task->Playback = Context.Playback;
	return Task;
}

void UAgAbilityTask_Transition::Activate()
{
	UAbilitySystemComponent* ASC = AbilitySystemComponent.Get();
	if (ASC && Params.Event.IsValid())
	{
		EventHandle = ASC->GenericGameplayEventCallbacks.FindOrAdd(Params.Event).AddUObject(this, &ThisClass::HandleEvent);
		return;
	}
	if (ASC && Params.TagRemoved.IsValid())
	{
		// 같은 시각에 시작한 항목이 아직 태그를 붙이지 않았을 수 있어, 없으면 타이머 매니저의 다음 틱(이번 프레임일 수 있음)에 다시 봅니다.
		if (!WaitForTag())
		{
			EndingTimer = GetWorld()->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateUObject(this, &ThisClass::RecheckTag));
		}
		return;
	}
	TryTransition();
}

void UAgAbilityTask_Transition::OnDestroy(bool bInOwnerFinished)
{
	if (UAbilitySystemComponent* ASC = AbilitySystemComponent.Get())
	{
		if (EventHandle.IsValid())
		{
			ASC->GenericGameplayEventCallbacks.FindOrAdd(Params.Event).Remove(EventHandle);
		}
		if (TagHandle.IsValid())
		{
			ASC->RegisterGameplayTagEvent(Params.TagRemoved, EGameplayTagEventType::NewOrRemoved).Remove(TagHandle);
		}
	}
	if (const UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(EndingTimer);
	}
	Super::OnDestroy(bInOwnerFinished);
}

TOptional<float> UAgAbilityTask_Transition::FindTagEndingDelay(const UAbilitySystemComponent& ASC) const
{
	const FGameplayEffectQuery Query = FGameplayEffectQuery::MakeQuery_MatchAnyOwningTags(FGameplayTagContainer(Params.TagRemoved));
	const TArray<float> Times = ASC.GetActiveEffectsTimeRemaining(Query);
	if (Times.IsEmpty() || Times.ContainsByPredicate([](float Time)
	{ return Time < 0.f; }))
	{
		return {};
	}
	const FAnimMontageInstance* Instance = Playback.IsValid() ? Playback->GetMontageInstance() : nullptr;
	const UAnimMontage* Montage = Instance ? Instance->Montage.Get() : nullptr;
	const int32 SectionIndex = Montage ? Montage->GetSectionIndex(Params.ToSection) : INDEX_NONE;
	// 섹션 길이는 몽타주 시간이라, 재생 배율(Rate Scale × 재생 속도)로 나눠 효과의 지속 시간과 같은 월드 시간으로
	// 맞춥니다.
	const float SectionLength = SectionIndex == INDEX_NONE ? 0.f : Montage->GetSectionLength(SectionIndex);
	const float PlayRate = Montage ? FMath::Abs(Montage->RateScale * Instance->GetPlayRate()) : 1.f;
	return FMath::Max(Times) - (PlayRate > UE_SMALL_NUMBER ? SectionLength / PlayRate : SectionLength);
}

bool UAgAbilityTask_Transition::WaitForTag()
{
	UAbilitySystemComponent* ASC = AbilitySystemComponent.Get();
	if (!ASC || !ASC->HasMatchingGameplayTag(Params.TagRemoved))
	{
		return false;
	}
	TagHandle = ASC->RegisterGameplayTagEvent(Params.TagRemoved, EGameplayTagEventType::NewOrRemoved).AddUObject(this, &ThisClass::HandleTagChanged);
	const TOptional<float> Delay = Params.bSectionEndsWithTag ? FindTagEndingDelay(*ASC) : NullOpt;
	if (Delay)
	{
		if (*Delay <= 0.f)
		{
			TryTransition();
		}
		else
		{
			// 효과의 지속 시간은 월드 시간이므로 월드 타이머로 기다립니다.
			GetWorld()->GetTimerManager().SetTimer(EndingTimer, FTimerDelegate::CreateUObject(this, &ThisClass::HandleEndingTimer), *Delay, false);
		}
	}
	return true;
}

void UAgAbilityTask_Transition::RecheckTag()
{
	if (!IsFinished() && !WaitForTag())
	{
		TryTransition();
	}
}

void UAgAbilityTask_Transition::HandleEndingTimer()
{
	const UAbilitySystemComponent* ASC = AbilitySystemComponent.Get();
	const TOptional<float> Delay = ASC ? FindTagEndingDelay(*ASC) : NullOpt;
	if (Delay && *Delay > 0.f)
	{
		// 기절 리셋처럼 기다리는 동안 같은 태그 효과가 새로 걸려 종료 시각이 미뤄졌으면 남은 시간만큼 다시 기다립니다.
		GetWorld()->GetTimerManager().SetTimer(EndingTimer, FTimerDelegate::CreateUObject(this, &ThisClass::HandleEndingTimer), *Delay, false);
		return;
	}
	TryTransition();
}

void UAgAbilityTask_Transition::TryTransition()
{
	if (IsFinished() ||
		(Params.bCommitAbility && !Ability->CommitAbility(Ability->GetCurrentAbilitySpecHandle(), Ability->GetCurrentActorInfo(), Ability->GetCurrentActivationInfo())))
	{
		return;
	}
	if (Playback.IsValid())
	{
		if (Params.BlendTime)
		{
			Playback->ReplaySection(Params.ToSection, *Params.BlendTime);
		}
		else
		{
			Playback->JumpToSection(Params.ToSection);
		}
	}
	EndTask();
}

void UAgAbilityTask_Transition::HandleEvent(const FGameplayEventData* Payload)
{
	// 적중 이벤트는 주인의 모든 공격(앞 행동이 쏜 투사체 포함)에 오므로, 피해의 효과 컨텍스트를 실은 이벤트는 이 행동의 공격일 때만
	// 넘어갑니다. 입력·착지처럼 컨텍스트가 없는 이벤트는 그대로 넘어갑니다.
	const UGameplayAbility* Source = Payload ? Payload->ContextHandle.GetAbilityInstance_NotReplicated() : nullptr;
	if (!Source || Source == Ability)
	{
		TryTransition();
	}
}

void UAgAbilityTask_Transition::HandleTagChanged(const FGameplayTag Tag, int32 NewCount)
{
	if (NewCount == 0)
	{
		TryTransition();
	}
}
