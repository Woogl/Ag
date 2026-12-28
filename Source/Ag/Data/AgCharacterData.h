// Copyright Woogle. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Data/AgAbilityData.h"
#include "Math/Interval.h"
#include "AgCharacterData.generated.h"

// 그로기 중에는 한 단계 낮은 값으로 판정하므로, 값의 순서가 곧 강인도의 단계입니다.
UENUM()
enum class EAgToughness : uint8
{
	Small,
	Medium,
	Large,
};

UENUM()
enum class EAgTeam : uint8
{
	Player,
	Enemy,
	Neutral
};

UENUM()
enum class EAgWaitMovement : uint8
{
	Strafe,
	Stand
};

USTRUCT()
struct FAgAttributes
{
	GENERATED_BODY()

	UPROPERTY()
	float HP = 0.f;

	UPROPERTY()
	float MaxHP = 0.f;

	UPROPERTY()
	float MP = 0.f;

	UPROPERTY()
	float MaxMP = 0.f;

	UPROPERTY()
	float UP = 0.f;

	UPROPERTY()
	float MaxUP = 0.f;

	UPROPERTY()
	float PP = 0.f;

	UPROPERTY()
	float MaxPP = 0.f;

	UPROPERTY()
	float ATK = 0.f;

	UPROPERTY()
	float IMP = 0.f;

	UPROPERTY()
	float DEF = 0.f;

	UPROPERTY()
	float MOV = 0.f;
};

USTRUCT()
struct FAgEnemyAIData
{
	GENERATED_BODY()

	UPROPERTY()
	FFloatInterval PostPatternDelayTime = FFloatInterval(0.f, 0.f);

	/** 기다리는 동안 지키는 대상과의 거리(캡슐 중심 수평, cm)입니다. */
	UPROPERTY()
	FFloatInterval PreferredDistance = FFloatInterval(0.f, 0.f);

	/** 기다리는 동안 적정 거리 안에서의 움직임입니다. */
	UPROPERTY()
	EAgWaitMovement WaitMovement = EAgWaitMovement::Strafe;

	UPROPERTY()
	float SightDistance = 0.f;

	UPROPERTY()
	float SightAngle = 0.f;
};

UCLASS()
class UAgCharacterData : public UObject
{
	GENERATED_BODY()

public:
	static UAgCharacterData* Find(FName Id);

	static TArray<FName> GetIds();

	UPROPERTY(Transient, VisibleAnywhere, Category = "UI")
	FText DisplayName;

	UPROPERTY(Transient, VisibleAnywhere, Category = "Combat")
	EAgTeam Team = EAgTeam::Enemy;

	UPROPERTY(Transient, VisibleAnywhere, Category = "Combat")
	EAgToughness Toughness = EAgToughness::Medium;

	UPROPERTY(Transient, VisibleAnywhere, Category = "Attributes", meta = (ShowOnlyInnerProperties))
	FAgAttributes Attributes;

	UPROPERTY(Transient, VisibleAnywhere, Category = "Abilities", meta = (DataId = "Abilities"))
	TArray<FName> Abilities;

	UPROPERTY(Transient, VisibleAnywhere, Category = "Abilities", meta = (DataId = "Effects"))
	TArray<FName> Effects;

	UPROPERTY(Transient, VisibleAnywhere, Category = "AI", meta = (ShowOnlyInnerProperties))
	FAgEnemyAIData AI;

	UPROPERTY(Transient, VisibleAnywhere, Category = "Phase")
	TArray<float> PhaseTransitionHPRatios;
};

UCLASS()
class UAgCharacterSet : public UAgJsonData
{
	GENERATED_BODY()

public:
	virtual const TCHAR* GetFileName() const override
	{
		return TEXT("Characters.json");
	}

	virtual bool IsAlwaysLoaded() const override
	{
		return true;
	}

	virtual bool ReadJson(FAgJsonReader& Reader, FName Key) override;

	virtual void CopyJson(const UAgJsonData& Loaded) override;

	UPROPERTY(Transient, VisibleAnywhere, Category = "Characters")
	TMap<FName, TObjectPtr<UAgCharacterData>> Characters;
};
