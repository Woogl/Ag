# 장비 아이템 검증 결과

## 1. 테스트 시나리오

- `python -I Scripts/ScenarioTest/run.py Saved/ScenarioTest/Scenarios/equipment.py` (시뮬레이션 룸, 회귀용)
- `python -I Scripts/ScenarioTest/run.py Saved/ScenarioTest/Scenarios/equipment_save.py --map /Game/Maps/LV_FrontEnd` (타이틀부터. `Saved/SaveGames`에 슬롯 파일을 만들므로 끝나면 지움)

## 2. 결과

- 빌드: `C:\Ag` AgEditor Development 성공(에디터가 꺼져 있어 작업 트리에서 바로 빌드). `Scripts/FormatCpp.ps1` 267개 파일 실패 0.
- 에셋: `WBP_ItemDetail`의 `CategoryNames`에 `Equipment` → 문구 표 `ItemCategory.Equipment` 추가(헤드리스 에디터 파이썬).
- 판정: 두 시나리오 모두 통과, 창 로그에 `LogAg: Error` 없음.

| Spec 완료 조건 | 확인 |
| - | - |
| 1. 새 게임에서 두 슬롯이 비고, 상자를 열면 장신구 한 개가 들어옴 | 처음 슬롯 `None, None`, 장신구 0. 청동패가 든 상자를 상호작용 키로 열어 1개 얻음. 상자는 시나리오가 시뮬레이션 룸에 놓은 임시 상자(레벨 파일은 안 고침) |
| 2. 두 장신구를 함께 끼면 ATK 100 → 115, MaxHP 1,000 → 1,100, 하나를 빼면 그 증가분만 사라짐 | 통과. 옥고리를 빼면 MaxHP만 1,000, 청동패를 빼면 ATK만 100 |
| 3. 청동패를 끼면 같은 공격의 대미지와 PP 감소량에 반영 | 보스에게 기본 공격 1타: HP 35 → 40, PP 35 → 40(1.15배를 정수로 반올림). **패리 대미지는 직접 재지 않음**: 같은 대미지 실행이 ATK를 읽는다는 코드로만 확인 |
| 4. 옥고리를 껴도 현재 HP는 그대로, HP 1,100에서 빼면 1,000, 다시 껴도 1,000 | 통과 |
| 5. 사망 뒤 다시 시작하거나 저장을 불러와도 보유 수와 슬롯이 복구되고 효과는 한 번씩 | 시뮬레이션 룸에서 사망 → Restart: 슬롯·보유 수 복구, ATK 115, MaxHP 1,100. 타이틀 New Game → 요새 돌파에서 슬롯 1 옥고리·슬롯 2 청동패 → Return to Title → Continue: 같은 슬롯으로 복구, ATK 115, MaxHP 1,100, 저장 파일에 `EquippedItems` 있음 |

설계에서 더한 것:
- 레벨을 열 때 HP는 늘어난 최대치(1,100)로 시작(사용자 결정): 다시 시작과 Continue 모두 1,100.
- 같은 장신구를 다른 슬롯에 끼우기는 거절됨.
- 보유 수가 0이 되면(`AgRemoveItem`) 그 장신구가 빠지고 효과도 사라짐.
- Inventory 탭의 청동패 상세: 이름 '벼린 청동패', 카테고리 '장비 아이템', 보유 '1 / 1', 설명 '공격력 15% 증가'. 아이콘이 없어 칸과 상세의 아이콘 자리가 흰 사각형으로 보임(`shot showui`로 확인).

## 3. 회귀 확인

- 통과: `item_potion`, `interaction_chest`, `checkpoint_rest`(요새 돌파), `stage_boss_clear`, `player_combo`, `player_guard_reaction`, `groggy`, `player_skill`.
- 하지 않은 것: 사람 손 플레이, PIE, 패키지, 영어 화면.
