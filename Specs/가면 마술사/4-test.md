# 가면 마술사 테스트

시나리오 테스트 창(`Scripts/ScenarioTest/run.py`)에서 시뮬레이션 룸 배치 자리 3에 마술사를 두고 실행했습니다(`--map /Game/Maps/LV_SimulationRoom?Enemies=,,Magician`). 시나리오 파일은 저장소에 두지 않습니다.

## 1. 패턴별 예고와 흐름 — 통과

플레이어 무적, AI 정지, `AgTargetPattern`으로 패턴을 하나씩 발동해 예고 큐(패리·가드 불가)가 켜지는 순간과 그때의 섹션, 생성된 카드 수를 기록했습니다.

| 패턴 | 거리 | 패리 예고 (섹션) | 가드 불가 예고 (섹션) | 카드 | 거친 섹션 |
| - | - | - | - | - | - |
| CaneStrike | 2m | 1 (Attack1) | 0 | 0 | Attack1 → Attack2 |
| CardThrow | 8m | 1 | 0 | 1 | Default |
| FeintCard | 3m | 1 (Throw) | 0 | 1 | Feint → Throw |
| FeintDash | 10m | 1 (Start) | 0 | 0 | Feint → Start → Dash → Hold → Recover |
| CanePush | 1.5m | 1 | 0 | 0 | Default |
| CardVolley | 8m | 1 (Attack1) | 1 (Attack3) | 3 | Attack1 → 2 → 3 |
| CaneFlurry2 | 2m | 1 (Attack1) | 1 (Attack1 끝 → Attack2) | 0 | Attack1 → 4 |
| CaneFlurry3 | 2m | 1 (Attack1) | 1 (Attack2 끝 → Attack3) | 0 | Attack1 → 4 |
| CaneFlurry4 | 2m | 1 (Attack1) | 1 (Attack3 끝 → Attack4) | 0 | Attack1 → 4 |
| TrickCombo | 6m | 1 (Throw) | 1 (Start) | 1 | Feint → Throw → Start → Dash → Hold → Recover |
| MagicianBackstep | 2m | 0 | 0 | 0 | Default |

- 페이크 섹션(Feint)에서는 예고가 켜지지 않았습니다.
- 첫 실행에서 FeintCard·TrickCombo가 Feint 섹션 0.53초에 블렌드 아웃되어 Throw로 넘어가지 못했습니다. 섹션의 다음 섹션이 비어 있으면 섹션 끝을 몽타주 끝으로 보고 블렌드 아웃(0.25초)을 먼저 시작하기 때문입니다. 전환이 있는 섹션은 다음 섹션을 전환 대상으로 이어 고친 뒤 통과했습니다.

## 2. 페이크, 카드 반사, 가드 불가 — 통과

플레이어 무적 없음, AI 정지.

| 확인 | 결과 |
| - | - |
| FeintCard 3m, 가만히 섬 | 피격 1회(-80), Throw 섹션의 카드. 페이크 동안 피격 없음 |
| CardThrow 8m, 카드가 3.5m 안에 오면 가드 | 패리(반사), 플레이어 피격 0, 마술사 PP -100 |
| CardVolley 8m, 계속 가드 | 1장째 가드 움찔, 3장째(가드 불가) 가드를 뚫고 -150 넉업 |
| CaneFlurry3 2m, 계속 가드 | 3타만 가드를 뚫고 -150 넉업, 나머지 타는 가드 |
| TrickCombo 6m, 카드에 패리 | 카드 반사(마술사 PP -100), 이어지는 돌진(가드 불가)에 피격 1회. 카드 놓기부터 돌진 판정까지 약 1.1초 |
| 마술사 HP 59%, AI 켬 | `AM_Boss_PhaseTransition` 재생 뒤 패턴 사용 |
| `AgTargetGroggy` | `AM_Boss_Groggy` Start → Loop |
| `AgKillBoss` | 사망, 결과 화면 `WBP_BattleResult` |

## 3. 가드 불가 카드 대응, 거리 운영 — 확인

| 확인 | 결과 |
| - | - |
| CardVolley 8m, 카드마다 패리 | 1·2장째 패리(반사), 3장째는 패리되지 않고 -150 넉업 |
| CardVolley 8m, 카드마다 오른쪽 회피 | 피격 0 (극한 회피 발동) |
| 무적, 2m에서 AI 15초 | 패턴 뒤 기다리는 동안 2m에서 뒤로 걸어 4 ~ 7m로 벌림. 사용 패턴: CaneStrike, CardThrow, FeintCard, FeintDash |

- 시나리오 판정식의 패리 개수 집계(몽타주 이름 비교)가 잘못되어 판정은 '실패'로 나왔지만, 기록의 플레이어 몽타주 순서(`Parry → Parry → AM_KnockUp`)와 HP 기록으로 위 결과를 확인했습니다.

## 로그

- 세 실행 모두 테스트 창 로그에 `LogAg: Error` 없음.

## 확인하지 못한 것

- 목표 전투 시간 3분, 수치 밸런스: 실제 플레이로 맞춥니다.
- 시야에서 놓쳐도 전투 유지: 보스 공통 규칙이라 따로 보지 않았습니다.
- 벽에 닿은 카드의 소멸.
