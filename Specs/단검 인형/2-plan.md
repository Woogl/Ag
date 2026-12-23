# 단검 인형 기술 설계 (Plan)

## 1. 영향 범위 및 아키텍처

- 절단자·경비 사수처럼 `AAgEnemyCharacter`를 바로 상속하는 블루프린트와 데이터로 만듭니다. C++ 클래스, 게임플레이 태그, JSON 스키마는 바꾸지 않습니다.
- 캐릭터 ID는 `DaggerDoll`입니다.

| 대상 | 변경 |
| - | - |
| `DesignData/Characters.json` | `DaggerDoll` 추가 |
| `DesignData/Abilities.json` | `AmbushThrust`, `DaggerSlam`, `DaggerFlurry` 추가 |
| `DesignData/Effects.json` | `DaggerDollPPRegen` 추가 (초당 25, 대기는 공용 `PPRegenDelay`) |
| `Content/StringTables/StringTable.csv` | `Character.DaggerDoll,"단검 인형","Dagger Doll"` 추가 |
| `Content/Characters/BP_DaggerDoll`, `SM_DaggerDollDagger` | `BP_Cutter`를 복제해 캐릭터 ID, 무기 메시, `WeaponCollision` 길이 변경. 무기 메시는 Dual Wield `Sword`를 복제해 궤적 소켓을 더한 것 |
| `Content/Animations/AM_DaggerDoll_*`, `A_DaggerDoll_*` | 몽타주 3개, 5연타용 Warrior 시퀀스 복제본 6개 추가 |
| 시뮬레이션 룸 게임 모드의 `EnemyClasses` | `BP_DaggerDoll` 추가 (시나리오 테스트에서 생성하는 데 필요) |

- AI는 `ST_Enemy`, 몽타주 밖 모션은 `ABP_Cutter`, 피격·그로기·처형은 절단자와 같은 공용 어빌리티를 씁니다.

## 2. GAS 및 데이터 설계

### 무기

- 스킬 1 단검과 같은 Dual Wield `Sword` 메시를 0.3배(약 37cm)로 줄여 손에 붙입니다. 궤적용 날 소켓이 필요해 공용 메시 대신 복제본 `SM_DaggerDollDagger`를 씁니다.
- `WeaponCollision`은 날 길이에 맞춥니다.

### 모션

| 패턴 | 어빌리티 | 몽타주 | 원본 모션 |
| - | - | - | - |
| 급습 찌르기 | `AmbushThrust` | `AM_DaggerDoll_AmbushThrust` | ACS2 `Attack09` |
| 내려찍기 | `DaggerSlam` | `AM_DaggerDoll_Slam` | Samurai `Attack_Combo4` |
| 5연타 | `DaggerFlurry` | `AM_DaggerDoll_Flurry` | Warrior `Attack_Combo1` → `Attack_Combo2` → `Attack_ComboB4` → `Attack_Airborne` → `Attack_Airborne_Start`·`Attack_Airborne_End` |

- 5연타의 원본은 루트 모션이 꺼져 있거나 루트가 앞으로 움직입니다. 원본을 바꾸지 않도록 복제본에서만 루트 모션을 켜고 루트 이동을 0으로 만들어, 이동은 타임라인의 `RootMotion` Task만 맡습니다.
- 5연타의 타 사이는 섹션 `Attack1`~`Attack5`를 `Transition`(BlendTime 0.05)으로 잇습니다.

### 이동과 회전

- 세 패턴 모두 1타 준비 동작에 `RootMotion` 추적 구간(`bWarpTranslation: true`, 간격 100)을 판정 시작 0.15초 전까지 둡니다. 그 뒤는 `Back`, `Distance: 0`으로 제자리에 둡니다.
- 5연타의 2~5타는 섹션 시작부터 판정 끝까지 `RootMotion`의 `Back`, `Distance: -10` 구간을 둬 회전 없이 앞으로 10cm 이동합니다. `Back`은 회전 보정을 끄므로 방향이 유지됩니다. `Forward` 방향을 C++에 새로 만들지 않아도 되어 이 방식을 고릅니다.

### 예고

- 몽타주 `Telegraph` 트랙에 기존 노티파이를 둡니다. 각 패턴의 1타 전 0.3초에 `GameplayCue.ParryTelegraph`, 5연타 5타 전 0.5초에 `GameplayCue.UnblockableTelegraph`입니다.

## 3. 인터페이스 & 함수 시그니처

추가·변경 없음.
