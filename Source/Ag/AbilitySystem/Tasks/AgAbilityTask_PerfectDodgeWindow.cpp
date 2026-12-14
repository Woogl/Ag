// Copyright Woogle. All Rights Reserved.

#include "AbilitySystem/Tasks/AgAbilityTask_PerfectDodgeWindow.h"

#include "AbilitySystem/AgGameplayAbility.h"
#include "Components/BoxComponent.h"
#include "Core/AgCollision.h"
#include "Data/AgCombatRules.h"

UAbilityTask* FAgPerfectDodgeWindowParams::MakeTask(const FAgTaskContext& Context) const
{
	UAgAbilityTask_PerfectDodgeWindow* Task = UAbilityTask::NewAbilityTask<UAgAbilityTask_PerfectDodgeWindow>(&Context.Ability);
	Task->Params = *this;
	return Task;
}

void UAgAbilityTask_PerfectDodgeWindow::Activate()
{
	Super::Activate();
	if (IsFinished())
	{
		return;
	}
	AActor* Avatar = GetAvatarActor();
	Box = NewObject<UBoxComponent>(Avatar, NAME_None, RF_Transient);
	Box->SetBoxExtent(FVector(UAgCombatRules::Get().PerfectDodgeBoxSize * 0.5f), false);
	// 공격 판정이 몸을 찾는 채널에만 응답해, 근처를 지나간 공격도 이 상자에 닿습니다.
	Box->SetCollisionResponseToAllChannels(ECR_Ignore);
	Box->SetCollisionResponseToChannel(ECC_AgDamage, ECR_Overlap);
	Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Box->SetGenerateOverlapEvents(false);
	Box->SetCanEverAffectNavigation(false);
	Box->SetupAttachment(Avatar->GetRootComponent());
	Box->RegisterComponent();
}

void UAgAbilityTask_PerfectDodgeWindow::OnDestroy(bool bInOwnerFinished)
{
	if (Box)
	{
		Box->DestroyComponent();
		Box = nullptr;
	}
	Super::OnDestroy(bInOwnerFinished);
}
