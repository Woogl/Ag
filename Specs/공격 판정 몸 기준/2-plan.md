# 공격 판정 몸 기준 기술 설계 (Plan)

## 1. 영향 범위 및 아키텍처

몸 기준 판정은 이미 무기가 쓰는 트레이스 채널 하나로 정해져 있습니다: 캐릭터 메시(물리 바디)가 겹침으로 응답하고, 캡슐은 넉업·넉다운 동안만 응답하며, 극한 회피 판정 상자도 응답합니다(`AAgCharacterBase`, `UAgAbilityTask_PerfectDodgeWindow`). 다른 공격도 이 채널로 조회하게 바꿉니다. 맞는 쪽의 설정은 그대로입니다.

| 변경 | 내용 |
| - | - |
| 채널 이름 | `AgWeapon` → `AgDamage` (`DefaultEngine.ini` 채널 이름, `ECC_AgWeapon` → `ECC_AgDamage`). 이제 무기 전용이 아니라서입니다. 슬롯(`ECC_GameTraceChannel1`)은 그대로이고, 이 이름을 저장한 에셋은 없습니다(`grep -a`로 확인). |
| 투사체 `AAgProjectile::SweepContacts` | Pawn 오브젝트 쓸기 → `SweepMultiByChannel(ECC_AgDamage)`. 결과는 컴포넌트(메시 바디, 캡슐, 극한 회피 상자)마다 나오고, 기존처럼 한 대상에 한 번만 적중합니다. |
| 충격파 `AAgShockwave::Tick` | Pawn 오브젝트 겹침 → `OverlapMultiByChannel(ECC_AgDamage)`. 고리 검사(`IsOnRing`)는 캡슐·상자 반지름 대신 닿은 것의 경계 상자(메시면 그 물리 바디, 아니면 컴포넌트)로 봅니다: 고리 중심에서 경계 상자까지 가장 가까운 수평 거리 ≤ 바깥 반경, 가장 먼 수평 거리 ≥ 안쪽 반경. |
| 공격 범위 `UAgAbilityTask_AreaHit` | 지금처럼 타겟팅 프리셋(`Hit`: 구, 맞을 수 있는 대상, 태그 조건)으로 후보를 고른 뒤, 같은 반지름의 구로 `OverlapMultiByChannel(ECC_AgDamage)`를 해서 몸(또는 위 응답 컴포넌트)이 구에 닿은 후보만 칩니다. 프리셋의 거르기 규칙을 다시 쓰지 않기 위해서입니다. 타겟팅(락온, 행동 대상 찾기)은 바꾸지 않습니다. |

- 적중 위치(대미지 숫자, 피격 연출의 기준점)는 지금처럼 캡슐 기준으로 계산합니다. 메시 바디와 겹친 쓸기 결과에는 쓸 만한 접점이 없는 경우가 있어서입니다. 위치가 수십 cm 달라질 일은 없습니다.
- 적이 플레이어의 극한 회피 상자에 닿는 경로는 그대로입니다(상자가 같은 채널에 응답).
- 사수의 조준(캡슐 중심을 겨눔)은 그대로입니다. 몸통을 겨누므로 정지한 대상에는 지금처럼 맞습니다.

## 2. GAS 및 데이터 설계

- 없음(채널 이름만 바뀜).

## 3. 인터페이스 & 함수 시그니처

- `AgCollision.h`: `inline constexpr ECollisionChannel ECC_AgDamage = ECC_GameTraceChannel1;`
- 함수 시그니처 변경 없음. `AgShockwavePrivate::IsOnRing(const FOverlapResult& Overlap, const FVector& Center, float InnerRadius, float Radius)`로 인자만 바뀝니다(메시의 바디 번호가 필요).
