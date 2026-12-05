# 보물상자 기술 설계 (Plan)

## 1. 영향 범위 및 아키텍처

보물상자는 성문·체크포인트와 같은 장치입니다. [상호작용](<../../Docs/Architecture/상호작용.md>) '새 상호작용을 더하는 방법'의 장치 경로를 그대로 따르므로 플레이어 쪽 코드(`UAgInteractionComponent`)와 안내 위젯은 고치지 않습니다.

| 대상 | 변경 |
| - | - |
| `AAgTreasureChest` (새, `Source/Ag/Interaction`) | `AActor` + `IAgInteractable`. `BP_TreasureChest`(새)의 부모 |
| `UAgSaveGame`, `UAgSaveSubsystem` | 던전 진행에 상자마다 남은 아이템을 더함 |
| `Content/StringTables/StringTable.csv` | `Interaction.OpenChest` = 상자 열기 / Open Chest |
| `Content/Interaction/BP_TreasureChest` (새) | 임시 외형, 범위, 안내 지점, 기본값 |

### 1.1 상자마다 다른 내용물 (1-spec 5절)

- 내용물은 레벨에 놓은 상자 인스턴스의 `Items`(아이템 ID → 수)에 적습니다. 상자는 그 레벨에만 있으므로, 적 스포너의 `EnemyClass`처럼 레벨 인스턴스가 값을 가집니다. 따로 JSON 파일, 상자 ID, 데이터 클래스를 두지 않습니다.
- 아이템 ID는 엔진 `GetKeyOptions` 메타로 `Items.json`의 ID 목록을 드롭다운으로 고릅니다.
- 값의 위치는 [데이터 로딩과 스키마](<../../Docs/Architecture/데이터 로딩과 스키마.md>) 'JSON 외부 데이터 위치'에 '적 배치'처럼 한 줄로 적습니다.

### 1.2 상자 하나하나의 구분과 남은 아이템 (1-spec 5절)

- 성문과 같이 **배치된 액터 이름**으로 구분하고, 던전 레벨 패키지 이름별 던전 진행(`FAgDungeonProgress`)에 둡니다.
- 저장하는 것은 상자마다 **남은 아이템과 수**입니다. 항목이 없으면 연 적 없는 상자, 항목이 있고 비어 있으면 다 가져간 상자, 비어 있지 않으면 아이템이 남은 상자입니다.
- 가져간 것이 아니라 남은 것을 저장하므로, 상자를 연 뒤 인스턴스의 내용물이 바뀌어도 바뀐 내용물을 주지 않습니다(세이브 로드 보강 2.6). 저장에 남은 아이템 가운데 `Items.json`에 없는 아이템은 상자가 버립니다.
- 사망 뒤 다시 시작은 레벨을 다시 여는 것이므로, 이 저장이 있어야 연 상자가 다시 닫히지 않습니다(체크포인트 보강 2.3). 슬롯을 불러오지 않은 진행에서도 저장 서브시스템이 지금 진행을 들고 있으므로 같은 코드로 동작합니다.
- 이 작업의 범위 밖(각 Spec의 작업에서 다룸): Stage Clear 때 연 상자를 지우지 않고 남기는 규칙, 상자와 얻은 아이템을 한 번에 쓰는 저장(세이브 로드 보강). 이 작업에서는 정본의 '던전 진행을 지움'을 그대로 따르므로 클리어 뒤 상자가 다시 닫힙니다. 지금은 보유 수 변경과 상자 상태가 파일에 따로 두 번 쓰입니다.

### 1.3 열기와 상태 표시

- 뚜껑은 `Lid`를 붙인 경첩 컴포넌트(`LidHinge`)를 회전합니다. 회전 경로가 하나뿐이라, 여는 동안에만 켜지는 액터 틱(`bStartWithTickEnabled = false`)에서 `OpenTime` 동안 `OpenRotation`까지 돌리고 끝나면 틱을 끕니다. 엔진 `UInterpToMovementComponent`는 위치만 움직이고, 타임라인 컴포넌트는 커브 에셋이 하나 더 필요해 쓰지 않습니다.
- 이미 연 상자는 `BeginPlay`에서 뚜껑을 끝 자세로 두고 여는 움직임을 재생하지 않습니다(성문의 `BeginPlay`와 같은 방식).
- 남은 아이템이 없으면 범위 도형의 충돌을 끕니다(상호작용 후보에서 빠짐, 안내 사라짐). 남은 아이템이 있으면 범위를 두고 `RemainingMark`(흰 구 임시 표시)를 보입니다.
- 아이템은 F를 누른 순간 더합니다. 뚜껑 움직임과 관계없습니다.

### 1.4 정본으로 옮길 문서 (1-spec 5절에 대한 답)

- 상자의 규칙은 [게임 플로우](<../../Docs/Design/System/게임 플로우.md>) '3. Dungeon'에 '보물상자' 절로 둡니다(체크포인트와 같은 자리). 상자는 던전에 놓는 장치이고, 상자의 다시 시작·휴식·저장 규칙이 같은 문서의 '던전을 시작하는 자리', '체크포인트', '저장'에 있기 때문입니다. [아이템 시스템](<../../Docs/Design/System/아이템 시스템.md>) '얻기'에는 예외 한 줄과 링크만 둡니다.
- 아키텍처는 [상호작용](<../../Docs/Architecture/상호작용.md>)의 클래스 표·다이어그램, [데이터 로딩과 스키마](<../../Docs/Architecture/데이터 로딩과 스키마.md>)의 'JSON 외부 데이터 위치', [캐릭터 기반 구조와 GAS](<../../Docs/Architecture/캐릭터 기반 구조와 GAS.md>)의 저장 관련 행입니다.

### 1.5 공통 규칙 확인

- 게임 로직은 C++, BP는 기본값과 컴포넌트만(그래프 없음). 문구는 문구 표. 외형과 시간·각도·범위는 BP 기본값(성문의 열리는 시간이 BP에 있는 것과 같음).
- 장비 아이템은 장비 아이템 Spec에서 `Items.json`의 한 카테고리로 더해지므로, 상자는 카테고리를 보지 않고 아이템 ID만 가리킵니다. 같은 장비를 두 번 얻을 때 넘는 몫이 남는 것도 `MaxCount` 1과 같은 규칙으로 처리됩니다.

## 2. GAS 및 데이터 설계

- GAS: 바뀌는 것 없음. 새 태그 없음. 상자 열기는 린의 모션이 없는 장치 상호작용이므로 어빌리티가 아닙니다.
- JSON: 바뀌는 것 없음.
- 저장: `FAgDungeonProgress::Chests` (`TMap<FName, FAgTreasureChestItems>`, 키는 액터 이름). 맵의 값으로 맵을 둘 수 없어 `FAgTreasureChestItems { TMap<FName, int32> Items; }`로 감쌉니다. 태그 붙은 속성이라 예전 저장 파일은 빈 맵으로 읽힙니다.

## 3. 인터페이스 & 함수 시그니처

```cpp
// Interaction/AgTreasureChest.h
UCLASS(Abstract) class AAgTreasureChest : public AActor, public IAgInteractable
{
public:
	AAgTreasureChest();
	virtual FText GetInteractionText() const override;
	virtual FVector GetInteractionLocation() const override;
	virtual void Interact(AAgPlayerCharacter& Player) override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

private:
	/** 남은 아이템에 맞춰 범위의 충돌과 남은 아이템 표시를 바꿉니다. */
	void UpdateState(const TMap<FName, int32>& Remaining);

	TArray<FString> GetItemIds() const;

	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Body;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> LidHinge;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Lid;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> RemainingMark;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> PromptPoint;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USphereComponent> InteractionRange;

	/** 상자에 든 아이템 ID와 수입니다. */
	UPROPERTY(EditInstanceOnly, meta = (GetKeyOptions = "GetItemIds")) TMap<FName, int32> Items;
	UPROPERTY(EditAnywhere) FText InteractionText;
	UPROPERTY(EditDefaultsOnly) FRotator OpenRotation;
	UPROPERTY(EditDefaultsOnly) float OpenTime = 1.0f;

	/** 뚜껑이 열리기 시작한 뒤 지난 시간입니다. */
	float OpenElapsed = 0.0f;
};

// Game/AgSaveSubsystem.h
/** 그 상자에 남은 아이템입니다. 연 적 없는 상자는 nullptr입니다. */
const TMap<FName, int32>* FindChestItems(const AActor& Chest) const;
void SetChestItems(const AActor& Chest, const TMap<FName, int32>& Remaining);
```

`Interact` 흐름:

1. 남은 아이템 = 저장에 있으면 그것, 없으면 인스턴스의 `Items`.
2. 아이템마다 `UAgInventoryComponent::AddItem`(최대 보유 수까지 더하고 더한 수를 돌려줌)을 부르고, 더한 만큼 빼며 0이 된 아이템은 지웁니다. 인벤토리는 `AAgPlayerController::GetInventory()`로 찾습니다.
3. `SetChestItems`로 저장합니다.
4. 처음 여는 것이면 틱을 켜 뚜껑을 엽니다.
5. `UpdateState`.

`Items`에 `Items.json`에 없는 아이템이 있으면 `BeginPlay`에서 오류 로그를 남기고 그 아이템은 주지 않습니다.

## 4. 검증

- 레벨 배치와 내용물은 기획자 몫이라 저장소 레벨에는 상자를 놓지 않습니다. 성문처럼 임시 사본의 테스트 창에서 상자를 스폰하고 `Items`를 넣어 확인합니다.
- 완료 조건 1~7을 시나리오로 확인합니다. 8(장비)은 장비 아이템 Spec의 장비 목록이 생긴 뒤 확인합니다.
- 더해서 확인: 연 상자가 사망 뒤 다시 시작(레벨 다시 열기)해도 열린 채인지, 휴식 뒤 그대로인지.
