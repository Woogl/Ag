# 장비 탭 검증 결과

## 1. 테스트 시나리오

- `python -I Scripts/ScenarioTest/run.py Saved/ScenarioTest/Scenarios/equipment_tab.py` (시뮬레이션 룸, 회귀용, 판정 36개)
- `python -I Scripts/ScenarioTest/run.py Saved/ScenarioTest/Scenarios/equipment_save.py --map /Game/Maps/LV_FrontEnd` (Continue 뒤 Equipment 탭 슬롯 표시 판정을 더함. `Saved/SaveGames`에 이미 슬롯 파일이 있으면 덮어쓰기 확인 창에서 멈추므로 비우고 돌린 뒤 원래 파일을 되돌림)

## 2. 결과

- 빌드: AgEditor Development 성공. `Scripts/FormatCpp.ps1` 273개 파일 실패 0.
- 판정: 두 시나리오 모두 통과, 창 로그에 `LogAg: Error`·ensure 없음.
- 화면(`shot showui`): 슬롯 열과 상세 열, 목록, Inventory의 `착용 중`, 전투 중의 흐린 버튼과 안내를 확인.

| Spec 완료 조건 | 확인 |
| - | - |
| 1. Equipment가 Inventory 바로 오른쪽, E·Q·탭 클릭으로 열림 | 탭 순서 Inventory, Equipment, System, Settings. 처음 탭 System. System에서 Q, Inventory에서 E, 탭 이름 클릭 모두 Equipment |
| 2. 새 게임에서 빈 슬롯 2개, 장신구가 없으면 안내 | `장비 슬롯 1`·`2`가 `비어 있음`, 슬롯 1 선택. `착용`을 누르면 안내가 보이고 `취소`가 선택됨 |
| 3. 착용하면 아이콘·이름·효과 표시, Inventory 보유 수 그대로와 `착용 중` | 청동패 착용: 슬롯 이름 `벼린 청동패`, 상세 효과 `공격력 15% 증가`, ATK 115. Inventory 청동패 `1 / 1`·`착용 중`, 끼지 않은 옥고리는 `착용 중` 없음. 장비 탭 상세에는 `착용 중` 없음 |
| 4. 같은 장신구 두 슬롯 불가, 교체 취소·확정·해제 | 슬롯 2 목록에 슬롯 1의 청동패 없음. 교체할 것이 없을 때 취소하면 그대로. 슬롯 1 해제 → ATK 100. 슬롯 2 옥고리를 청동패로 교체 → ATK 115, MaxHP 1,000 |
| 5. 목록을 연 채 Esc는 목록만 닫음 | 목록이 닫히고 메뉴는 열린 채 `착용`이 선택됨. 다시 Esc를 누르면 메뉴가 닫힘 |
| 6. 전투 중엔 보기만, 끝나면 조작 가능 | 적 AI를 켜고 보스 앞 3m에서 메뉴: 안내가 보이고 `착용`·`교체`·`해제`가 꺼짐, `착용` 클릭이 듣지 않음, 슬롯과 효과는 보임. AI를 멈춰 전투가 끝난 뒤 다시 열면 안내 없음, 버튼 켜짐 |
| 7. 두 종을 낀 저장을 불러오면 원래 슬롯에 표시 | 타이틀 New Game → 슬롯 1 옥고리·슬롯 2 청동패 → Return to Title → Continue: Equipment 탭에 `붉은 옥고리`, `벼린 청동패`. 시뮬레이션 룸 사망 → Restart도 슬롯 2 청동패 |

조작 규칙(Spec 2.3):
- 목록: 처음 선택은 첫 줄. ↓로 둘째 줄, ←는 슬롯으로 가지 않음, 마지막 줄 다음 ↓는 `취소`, Enter로 착용. 착용 뒤 `교체`, 해제 뒤 `착용`, 취소 뒤 목록을 연 버튼이 선택됨.
- 목록이 열린 동안 슬롯은 마우스·방향키에서 빠지고, 닫으면 돌아옴.
- 목록을 연 채 탭을 옮기면 목록이 닫히고 착용은 그대로.
- 탭을 연 직후 ↓ 한 번에 슬롯 2, Inventory 탭을 연 직후 → 한 번에 둘째 칸.

구현 중 고친 것:
- `WBP_AccessoryRow`를 `WBP_Button`에서 복제해 부모를 바꾸면서 버튼 스타일이 비어 엔진 기본(밝은 회색·흰색) 모양으로 그려짐 → `ButtonStyle_Default`로 되돌림.
- 목록이 열린 동안 슬롯 리스트를 끄면 슬롯 바탕과 선택 테두리가 사라져 어느 슬롯을 바꾸는지 안 보임 → 히트 테스트에서만 빼도록 바꿈.
- 리스트에 포커스가 가도 고른 줄로 넘어가지 않아 첫 방향키가 그 줄로 들어가는 데 쓰임 → 장비 탭의 두 리스트와 Inventory 칸 리스트에 `bReturnFocusToSelection`을 켬.
- 테스트 도구(`Scripts/ScenarioTest/runner.py`): 목록을 새 항목으로 바꾼 뒤 풀로 돌아간 옛 항목 위젯까지 화면 버튼으로 세던 것을 고침(목록 순서가 -1인 항목 제외).

## 3. 회귀 확인

- 통과: `equipment`, `item_potion`, `interaction_chest`, `checkpoint_rest`(요새 돌파).
- 하지 않은 것: 사람 손 플레이, PIE, 패키지, 영어 화면, 게임패드.
