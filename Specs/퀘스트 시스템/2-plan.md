# 퀘스트 시스템 기술 설계 (Plan)

## 1. 영향 범위 및 아키텍처

퀘스트의 정의는 `DesignData/Quests.json`에, 상태(대기·진행 중·완료)와 진행은 월드 서브시스템 `UAgQuestSubsystem`에 둡니다. 레벨의 장치와 잠금 문은 퀘스트 ID로, 적 스포너는 웨이브 ID로 연결합니다. 장치는 자기 장치 ID도 가집니다.

| 대상 | 변경 |
| - | - |
| `UAgQuestSubsystem` (새, `Source/Ag/Game`) | `UWorldSubsystem`. 퀘스트의 상태, 시작, 완료, 되돌리기 |
| `UAgQuestSet`, `FAgQuestData` (새, `Source/Ag/Data`) | `Quests.json`의 값. `UAgItemSet`과 같은 방식으로 읽음 |
| `AAgWaveDevice` (새, `Source/Ag/Interaction`) | Spec의 '웨이브 장치'. `AActor` + `IAgInteractable`, `BP_WaveDevice`(새)의 부모 |
| `AAgEnemySpawner` | 웨이브 ID(`WaveId`). 지정하면 레벨을 열 때 에셋만 읽고, 그 웨이브가 시작할 때 생성 |
| `AAgEnemyCharacter`, `AAgEnemyAIController` | 웨이브의 적은 항상 플레이어를 인식한 것으로 봄 |
| `AAgLockDoor` | 이미 있는 `QuestId`와 `UnlockQuestCondition`을 쓰되 저장을 뺌(1.6). ID를 목록에서 고르게 하고 맵 검사를 더함 |
| `AAgGameMode` | 적을 되돌릴 때 퀘스트도 되돌림 |
| 문구 표, 게임플레이 태그, 큐 에셋 | `Interaction.StartWave` = 전투 시작 / Start Battle, `GameplayCue.EnemyAppear` |

저장 서브시스템은 고치지 않습니다. 완료 퀘스트를 ID로 저장하는 함수가 이미 있습니다.

### 1.1 조건·액션·결과의 구성

`Quests.json`은 퀘스트마다 `Conditions`, `Actions`, `Results`를 배열로 적고, 원소마다 `Type`으로 종류를 고릅니다. 레벨에 있는 대상은 그 액터가 ID를 가리키며, JSON에는 레벨 액터의 이름을 적지 않습니다.

| 항목 | `Type` | JSON에 적는 값 | 레벨에서 잇는 곳 |
| - | - | - | - |
| 조건: 장치 작동 | `DeviceActivated` | `Device`: 장치 ID | 웨이브 장치의 `DeviceId` |
| 조건: 퀘스트 완료 | `QuestCompleted` | `Quest`: 대상 퀘스트 ID | — |
| 액션: 웨이브 | `Wave` | `Wave`: 웨이브 ID | 적 스포너의 `WaveId` |
| 액션: 저장 | `Save` | — | — |
| 결과: 잠금 풀기 | `UnlockDoor` | — | 문의 퀘스트 조건 `QuestId` |

- 한 퀘스트가 웨이브를 여러 번 진행할 수 있으므로, 적은 퀘스트가 아니라 웨이브에 잇습니다.
- 웨이브 장치의 `Quests`에는 그 장치로 진행하는 퀘스트를 모두 적습니다. 장치를 쓸 수 있는지 정하는 데 씁니다(1.7).
- 퀘스트 ID, 웨이브 ID, 장치 ID는 모든 레벨을 통틀어 겹치지 않게 레벨 이름을 앞에 붙입니다(예: `AmusementPark_Circus`, `AmusementPark_Circus_Wave1`).
- 레벨 인스턴스에서는 ID를 손으로 적지 않고 `Quests.json`의 목록에서 고릅니다.

### 1.2 진행과 종류를 더하는 자리

서브시스템의 공통 흐름(상태 바꾸기, 알림, 되돌리기)은 종류를 모르며, 종류마다 다른 일은 아래 세 함수에만 둡니다.

| 단계 | 공통 흐름 | 종류마다 다른 일 | 새 종류를 더할 때 |
| - | - | - | - |
| 조건 (모두 만족) | `SatisfyCondition`이 만족한 조건을 기억하고, 남은 조건이 없으면 퀘스트를 시작합니다. | 조건이 만족된 쪽이 알립니다. 장치는 상호작용할 때, `QuestCompleted`는 서브시스템이 퀘스트를 완료할 때 알립니다. | 열거형 값, 만족하는 순간의 `SatisfyCondition` 호출 |
| 액션 (순서대로) | `StartNextAction`이 다음 액션을 시작하고, 남은 액션이 없으면 `CompleteQuest`를 부릅니다. 액션이 끝날 때마다 다시 부릅니다. | `StartAction`. `Wave`는 `WaveId`가 같은 스포너의 적을 모두 생성하고, 전투 서브시스템의 `OnGroupDefeated`가 오면 끝납니다. `Save`는 저장 서브시스템의 `AddCompletedQuest`를 부르고 바로 끝납니다. | 열거형 값, `StartAction`의 분기, 끝나는 순간의 `StartNextAction` 호출 |
| 결과 (모두 적용) | `CompleteQuest`가 결과를 적힌 순서로 모두 적용하고 완료로 바꾼 뒤, 이 퀘스트를 기다리는 `QuestCompleted` 조건을 만족시킵니다. | `ApplyResult`. `UnlockDoor`는 `QuestId`가 같은 문을 풉니다. | 열거형 값, `ApplyResult`의 분기 |

- 액션을 동시에 시작하면 `Save`가 웨이브가 끝나기 전에 완료를 저장하므로, 적힌 순서대로 하나씩 진행합니다.
- 종류에 값이 더 필요하면 그 구조체(`FAgQuestCondition`·`FAgQuestAction`·`FAgQuestResult`)에 필드를 더합니다. JSON 리더는 고치지 않습니다.
- 종류마다 클래스를 두지 않고 열거형으로 나눕니다. 지금은 종류가 모두 다섯 개이고 하는 일이 짧아, 한 파일에서 전체 흐름이 보이는 쪽이 따라가기 쉽습니다. 잠금 문의 조건도 같은 방식입니다.
- 지금 만드는 종류는 Spec에 있는 것뿐입니다.
- 다음 액션과 다음 퀘스트는 앞의 것이 끝나는 같은 호출 안에서 시작합니다.
- 조건을 만족하거나 상태가 바뀔 때마다 `OnQuestChanged`를 알려 장치가 모습을 바꿉니다. 틱은 쓰지 않습니다.
- `WaveId`가 같은 적이 하나도 생성되지 않으면 오류 로그를 남기고 진행 중에 머뭅니다. 싸우지 않았는데 문이 열리는 것보다 원인을 찾기 쉽습니다.

### 1.3 웨이브의 적

- 스포너의 `WaveId`는 하나라 한 적은 웨이브 하나에만 속합니다. 여러 스포너를 함께 선택해 한 번에 지정할 수 있습니다.
- 웨이브의 적은 웨이브 ID를 그룹 이름으로 씁니다. 가두는 문의 그룹 전투 조건에는 웨이브마다 이 ID를 적습니다. `WaveId`를 지정한 스포너의 `GroupId`와 `bRespawnOnRest`는 쓰지 않으며 편집 창에서 숨깁니다.
- 웨이브 스포너도 레벨을 열 때 에셋을 읽고 로딩 화면이 이를 기다립니다. 그래서 웨이브가 시작되면 모든 적이 같은 프레임에 나타납니다. 시작 전에는 적 액터가 없어 보이거나 막는 것이 없습니다.
- 웨이브의 적은 `IsTargetNoticed`가 항상 참입니다. 엔진 StateTree는 빙의할 때 바로 시작하므로 나타나는 순간 전투에 들어가고, 비전투로 돌아가는 조건은 성립하지 않습니다. StateTree 에셋은 고치지 않습니다.
- 플레이어가 50m(`EnemyLockOn`의 `Range`)보다 멀리 있을 때 나타난 적은 전투 상태로 서 있다가, 플레이어가 그 안에 들어오면 다가갑니다.

### 1.4 겹친 캐릭터 밀어내기

웨이브의 적을 모두 생성한 뒤, 그 적과 겹친 다른 캐릭터를 엔진 `TeleportTo`로 제자리에 다시 놓습니다. 엔진이 겹치지 않는 가까운 자리를 찾아 옮기며, 피해와 피격 반응은 없습니다. 벽 옆이나 적 여럿 사이에서 자리를 찾지 못하는지는 테스트로 확인합니다.

### 1.5 웨이브 사이에 닫혀 있는 문

`OnGroupDefeated`는 서브시스템과 가두는 문에 함께 갑니다. 다음 웨이브는 같은 호출 안에서 전투에 들어가고(1.2), 문은 열림을 프레임 끝에 확정합니다. 그래서 알림을 받는 순서와 관계없이 문이 열리지 않습니다. 문의 이 동작은 이미 구현되어 있습니다.

### 1.6 되돌리기와 저장

- 서브시스템은 `OnWorldBeginPlay`에서 저장된 완료를 읽습니다. 엔진이 액터의 `BeginPlay`보다 먼저 부르므로 장치가 처음부터 맞는 상태로 시작합니다.
- 완료 저장은 `Save` 액션만 합니다. 지금 문의 `UnlockQuestCondition`에 있는 저장은 빼고, 이 함수는 문의 조건만 풉니다. 새 결과를 더해도 저장은 `Save`를 쓰는지로만 정해집니다.
- `RespawnEnemies`는 저장된 완료를 뺀 퀘스트의 상태, 만족한 조건, 진행하던 액션을 처음으로 돌린 뒤 적을 지우고, 웨이브가 아닌 스포너만 다시 생성합니다. 적을 지울 때는 `OnGroupDefeated`가 오지 않습니다. 사망 뒤 다시 시작은 레벨을 새로 여는 것이라 서브시스템도 새로 만들어집니다.
- Stage Clear나 Game Over가 정해진 뒤에는 퀘스트를 진행하지 않습니다. 이미 지운 던전 진행에 완료가 다시 남거나, 플레이어가 죽은 뒤 쓰러진 적으로 웨이브가 끝나 저장되는 것을 막습니다.

### 1.7 웨이브 장치

Spec대로 플레이어가 '전투 시작'으로 상호작용하는 장치입니다. 성문·보물상자와 같은 상호작용 장치라 레벨에 놓는 액터입니다. 지정한 퀘스트가 모두 대기이고 이 장치의 `DeviceActivated` 조건 가운데 만족하지 않은 것이 있으면(`CanActivateDevice`) 범위의 충돌을 켜고, 아니면 끄고 작동한 모습(`ActivatedMark`)을 보입니다.

### 1.8 월드 파티션

웨이브 장치는 항상 로드합니다(`bIsSpatiallyLoaded = false`). 웨이브 스포너와 퀘스트 조건을 쓰는 문도 항상 로드해야 합니다. 스트리밍으로 내려가면 스포너가 자기 적을 지우고, 문은 결과를 받지 못합니다. 설정이 다르면 맵 검사가 경고합니다.

### 1.9 배치 검사

- `Quests.json`을 읽을 때: 조건이나 액션이 비었음, `DeviceActivated`에 장치 ID가 없음, `QuestCompleted`에 대상이 없거나 없는 ID를 가리킴, `Wave`에 웨이브 ID가 없거나 다른 웨이브와 겹침, 저장과 잠금 풀기의 자리(4절)
- 맵 검사의 장치: 지정한 퀘스트가 없음, `DeviceId`가 비었거나 다른 장치와 겹침, 이 장치를 조건으로 둔 퀘스트가 없거나 목록에 빠짐, 지정한 퀘스트에 이어지는 퀘스트가 목록에 빠짐, 지정한 퀘스트의 웨이브에 스포너가 없음, `UnlockDoor` 퀘스트를 조건으로 둔 문이 없음
- 맵 검사의 스포너와 문: `Quests.json`에 없는 ID, 항상 로드하지 않음(1.8)
- 맵 검사의 문: 조건으로 둔 퀘스트의 결과에 `UnlockDoor`가 없음

## 2. GAS 및 데이터 설계

`Quests.json`은 웨이브 3개와 나가는 문 하나일 때 다음과 같습니다.

```json
{
  "AmusementPark_Circus": {
    "Conditions": [
      {"Type": "DeviceActivated", "Device": "AmusementPark_Circus_Device"}
    ],
    "Actions": [
      {"Type": "Wave", "Wave": "AmusementPark_Circus_Wave1"},
      {"Type": "Wave", "Wave": "AmusementPark_Circus_Wave2"},
      {"Type": "Wave", "Wave": "AmusementPark_Circus_Wave3"},
      {"Type": "Save"}
    ],
    "Results": [
      {"Type": "UnlockDoor"}
    ]
  }
}
```

두 퀘스트를 모두 끝내야 시작하는 퀘스트의 조건은 다음과 같습니다.

```json
"Conditions": [
  {"Type": "QuestCompleted", "Quest": "AmusementPark_Circus_Left"},
  {"Type": "QuestCompleted", "Quest": "AmusementPark_Circus_Right"}
]
```

- `Type`은 모든 원소에 적고, 결과가 없으면 `Results`를 생략합니다.
- 실제 퀘스트는 기획자가 레벨에 배치할 때 더합니다. 이 작업에서는 빈 파일로 두고, 테스트용 퀘스트는 저장소에 남기지 않습니다.
- 태그: `GameplayCue.EnemyAppear`. 어빌리티와 효과는 바뀌지 않습니다.
- 등장 연출: 스포너가 웨이브의 적을 생성한 직후 그 적의 ASC로 큐를 실행합니다. 큐 에셋 `GC_EnemyAppear`는 기존 `NS_Teleport`를 쓰는 대역입니다. 최종 외형은 아트 작업에서 정합니다.
- 저장: `FAgDungeonProgress::CompletedQuests`를 그대로 씁니다.
- 에셋: `Content/Interaction/BP_WaveDevice`는 기존 메시로 만든 임시 외형입니다. 안내 지점은 바닥에서 1.2m, 범위는 반지름 2m 구입니다.

## 3. 인터페이스 & 함수 시그니처

```cpp
// Data/AgQuestData.h
enum class EAgQuestConditionType : uint8 { DeviceActivated, QuestCompleted };
enum class EAgQuestActionType : uint8 { Wave, Save };
enum class EAgQuestResultType : uint8 { UnlockDoor };

USTRUCT() struct FAgQuestCondition
{
	UPROPERTY() EAgQuestConditionType Type = EAgQuestConditionType::DeviceActivated;

	/** DeviceActivated의 대상인 웨이브 장치의 DeviceId입니다. */
	UPROPERTY() FName Device;

	/** QuestCompleted의 대상입니다. */
	UPROPERTY(meta = (DataId = "Quests")) FName Quest;
};

USTRUCT() struct FAgQuestAction
{
	UPROPERTY() EAgQuestActionType Type = EAgQuestActionType::Wave;

	/** Wave의 웨이브 ID이자, 그 웨이브 적들의 그룹 이름입니다. */
	UPROPERTY() FName Wave;
};

USTRUCT() struct FAgQuestResult
{
	UPROPERTY() EAgQuestResultType Type = EAgQuestResultType::UnlockDoor;
};

USTRUCT() struct FAgQuestData
{
	UPROPERTY() TArray<FAgQuestCondition> Conditions;
	UPROPERTY() TArray<FAgQuestAction> Actions;
	UPROPERTY() TArray<FAgQuestResult> Results;
};

UCLASS() class UAgQuestSet : public UAgJsonData
{
public:
	static const FAgQuestData* FindQuest(FName Id);
	static const TMap<FName, FAgQuestData>& GetQuests();
};

// Game/AgQuestSubsystem.h
enum class EAgQuestState : uint8 { Waiting, InProgress, Completed };

struct FAgQuestProgress
{
	EAgQuestState State = EAgQuestState::Waiting;

	/** 만족한 조건의 Conditions 번호입니다. */
	TSet<int32> SatisfiedConditions;

	/** 진행 중인 액션의 Actions 번호입니다. */
	int32 ActionIndex = INDEX_NONE;
};

UCLASS() class UAgQuestSubsystem : public UWorldSubsystem
{
public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

	EAgQuestState GetState(FName QuestId) const;

	/** 장치에 지정한 퀘스트가 모두 대기이고, 이 장치의 작동 조건 가운데 만족하지 않은 것이 있습니다. */
	bool CanActivateDevice(FName DeviceId, TConstArrayView<FName> QuestIds) const;

	/** 이 장치를 대상으로 하는 장치 작동 조건을 모두 만족시킵니다. */
	void ActivateDevice(FName DeviceId);

	/** 저장된 완료를 뺀 모든 퀘스트를 대기로 돌립니다. 웨이브의 적은 게임 모드가 지웁니다. */
	void ResetOnRest();

	FSimpleMulticastDelegate OnQuestChanged;

private:
	void SatisfyCondition(FName QuestId, int32 ConditionIndex);
	void StartNextAction(FName QuestId);
	void CompleteQuest(FName QuestId);
	void StartAction(FName QuestId, const FAgQuestAction& Action);
	void ApplyResult(FName QuestId, const FAgQuestResult& Result);
	void HandleGroupDefeated(FName GroupId);

	/** 항목이 없으면 만족한 조건이 없는 대기입니다. */
	TMap<FName, FAgQuestProgress> Progresses;
};

// Interaction/AgWaveDevice.h
UCLASS(Abstract) class AAgWaveDevice : public AActor, public IAgInteractable
{
private:
	void UpdateState();

	UPROPERTY(EditInstanceOnly) FName DeviceId;
	UPROPERTY(EditInstanceOnly) TArray<FName> Quests;
	UPROPERTY(EditAnywhere) FText InteractionText;
	// 컴포넌트: Mesh, ActivatedMark, PromptPoint, InteractionRange
};

// Game/AgEnemySpawner.h
FName GetWaveId() const;
UPROPERTY(EditInstanceOnly) FName WaveId;

// Character/AgEnemyCharacter.h
void SetPlacement(AAgPatrolRoute* InPatrolRoute, FName InGroupId, bool bInAlwaysNoticesTarget);
```

## 4. 저장과 잠금 풀기의 자리

저장은 퀘스트의 마지막 액션으로만 둡니다. 뒤에 액션이 남아 있으면 그 액션을 끝내지 않아도 다시 시작할 때 완료된 퀘스트가 됩니다.

저장 액션이 있는 퀘스트(저장 퀘스트) 뒤에 퀘스트를 더 이으면, 뒤 퀘스트 도중에 사망했을 때 다시 시작할 방법이 없습니다. 저장된 퀘스트는 완료된 채라 완료되는 순간이 다시 오지 않고, 장치도 쓸 수 없기 때문입니다. 그래서 저장은 이어진 퀘스트의 마지막에만 둡니다.

잠금 풀기는 저장 퀘스트에만 둡니다. 저장하지 않는 퀘스트가 문을 풀면 휴식할 때 퀘스트는 대기로 돌아가는데 문은 열려 있고, 다시 시작하면 문이 다시 잠깁니다.

세 규칙은 `1-spec.md`에 적었고, 어기면 `Quests.json`을 읽을 때 오류로 알립니다.

## 5. 정본으로 옮길 문서

1-spec의 '함께 바뀌는 문서'에 더해 아래 아키텍처 문서를 고칩니다.

- [데이터 로딩과 스키마](<../../Docs/Architecture/데이터 로딩과 스키마.md>): `Quests.json`의 형식과 클래스, 'JSON 외부 데이터 위치'의 퀘스트 연결
- [캐릭터 기반 구조와 GAS](<../../Docs/Architecture/캐릭터 기반 구조와 GAS.md>): 퀘스트 서브시스템, 적 스포너, 게임 모드
- [상호작용](<../../Docs/Architecture/상호작용.md>): 웨이브 장치의 클래스 행과 다이어그램
