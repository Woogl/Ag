# 패리 개선 기술 설계 (Plan)

## 1. 영향 범위 및 아키텍처

- 게임 로직은 `DesignData`만 바꿉니다. 피격 판정(`UAgDamageExecution`)은 지금처럼 `State.ParryWindow`만 봅니다.
- C++는 `State.ParryWindow` 태그의 설명만 고칩니다. 클래스 구조는 바뀌지 않습니다.

## 2. GAS 및 데이터 설계

| 대상 | 변경 | 이유 |
| - | - | - |
| `Abilities.json`의 `Parry` | `ActivationOwnedTags`에 `State.ParryWindow` 추가 | 패리 모션이 끝나거나 캔슬되거나 끊기면 어빌리티와 함께 태그도 사라집니다. 가드 키와는 관계가 없습니다. |
| `Abilities.json`의 `Parry` | 발동 Task `ParryReward` 효과 제거 | 추가 패리 때는 `Parry`가 이미 실행 중이라 다시 발동하지 않아 충전되지 않습니다. |
| `Abilities.json`에 `ParryReward` 어빌리티 추가 | `Event.Parry`로 발동해 `ParryReward` 효과를 걸고 바로 끝남 | 패리마다 MP·UP를 충전합니다. |
| `Characters.json`의 `Player` | `ParryReward` 부여 | |

- 처음 패리한 순간 피격 결과 처리가 지우는 것은 `State.ParryWindow`를 주는 효과(0.3초 패리 구간)뿐이므로, 어빌리티가 가진 태그는 남습니다.
- 임펄스 파훼는 `Event.Break.Impulse`로 발동하는 `ImpulseBreak`가 스스로 충전하고 `Ability.Action`을 취소하므로 바꾸지 않습니다.
- PP 감소, 투사체 반사, 가드 반격 기회, 연출, 히트스톱, 전투 통계는 피격 결과가 패리일 때마다 처리하므로 바꾸지 않습니다.
