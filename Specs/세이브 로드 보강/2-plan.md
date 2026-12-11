# 세이브&로드 보강 기술 설계 (Plan)

## 1. 영향 범위 및 아키텍처

1-spec의 대부분(장비 착용 상태 저장, 연 보물상자와 남은 아이템 저장, 불러올 때의 예외 처리, 이전 저장 호환)은 보물상자(`559aac73`)와 장비 아이템(`e74d7a13`) 구현에 이미 들어 있습니다. 이 작업은 남은 두 가지만 고칩니다.

| 1-spec | 지금 | 바꿀 곳 |
| - | - | - |
| 2.4 Stage Clear로 던전 진행을 지워도 연 보물상자는 남김 | `UAgSaveSubsystem::ClearDungeonProgress`가 던전 진행을 통째로 지움 | 휴식한 체크포인트와 연 성문(`OpenedDevices`)만 지우고 `Chests`는 남김 |
| 2.3 상자를 연 순간 연 상자와 얻은 아이템을 한 번에 저장 | `AAgTreasureChest::Interact`에서 `AddItem`마다 보유 수를 저장하고, 이어서 `SetChestItems`가 또 저장함 | 저장 서브시스템에 람다 안의 저장을 모아 한 번 쓰는 `SaveTogether`를 두고, `Interact`가 그 람다 안에서 아이템을 넣고 상자 상태를 기록 |

- `SaveTogether`는 넘긴 람다가 도는 동안 `UAgSaveSubsystem::Save()`를 미뤄 두고, 끝난 뒤 미룬 저장이 있으면 한 번 씁니다. 겹쳐 부르면 가장 바깥 호출이 끝날 때 씁니다. 사용자 요청으로 범위 객체(소멸자)와 `friend`를 쓰지 않습니다.
- 인벤토리와 보물상자는 지금처럼 값이 바뀌는 즉시 저장 서브시스템에 알리고, 파일을 언제 쓰는지만 범위가 정합니다. 인벤토리에 "저장하지 않고 넣기" 같은 갈래를 두지 않습니다.

## 2. GAS 및 데이터 설계

- 바뀌지 않습니다. 저장 파일 형식(`UAgSaveGame`)도 그대로입니다.

## 3. 인터페이스 & 함수 시그니처

```cpp
// UAgSaveSubsystem (public)
void SaveTogether(TFunctionRef<void()> Changes);

// UAgSaveSubsystem (private)
bool bSaveDeferred = false;
bool bSavePending = false;
```
