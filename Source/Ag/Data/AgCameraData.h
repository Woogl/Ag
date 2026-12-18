// Copyright Woogle. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/AgJsonData.h"
#include "Templates/SubclassOf.h"
#include "AgCameraData.generated.h"

class UCameraShakeBase;

UENUM()
enum class EAgCameraSituation : uint8
{
	PlayerHit,
	PlayerHitHeavy,
	Parry,
	PerfectDodge,
	DodgeCounterHit,
	GuardCounterHit,
	BlinkRushHit,
	PlayerHurt,
	PlayerHurtHeavy,
	Guard,
	GuardPushback,
	ExecutionStab,
	ExecutionBlow,
	BossKill,
	Break,
	BreakFollowUpHit,
};

// 몽타주의 카메라 연출 노티파이에서도 고치므로 편집 가능하게 둡니다.
USTRUCT()
struct FAgFieldOfViewEffect
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere)
	float Offset = 0.f;

	UPROPERTY(EditAnywhere, meta = (ClampMin = "0"))
	float BlendInTime = 0.f;

	UPROPERTY(EditAnywhere, meta = (ClampMin = "0"))
	float HoldTime = 0.f;

	UPROPERTY(EditAnywhere, meta = (ClampMin = "0"))
	float BlendOutTime = 0.f;

	bool operator==(const FAgFieldOfViewEffect& Other) const
	{
		return Offset == Other.Offset && BlendInTime == Other.BlendInTime && HoldTime == Other.HoldTime && BlendOutTime == Other.BlendOutTime;
	}
};

// 몽타주의 대상 비추기 노티파이 상태에서 고치므로 편집 가능하게 둡니다.
USTRUCT()
struct FAgCameraLookAt
{
	GENERATED_BODY()

	/** 카메라를 대상의 락온 지점에서 이 거리까지 당깁니다. 이미 더 가까우면 당기지 않습니다. */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0"))
	float Distance = 400.f;

	UPROPERTY(EditAnywhere, meta = (ClampMin = "0"))
	float BlendInTime = 0.5f;

	UPROPERTY(EditAnywhere, meta = (ClampMin = "0"))
	float BlendOutTime = 0.6f;
};

USTRUCT()
struct FAgCameraReactionSettings
{
	GENERATED_BODY()

	UPROPERTY(Transient, VisibleAnywhere)
	TArray<TSubclassOf<UCameraShakeBase>> CameraShakes;

	UPROPERTY(Transient, VisibleAnywhere)
	FAgFieldOfViewEffect FieldOfView;

	UPROPERTY(Transient, VisibleAnywhere)
	bool bTurnToOpponent = false;

	/** 상대가 화면 가운데에서 좌우 이 각도 안에 들어올 때까지 돕니다. */
	UPROPERTY(Transient, VisibleAnywhere)
	float TurnAngle = 0.f;
};

USTRUCT()
struct FAgLockOnCameraSettings
{
	GENERATED_BODY()

	UPROPERTY(Transient, VisibleAnywhere)
	float PitchMin = 0.f;

	UPROPERTY(Transient, VisibleAnywhere)
	float PitchMax = 0.f;

	UPROPERTY(Transient, VisibleAnywhere)
	float LookDown = 0.f;

	UPROPERTY(Transient, VisibleAnywhere)
	float RotationSpeed = 0.f;

	UPROPERTY(Transient, VisibleAnywhere)
	float SmoothingTime = 0.f;
};

USTRUCT()
struct FAgExecutionCameraSettings
{
	GENERATED_BODY()

	UPROPERTY(Transient, VisibleAnywhere)
	float Yaw = 0.f;

	UPROPERTY(Transient, VisibleAnywhere)
	float Distance = 0.f;

	UPROPERTY(Transient, VisibleAnywhere)
	float CameraHeight = 0.f;

	UPROPERTY(Transient, VisibleAnywhere)
	float Height = 0.f;

	UPROPERTY(Transient, VisibleAnywhere)
	float FieldOfView = 0.f;

	UPROPERTY(Transient, VisibleAnywhere)
	float ZoomFieldOfView = 0.f;

	UPROPERTY(Transient, VisibleAnywhere)
	float ZoomDuration = 0.f;

	UPROPERTY(Transient, VisibleAnywhere)
	float ReturnTime = 0.f;

	UPROPERTY(Transient, VisibleAnywhere)
	float ProbeSize = 0.f;

	UPROPERTY(Transient, VisibleAnywhere)
	float AlphaInTime = 0.f;

	UPROPERTY(Transient, VisibleAnywhere)
	float AlphaOutTime = 0.f;
};

/** 카메라 셰이크 클래스를 가리키므로, 플레이어 캐릭터가 읽어 붙잡는 동안만 메모리에 있습니다. */
UCLASS()
class UAgCameraData : public UAgJsonData
{
	GENERATED_BODY()

public:
	virtual const TCHAR* GetFileName() const override
	{
		return TEXT("Camera.json");
	}

	UPROPERTY(Transient, VisibleAnywhere)
	FAgLockOnCameraSettings LockOn;

	UPROPERTY(Transient, VisibleAnywhere)
	TMap<EAgCameraSituation, FAgCameraReactionSettings> ReactionsBySituation;

	UPROPERTY(Transient, VisibleAnywhere)
	FAgFieldOfViewEffect SprintFieldOfView;

	UPROPERTY(Transient, VisibleAnywhere)
	FAgFieldOfViewEffect BreakRushFieldOfView;

	UPROPERTY(Transient, VisibleAnywhere)
	FAgExecutionCameraSettings Execution;
};
