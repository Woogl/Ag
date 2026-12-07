# 장비 아이템 기술 설계 (Plan)

## 1. 영향 범위 및 아키텍처

장비는 보유 수와 같은 플레이어의 것이므로, 착용 상태도 플레이어 컨트롤러의 `UAgInventoryComponent`가 맡습니다([캐릭터 기반 구조와 GAS](<../../Docs/Architecture/캐릭터 기반 구조와 GAS.md>) '아이템'). 착용 효과는 장신구마다 JSON 효과 하나(무한 지속, 배율 모디파이어)이고, 인벤토리가 폰의 ASC에 걸고 지웁니다. 새 클래스는 없습니다.

| 대상 | 변경 |
| - | - |
| `EAgItemCategory` | `Equipment` 추가 |
| `FAgItemData` | `Effect`(착용 효과 ID) 추가. 장비 아이템에만 적습니다. |
| `UAgInventoryComponent` | 슬롯별 착용 아이템(`Equipped`, 길이 = 슬롯 수)과 걸린 효과 핸들. 착용·해제, 폰에 효과 걸기 |
| `AAgPlayerCharacter` | `BeginPlay`에서 컨트롤러의 인벤토리에 착용 효과를 걸게 하고, 그 뒤 HP를 MaxHP로 채움(아래 '결정 필요' 1) |
| `UAgAttributeSet` | 최대값(MaxHP·MaxMP·MaxUP·MaxPP)이 줄어 현재 값이 넘으면 현재 값의 기본값을 새 최대값으로 자름 (`PostAttributeChange`) |
| `UAgSaveGame`·`UAgSaveSubsystem` | 슬롯별 착용 아이템 저장, 읽기·쓰기 함수 |
| `UAgCheatManager` | `AgEquipItem <Id> <Slot>`, `AgUnequipItem <Slot>` (장비 탭이 생기기 전 확인용이자 이후 테스트용) |
| `Items.json`·`Effects.json`·문구 표 | 장신구 2종, 착용 효과 2개, 이름·설명·카테고리 이름 |

### 레벨을 열 때의 순서

레벨 시작에서 플레이어는 `BeginPlay`보다 먼저 빙의하고, `BeginPlay`의 `InitializeAttributes`가 스탯 기본값을 넣습니다([캐릭터 기반 구조와 GAS](<../../Docs/Architecture/캐릭터 기반 구조와 GAS.md>) '레벨 시작에서 BeginPlay까지'). 그래서 착용 효과는 빙의 때가 아니라 `AAgPlayerCharacter::BeginPlay`가 `Super::BeginPlay()`(스탯, 어빌리티, 시작 효과) 뒤에 인벤토리의 `ApplyEquipment`를 불러 겁니다. 효과를 건 뒤 HP를 MaxHP로 채웁니다.

- 배율은 엔진 `MultiplyCompound`(기존 `Multiplier` 그대로)라 기본값과 상관없이 곱해지고, 해제하면 증가분만 사라집니다.
- 대미지 실행은 공격자의 ATK를 읽으므로, 공격 대미지·PP 감소량·패리 대미지가 모두 따라 오릅니다(코드 변경 없음).
- 최대 체력이 오를 때 현재 체력은 엔진 기본 동작대로 그대로입니다. 줄어들 때는 위 `UAgAttributeSet` 변경으로 잘립니다. 지금은 현재 값 범위를 기본값이 바뀔 때만 잘라, 최대값이 줄면 HP의 기본값이 최대값보다 큰 채로 남습니다.

### 착용 규칙 (인벤토리)

- `Equip(Item, Slot)`: 슬롯 번호가 범위 안이고, 장비 아이템이고, 1개 이상 가졌고, 다른 슬롯에 끼우지 않았을 때만 끼웁니다. 그 슬롯에 다른 장신구가 있으면 바꿉니다(교체). 성공하면 true.
- `Unequip(Slot)`: 그 슬롯을 비웁니다.
- 보유 수가 0이 되면(치트 `AgRemoveItem`) 그 장신구를 해제합니다.
- 착용 상태가 바뀔 때마다 효과를 걸거나 지우고 저장 서브시스템에 넘기며, `OnItemsChanged`를 알립니다(Inventory 탭과 이후 장비 탭이 다시 그림).
- 슬롯 수 2는 `UAgInventoryComponent::EquipmentSlotCount` 상수입니다. 저장 슬롯 수(`UAgSaveSubsystem::SlotCount`)처럼 화면 배치와 같이 정해지는 값이라 JSON에 두지 않습니다.
- 전투 중 착용 금지는 장비 탭 Spec의 화면 규칙이라 이번에는 넣지 않습니다.

### 저장

- `UAgSaveGame::EquippedItems`(`TArray<FName>`, 슬롯 순서, 빈 슬롯은 `NAME_None`). 착용·해제 직후 바로 씁니다(기존 '바꾸는 함수가 바로 저장').
- 인벤토리가 `InitializeComponent`에서 읽을 때 슬롯 수에 맞추고, `Items.json`에 없거나 장비가 아니거나 보유 수가 0이거나 앞 슬롯과 겹치는 항목은 비웁니다.
- 이 부분은 [세이브&로드 보강 Spec](<../세이브 로드 보강/1-spec.md>)의 '장비 착용 상태'와 겹칩니다. 여기서 구현하고, 그 Spec에서는 남은 항목만 다룹니다.

## 2. GAS 및 데이터 설계

새 태그와 어빌리티는 없습니다.

`Effects.json`

```json
"EquipBronzePlaque": {
  "DurationPolicy": "Infinite",
  "Modifiers": [{"Attribute": "ATK", "Multiplier": 1.15}]
},
"EquipRedJadeRing": {
  "DurationPolicy": "Infinite",
  "Modifiers": [{"Attribute": "MaxHP", "Multiplier": 1.1}]
}
```

`Items.json`

```json
"BronzePlaque": {
  "Category": "Equipment",
  "DisplayName": "LOCTABLE(\"StringTable\", \"Item.BronzePlaque\")",
  "Description": "LOCTABLE(\"StringTable\", \"Item.BronzePlaque.Description\")",
  "MaxCount": 1,
  "Effect": "EquipBronzePlaque"
},
"RedJadeRing": { "...": "같은 형식, Effect EquipRedJadeRing" }
```

- ID와 영어 이름(Forged Bronze Plaque, Red Jade Ring)은 초안입니다. 설명은 착용 효과 문구(`공격력 15% 증가`, `최대 체력 10% 증가`)를 그대로 씁니다.
- 아이콘은 새 아트 없이 비웁니다(Inventory 칸은 아이콘 없이 그려지는지 구현 때 확인하고, 안 되면 기존 아이콘을 임시로 씁니다).
- 문구 표: `Item.BronzePlaque`, `Item.BronzePlaque.Description`, `Item.RedJadeRing`, `Item.RedJadeRing.Description`, `ItemCategory.Equipment`(장비 아이템 / Equipment).
- 로드 검증: `Effect`가 효과 데이터에 없으면 경고 로그를 남기고 효과 없이 착용합니다.

## 3. 인터페이스 & 함수 시그니처

```cpp
// AgItemData.h
enum class EAgItemCategory : uint8 { Consumable, Currency, Equipment };
FName FAgItemData::Effect;

// AgInventoryComponent.h
static constexpr int32 EquipmentSlotCount = 2;
FName GetEquippedItem(int32 Slot) const;
bool IsEquipped(FName Item) const;
bool Equip(FName Item, int32 Slot);
void Unequip(int32 Slot);
/** 레벨을 열 때 플레이어 캐릭터의 BeginPlay가 부릅니다. */
void ApplyEquipment(UAbilitySystemComponent& ASC);
private:
TArray<FName> Equipped;
TArray<FActiveGameplayEffectHandle> EquipmentEffects;
TWeakObjectPtr<UAbilitySystemComponent> EquipmentTarget;

// AgAttributeSet.h
virtual void PostAttributeChange(const FGameplayAttribute& Attribute, float OldValue, float NewValue) override;

// AgSaveSubsystem.h
const TArray<FName>& GetEquippedItems() const;
void SetEquippedItems(const TArray<FName>& Items);

// AgCheatManager.h
UFUNCTION(Exec) void AgEquipItem(FName Id, int32 Slot);
UFUNCTION(Exec) void AgUnequipItem(int32 Slot);
```

치트의 슬롯 번호는 화면과 같은 1부터입니다.

## 4. 결정 필요

1. **레벨을 열 때 HP (Spec에 없음)**: 붉은 옥고리를 낀 채 스테이지에 들어가거나 다시 시작하면 HP를 1,100(늘어난 최대치)으로 채울지, 1,000(캐릭터 데이터의 시작 HP)으로 둘지. 추천은 1,100입니다. 레벨을 열면 HP가 가득 찬다는 지금 규칙과 맞고, 체크포인트 휴식(MaxHP까지 채움)과도 같습니다. 1,000이면 장신구를 끼고 시작할 때마다 100이 빈 채로 시작합니다.
