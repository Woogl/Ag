# 세이브&로드 보강 검증 결과

## 1. 테스트 시나리오

- 새 시나리오(일회용, 저장소 밖): 타이틀 → New Game → 빈 슬롯 2 → `LV_FortressBreach` → 상자 생성(회복병 2) → 회복병 2/3에서 상자 열기 → 체크포인트 생성·휴식 → `AgKillBoss`로 Stage Clear → Restart → 같은 이름의 상자를 다시 생성. 저장 파일(`Slot2.sav`)의 바이트에서 상자·체크포인트 액터 이름을 찾고, 임시 로그(`Save()`가 파일을 쓸 때 한 줄)로 쓰기 횟수를 셈. 임시 로그는 확인 뒤 지우고 다시 빌드함.
- 회귀: `interaction_chest`, `checkpoint_rest`(`--map /Game/Maps/LV_FortressBreach`), `stage_boss_clear`, `equipment_save`(`--map /Game/Maps/LV_FrontEnd`).

## 2. 결과

- 빌드: `AgEditor Win64 Development` 성공, `Scripts/FormatCpp.ps1` 실패 0.
- 판정: 새 시나리오 통과.
  - 상자를 열면 회복병 2 → 3, 상자에 1개 남음.
  - 상자를 연 순간 파일 쓰기 1회(로그의 `interact begin`과 `interact end` 사이 1줄). 고치기 전에는 보유 수와 상자 상태가 따로 써져 2회였음.
  - 클리어 전 파일에 상자와 체크포인트가 있음. 클리어 때 쓰기 1회, 그 뒤 파일에 상자는 있고 체크포인트는 없음.
  - Restart 뒤 같은 이름(`BP_TreasureChest_C_0`)의 상자는 처음부터 뚜껑이 열려 있고(100°) 남은 아이템 표시가 보임.
- 로그: 게임 오류(`LogAg: Error`) 없음.

## 3. 회귀 확인

- `interaction_chest` 통과, `checkpoint_rest` 통과, `stage_boss_clear` 통과, `equipment_save` 통과.
- `equipment_save`는 슬롯 1을 쓰므로 실행 동안 기존 `Saved/SaveGames/Slot1.sav`를 옮겨 두었다가 원래 바이트로 되돌림.

## 4. 1-spec 완료 조건

| 완료 조건 | 상태 |
| - | - |
| 장비를 끼고 다시 켜 Continue → 같은 장비, 스탯 적용 | `equipment_save` 통과(Return to Title 뒤 Continue로 파일에서 다시 읽음) |
| 장비를 뺀 상태가 남음 | 실행 안 함 |
| 다른 스테이지(시뮬레이션 룸 포함)에서도 같은 장비 | 실행 안 함 |
| 상자를 열고 바로 끈 뒤 다시 들어가면 열린 모습, 다시 열 수 없음, 아이템 보유 | 연 순간 파일에 기록되고 Restart 뒤 열린 모습임을 확인. 프로세스를 끄고 다시 켜지는 않음 |
| 열지 않은 상자는 닫혀 있고 열 수 있음 | `interaction_chest` 통과 |
| 상자를 연 뒤 휴식·사망해도 상자·아이템·장비 그대로 | 휴식 뒤 파일에 상자가 남음을 확인. 사망은 실행 안 함 |
| 클리어 뒤 다시 들어가면 성문은 닫히고 연 상자는 열린 채 | 상자 확인(새 시나리오). 성문은 체크포인트와 같은 줄에서 지움, 실행 안 함 |
| 두 슬롯이 섞이지 않음 | 실행 안 함 |
| New Game 슬롯은 장비 없음, 상자 닫힘 | 실행 안 함 |
| 데이터에서 지운 장비·레벨에서 지운 상자 | 실행 안 함(장비·보물상자 구현 때의 예외 처리 코드 그대로) |
| 이전 저장 파일 호환 | 이번 작업은 저장 형식을 바꾸지 않음. 실행 안 함 |
| 에디터에서 바로 플레이하면 파일이 생기거나 바뀌지 않음 | 실행 안 함 |
