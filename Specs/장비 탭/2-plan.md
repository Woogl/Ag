# 장비 탭 기술 설계 (Plan)

## 1. 영향 범위 및 아키텍처

장비 규칙(착용·교체·해제, 효과, 저장)은 장비 아이템 작업에서 `UAgInventoryComponent`에 이미 있습니다. 이번 작업은 화면뿐이고, 인벤토리의 `Equip`·`Unequip`·`GetEquippedItem`·`IsEquipped`를 그대로 씁니다. 탭은 Inventory 탭과 같은 방식(CommonUI 활성 위젯, 항목은 리스트 뷰 + 버튼 항목)으로 만듭니다.

| 대상 | 변경 |
| - | - |
| `UAgEquipmentTab` (새, `UCommonActivatableWidget`) | Equipment 탭. 슬롯 리스트, 상세 칸(상세 패널·빈 슬롯 띠·조작 버튼·전투 안내), 장신구 목록(리스트·안내·취소)을 바꿔 보입니다. |
| `UAgEquipmentSlotEntry` (새, `UObject`) | 슬롯 리스트의 항목(슬롯 번호). 엔진 리스트 뷰가 항목을 UObject로 받기 때문입니다(`UAgInventoryEntry`와 같은 이유). |
| `UAgEquipmentSlot` (새, `UCommonButtonBase` + `IUserObjectListEntry`) | 슬롯 하나. 아이콘, 슬롯 이름, 장신구 이름 또는 `비어 있음`. 고르기·표시·효과음은 `UAgInventorySlot`과 같이 버튼 스타일이 맡습니다. |
| `UAgAccessoryRow` (새, `UAgButton` + `IUserObjectListEntry`) | 장신구 목록의 줄. 아이콘, 이름(`UAgButton`의 글자), 착용 효과 문구. 항목은 기존 `UAgInventoryEntry`를 씁니다. 버튼이라 마우스를 올리면 선택되는 규칙을 그대로 받습니다. |
| `UAgItemDetail` | `SetItem`에 착용 여부 인자, `착용 중` 글자(`EquippedText`)를 보유 수 아래에 둠. Inventory 탭은 인벤토리의 `IsEquipped`를 넘기고, Equipment 탭은 슬롯이 이미 착용을 보이므로 false를 넘깁니다. |
| `UAgInventoryTab` | 상세 패널에 착용 여부를 넘김 |
| `UAgCombatSubsystem` | `HasCombatants()` 추가. '적이 린과 전투 중' = 전투 중인 적이 하나 이상(전투 통계의 '전투 중인 적'과 같은 판정) |
| `WBP_PauseMenu` | 탭 목록에 Equipment를 Inventory 다음에 넣고, 기본 탭 번호를 System(2)으로 |
| 새 위젯 에셋 | `WBP_EquipmentTab`, `WBP_EquipmentSlot`, `WBP_AccessoryRow` |
| `WBP_ItemDetail` | `EquippedText` 추가 |
| 문구 표 | 아래 '문구' |

새 아키텍처 규약은 없습니다. `UAgEquipmentTab` 등은 [캐릭터 기반 구조와 GAS](<../../Docs/Architecture/캐릭터 기반 구조와 GAS.md>)의 '아이템'이 다루는 인벤토리를 읽고 쓰기만 합니다.

### 탭의 상태와 흐름

- 탭이 켜질 때(`NativeOnActivated`)마다: 목록을 닫고, 전투 여부를 읽고, 슬롯 항목 2개로 슬롯 리스트를 채운 뒤 슬롯 1을 고릅니다. 메뉴가 열린 동안 게임이 멈춰 있어 전투 여부와 착용 상태는 탭 밖에서 바뀌지 않으므로, 바뀜 알림은 받지 않고 탭이 바꿀 때만 다시 그립니다(Inventory 탭과 같은 이유).
- 슬롯 선택이 바뀌면 상세 칸을 다시 그립니다. 착용한 슬롯은 `UAgItemDetail`(보유 수 1 / 1, 설명 = 착용 효과 문구)과 `교체`·`해제`, 빈 슬롯은 `비어 있음` 띠와 `착용`.
- 전투 중이면 조작 버튼을 `SetIsEnabled(false)`로 둡니다(결과 화면 `AgBattleResultScreen`과 같은 방식). 꺼진 버튼은 엔진이 포커스와 클릭에서 빼므로 선택·실행이 막히고, 흐린 모양은 `WBP_Button` 스타일의 Disabled 값이 맡습니다(구현 때 스타일 값 확인).
- `착용`·`교체`: 보유하고 착용하지 않은 장비 아이템을 `UAgItemSet::GetItems()` 순서로 모아 목록 리스트를 채우고, 상세 칸을 숨기고 목록을 보입니다. 슬롯 리스트는 `HitTestInvisible`로 마우스와 방향키에서 뺍니다(끄면 슬롯이 흐려져 어느 슬롯을 바꾸는지 보이지 않음). 처음 선택은 첫 줄, 줄이 없으면 `취소`. 리스트는 `bReturnFocusToSelection`을 켜 포커스를 받으면 고른 줄로 바로 넘깁니다(끄면 첫 방향키가 줄로 들어가는 데 쓰임). 슬롯 리스트와 Inventory 칸 리스트도 같음.
- 줄 실행(`OnItemClicked`): `Equip(아이템, 고른 슬롯)` 뒤 목록을 닫고 상세의 첫 버튼에 포커스. `해제`: `Unequip` 뒤 다시 그리고 첫 버튼(`착용`)에 포커스. `취소`·Esc: 목록을 닫고 목록을 연 버튼에 포커스.
- 탭이 꺼질 때(`NativeOnDeactivated`, 다른 탭으로 가거나 메뉴를 닫을 때) 목록이 열려 있으면 닫습니다. 확정 전에는 인벤토리를 바꾸지 않으므로 닫기가 곧 취소입니다.

### 목록에서 Esc

일시정지 메뉴는 뒤로 가기 처리기(`bIsBackHandler`)라 Esc로 닫힙니다. 탭은 목록을 여는 동안만 엔진 뒤로 가기 동작을 `RegisterUIActionBinding`으로 등록하고, 닫을 때 지웁니다. CommonUI는 활성 위젯 트리에서 자식 노드의 바인딩을 먼저 처리하므로(`FActivatableTreeNode::ProcessNormalInput`), 등록한 동안은 탭이 Esc를 받아 목록만 닫고 메뉴는 받지 않습니다. 탭 전체를 뒤로 가기 처리기로 두지 않는 까닭은, 엔진 처리기는 목록이 닫혀 있어도 Esc를 먹어 메뉴가 닫히지 않게 되기 때문입니다.

### 리스트 클릭

CommonUI 리스트 뷰는 버튼 항목을 버튼 표 줄(`SCommonButtonTableRow`)로 감싸 버튼 클릭을 리스트의 항목 클릭·선택으로 넘깁니다. 슬롯은 Inventory 칸처럼 선택만 쓰고(다시 눌러도 아무 일 없음), 목록 줄은 항목 클릭(`OnItemClicked`)으로 착용합니다. 클릭이 항목 클릭으로 넘어오는지는 구현 때 엔진 코드와 테스트로 확인하고, 넘어오지 않으면 줄 위젯이 자기 버튼 클릭을 탭에 알립니다.

## 2. GAS 및 데이터 설계

새 태그, 어빌리티, JSON 필드는 없습니다.

### 문구

`Content/StringTables/StringTable.csv`에 더합니다. 영어는 제 초안입니다.

| Key | 한국어 | 영어 |
| - | - | - |
| `Menu.Equipment` | Equipment | Equipment |
| `Equipment.SlotName` | 장비 슬롯 {0} | Equipment Slot {0} |
| `Equipment.Empty` | 비어 있음 | Empty |
| `Equipment.Equip` | 착용 | Equip |
| `Equipment.Change` | 교체 | Change |
| `Equipment.Unequip` | 해제 | Unequip |
| `Equipment.Cancel` | 취소 | Cancel |
| `Equipment.Equipped` | 착용 중 | Equipped |
| `Equipment.NoAccessory` | 착용 가능한 장신구가 없습니다 | No accessories to equip |
| `Equipment.InCombat` | 전투 중에는 장비를 변경할 수 없습니다 | You can't change equipment during combat |

탭 이름은 다른 탭(Inventory, System, Settings)처럼 두 언어 모두 영어입니다.

## 3. 인터페이스 & 함수 시그니처

```cpp
// AgCombatSubsystem.h
bool HasCombatants() const;

// AgItemDetail.h
void SetItem(FName ItemId, int32 Count, bool bEquipped);

UPROPERTY(meta = (BindWidget))
TObjectPtr<UCommonTextBlock> EquippedText;

// AgEquipmentTab.h
UCLASS()
class UAgEquipmentSlotEntry : public UObject
{
	int32 Slot = 0;
};

UCLASS(Abstract, meta = (DisableNativeTick))
class UAgEquipmentTab : public UCommonActivatableWidget
{
protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeOnActivated() override;
	virtual void NativeOnDeactivated() override;
	virtual UWidget* NativeGetDesiredFocusTarget() const override;

	// BindWidget: SlotList(UCommonListView), DetailBox, ItemDetail(UAgItemDetail), EmptyBand,
	// EquipButton·ChangeButton·UnequipButton(UAgButton), CombatNotice,
	// AccessoryBox, AccessoryList(UCommonListView), NoAccessoryText, CancelButton(UAgButton)

private:
	void HandleSlotSelectionChanged(UObject* Item);
	void HandleAccessoryClicked(UObject* Item);
	void RefreshDetail();
	void OpenAccessoryList(UAgButton& OpenedBy);
	void CloseAccessoryList();
	void Unequip();
	UAgInventoryComponent* GetInventory() const;

	int32 SelectedSlot = 0;
	bool bInCombat = false;
	TWeakObjectPtr<UAgButton> ListOpenedBy;
	FUIActionBindingHandle BackBinding;
};

// AgEquipmentSlot.h
UCLASS(Abstract, meta = (DisableNativeTick))
class UAgEquipmentSlot : public UCommonButtonBase, public IUserObjectListEntry
{
protected:
	virtual void NativeOnListItemObjectSet(UObject* ListItemObject) override;
	// BindWidget: Icon(UCommonLazyImage), SlotNameText, ItemNameText(UCommonTextBlock)
	// EditDefaultsOnly: SlotNameFormat, EmptyText (문구 표 항목)
};

// AgAccessoryRow.h
UCLASS(Abstract, meta = (DisableNativeTick))
class UAgAccessoryRow : public UAgButton, public IUserObjectListEntry
{
protected:
	virtual void NativeOnListItemObjectSet(UObject* ListItemObject) override;
	// BindWidget: Icon(UCommonLazyImage), EffectText(UCommonTextBlock)
};
```

- 슬롯 항목의 장신구는 항목에 담지 않고 그릴 때 인벤토리에서 읽습니다. 착용이 바뀌면 탭이 `SlotList->RegenerateAllEntries()`로 다시 그립니다.
- `UAgAccessoryRow`는 이름을 `UAgButton`의 글자 칸에 넣습니다. `UAgButton`에 글자를 바꾸는 함수가 없으면 `SetButtonText`를 더합니다.
- 버튼 글자(`착용` 등)는 위젯 에셋의 `ButtonText`가 문구 표 항목을 가리킵니다.

## 4. 문서 반영 (4단계)

- UI 시스템: 일시정지 메뉴 머리말·탭 바 순서, 'Equipment 탭' 절(배치, 목록, 조작), Inventory 상세 패널의 `착용 중`, 'UI 조작' 표와 Esc 줄, 화면 그림 SVG(`Docs/Art/Attachments/일시정지 메뉴 - Equipment 탭.svg`)
- 아이템 시스템 '착용과 해제'에 전투 중에는 바꿀 수 없다는 규칙
- 마일스톤 4의 '인벤토리' 줄은 그대로 맞으므로 고치지 않음
- 아키텍처: [캐릭터 기반 구조와 GAS](<../../Docs/Architecture/캐릭터 기반 구조와 GAS.md>)의 클래스 표(`UAgInventoryTab` 행 옆에 `UAgEquipmentTab`·`UAgEquipmentSlot`·`UAgAccessoryRow`, `UAgItemDetail` 행의 착용 여부)와 일시정지 메뉴 다이어그램(`UAgTabList ..> UAgEquipmentTab`, 인벤토리 의존), `UAgCombatSubsystem` 행이 있으면 `HasCombatants`
