# 캐릭터 기반 구조와 GAS

캐릭터 기반 구조와 GAS, 그리고 캐릭터가 레벨에 나타나 싸울 준비를 마치기까지(데이터, 빙의, 어빌리티 시스템, AI, 입력, HUD 연결)를 어떻게 구현할지 정합니다.

## 기술 결정

| 항목 | 결정 | 이유 |
| - | - | - |
| ASC 위치 | 캐릭터에 둡니다. | 싱글플레이라 PlayerState에 둘 이유가 없습니다. |
| 게임 모드와 게임 스테이트 | 게임 모드 클래스는 `AAgGameMode`이고, 타이틀(`BP_FrontEndGameMode`)과 스테이지(`BP_StageGameMode`)는 BP 기본값(시작 화면, 폰)으로만 나뉩니다. 시뮬레이션 룸만 하위 클래스 `AAgSimulationRoomGameMode`를 두고, `LV_SimulationRoom`의 월드 설정에서 게임 모드를 `BP_SimulationRoomGameMode`로 재정의합니다. 스테이지의 보스는 최대 한 명입니다. 게임 모드가 정한 스테이지 결과는 `AAgGameState`가 들고 HUD와 전투 결과 화면이 읽으며, HUD의 보스 상태는 전투 서브시스템(`UAgCombatSubsystem`)이 전투 중인 적 가운데서 찾은 보스를 보여 줍니다. 플레이어 컨트롤러는 레이어에 화면을 여는 UI 명령만 전달하고, 따로 플레이어의 아이템(아래 '아이템')을 가집니다. | 게임 모드는 규칙, 게임 스테이트는 UI도 읽는 상태라는 엔진의 역할 구분을 따릅니다. 게임 스테이트와 월드 서브시스템은 플레이어 로그인보다 먼저 생기므로, HUD는 로그인과 `BeginPlay`의 순서와 관계없이 현재 값을 읽고 이후 변경을 구독합니다. 보스 상태는 보스가 전투 중일 때만 보이므로, 전투 중인 적 목록을 가진 서브시스템에서 찾습니다. 시뮬레이션 룸은 배치, 선택 화면, 클리어 조건이 달라 레벨마다 규칙을 바꾸는 엔진의 방식(게임 모드 재정의)을 씁니다. |
| 동시 공격 수 | 전투 중인 적 목록과 공격 차례는 월드 서브시스템 `UAgCombatSubsystem`이 맡습니다. 적은 `ST_Enemy`의 '전투' 상태에 들어갈 때 등록하고 나갈 때 빠집니다(사망, 플레이어 사망 대기, 비전투 복귀가 모두 '전투' 밖입니다). 간격 지키기와 패턴 실행은 패턴을 시작해도 되는지(`CanStartPattern`: 패턴 금지, 패턴 후딜레이, 차례 순으로 확인하고 반응형 패턴은 패턴 금지만 확인)를 묻고, 패턴 실행이 공격의 시작과 끝을 알리며, 끝을 알리면 재공격 대기가 시작됩니다. 차례는 물을 때마다 목록에서 셉니다. 패턴 금지(`ArePatternsBlocked`)는 플레이어가 처형하는 동안이며, 실행 중인 패턴은 `ST_Enemy`의 패턴 실행 상태에 둔 '패턴 금지' 전환(`FAgEnemyAICondition_PatternsBlocked`)으로 멈춥니다. | 차례는 여러 적 사이의 규칙이라 한 적의 컨트롤러가 아니라 전투 전체의 주인이 맡고, 재공격 대기도 차례에만 쓰는 값이라 함께 둡니다. 등록 지점이 상태 하나라 모든 액터를 훑지 않습니다. 앞 순서의 적은 패턴을 시작했든 아직 기다리든 한 자리로 세므로, 같은 프레임에서 적들이 묻는 순서와 관계없이 결과가 같습니다. |
| 팀과 대상 판정 | 캐릭터의 팀은 캐릭터 데이터의 `Team`이고, AI 컨트롤러는 빙의한 캐릭터의 팀을 전달합니다. 팀 사이의 태도는 게임 모듈(`Ag.cpp`)이 시작할 때 엔진 `FGenericTeamId::SetAttitudeSolver`에 등록한 함수 하나가 정합니다. 적 팀과 중립 팀(샌드백)은 서로를 `Neutral`로 보며 대상 선택과 지각은 `Hostile`만 받습니다. 적중은 죽지 않았고 `Friendly`가 아닌 상대에게 적용하며, 이 판정은 `AAgCharacterBase::CanBeHitBy` 하나를 무기·투사체·충격파와 범위 적중용 `Hit` 프리셋(`AgTargetingFilterTask_Hittable`)이 함께 씁니다. | 공격 대상 선택과 공격 판정에 휘말리는 대상을 구분하면서 팀 태도는 한곳에서 정합니다. 맞는 대상이 공격 방식마다 갈리지 않습니다. 엔진 기본 구현이 솔버를 부르므로 캐릭터와 컨트롤러가 태도 함수를 재정의하지 않고, 팀 ID로 판정하는 엔진 감각도 같은 규칙을 봅니다. |
| 어트리뷰트 | 세트 하나에 기획서 스탯을 기획서 이름 그대로 둡니다. HP, MaxHP, MP, MaxMP, UP, MaxUP, PP, MaxPP, ATK, IMP, DEF, MOV. 보스가 쓰지 않는 MP·UP는 쓰지 않는 캐릭터에서 0입니다. 기본값이 바뀌기 전에 범위(0 ~ 최대값)로 고정합니다. 최대값(MaxHP·MaxMP·MaxUP·MaxPP)이 줄어 현재 값의 기본값이 새 최대값을 넘으면, 최대값이 바뀐 뒤(`PostAttributeChange`) 현재 값의 기본값을 새 최대값으로 자릅니다. PP 감소량은 대미지 실행 계산(`UAgDamageExecution`)이 반올림한 정수로 줄입니다. 반올림 규칙은 [전투 시스템](<../Design/System/전투 시스템.md>) '대미지'를 따릅니다. | 기획서, JSON, 코드의 이름이 같아 대조하기 쉽습니다. 최대값에서 리젠이 더해져도 기본값이 넘치지 않아야 다음 감소가 바로 보입니다. 엔진은 최대값만 바뀔 때 현재 값을 다시 고정하지 않으므로, 장비 해제로 최대값이 줄 때 현재 값이 최대값보다 큰 채로 남지 않게 따로 자릅니다. PP 감소량을 계산하는 곳에서 반올림하면 패리 대미지도 같은 계산을 거쳐 같은 규칙을 따르고, 리젠으로 생긴 남은 PP의 소수부는 보존됩니다. |
| 어빌리티 목록 | 캐릭터 데이터(`Characters.json`)의 `Abilities`에 적힌 어빌리티 ID마다 단일 `UAgGameplayAbility`를 독립 스펙으로 부여합니다. 정의는 `Abilities.json`에 있고, 어빌리티 태그와 트리거는 스펙에 넣습니다. | 같은 클래스라도 조건·이벤트·재발동·쿨다운·GE 출처가 어빌리티마다 구분됩니다. |
| 어빌리티 구조 | 모든 어빌리티(플레이어 액션, 보스 패턴, 피격 반응 등)를 어빌리티 클래스 하나(`UAgGameplayAbility`)와 범용 Task로 실행하고, 어빌리티가 아닌 규칙은 주인 객체가 맡습니다. | 어빌리티 하나는 `Abilities.json` 항목 하나(몽타주와 타임라인 포함)만 읽으면 파악되고, 있는 Task를 조합한 새 액션·패턴은 JSON과 몽타주만으로 더합니다. 그래서 새 Task는 둘 이상의 어빌리티가 쓸 수 있는 기능 하나일 때만 더하고, 한 어빌리티만 쓰는 규칙은 값은 효과 데이터에, 규칙은 주인 객체에 둡니다. 흐름 Task, 자식 어빌리티, 필드로 두 가지 일 중 하나를 고르는 Task는 만들지 않으며, 어빌리티와 재생 Task는 Task 종류나 어빌리티 ID로 분기하지 않습니다. |
| 입력 | 키로 발동하는 어빌리티는 정의에 `InputTag`를 적습니다. 키를 누르면 입력 계층(`AAgPlayerCharacter`)이 그 입력의 어빌리티를 모두 발동해 보고, 하나도 발동하지 않으면 그 입력 태그로 자기에게 게임플레이 이벤트를 보냅니다(기본 공격의 다음 타). 같은 키의 어빌리티는 발동 조건이 서로 배타적이어야 합니다. 막힘 검사와 선입력은 입력 태그 단위입니다. `End`가 `InputReleased`인 어빌리티(가드)는 키를 떼면 취소합니다. 누르고 있는 동안 입력 제한이 풀려도 다시 발동하지 않으며, 선입력한 그런 입력은 아직 누르고 있을 때만 실행합니다. 입력 계층에 남는 규칙은 점프(엔진 `Jump`를 거쳐 공중 태그 트리거로 발동), 공중 입력 제한(`State.Airborne` 동안 기본 공격 키만 받음. 점프 행동은 공중 태그가 붙는 순간에만 발동을 시도해 다른 행동·피격 반응 도중 뜨면 실행되지 않으므로, 점프 행동이 아니라 공중 태그로 봄), 락온 켜고 끄기와 대상 전환(카메라 매니저의 튕김 판정을 받아 락온 어빌리티의 대상을 바꿈), 후딜 이동 캔슬(`State.MoveCancel`인 행동의 후딜에 이동 입력이 있으면 행동을 취소하고, 회피 키를 누르고 있으면 대신 달리기를 시작), 가드 중 패리 모션을 끝내 가드 자세로 돌아오기, 상호작용 키(`Input.Interact`)를 어빌리티 발동 대신 상호작용 컴포넌트에 넘기기([상호작용](<상호작용.md>)), 상호작용·회복병 입력과 공중 점프 입력을 선입력하지 않기입니다. HUD의 스킬·궁극기 버튼(`UAgSkillButton`)과 회복병 버튼(`UAgQuickslotButton`)도 `InputTag`(`Input.Skill1`~`Input.Skill4`, `Input.Ultimate`, `Input.Potion`)로 어빌리티를 찾습니다. 스킬 버튼은 그 정의의 아이콘·코스트와 쿨다운, 남은 충전 수(최대 충전 2회 이상)를, 퀵슬롯 버튼은 그 어빌리티가 쓰는 아이템의 아이콘과 '보유 수/최대 보유 수'를 그립니다. | 키 하나로 발동하는 행동은 입력 계층과 HUD를 고치지 않고 더합니다. 같은 시각의 일에 순서를 두지 않는 원칙에 따라 목록 순서로 고르지 않습니다. 새 키나 위의 남는 규칙 같은 동작은 C++가 필요합니다. |
| 상태 | 움찔·넉업과 저글·넉다운·가드 밀림, 처형 피격은 이벤트로 발동하는 어빌리티(GameplayEvent 트리거)로, 그로기 모션은 그로기 태그로 발동하는 어빌리티(OwnedTagPresent 트리거)로, 페이즈 전환은 적 캐릭터가 직접 발동하는 어빌리티로 만듭니다. 발동·중단 관계는 태그로 나타내며, 기획 규칙은 [전투 시스템](<../Design/System/전투 시스템.md>)을 따릅니다. 공통 피격 어빌리티는 `Ability.Reaction.HitReaction` 아래에 두어 상위 상태가 부모 태그 하나로 취소합니다. 세부 상태 구분은 아래 '피격 상태와 AI 조건'을 따릅니다. 사망은 어빌리티가 아니라 캐릭터가 사망 이벤트를 받아 처리합니다. 그로기는 적 캐릭터가 `Event.Groggy`를 받아 거는 지속 효과(`Groggy`)가 상태 태그를 부여하고, 그로기 어빌리티는 그 태그가 붙으면 발동하고 떨어지면 엔진이 끝내며(`End: TriggerTag`) 모션만 맡습니다. 그로기 몽타주는 반복 섹션에서 끝 섹션으로 미리 넘어가(Transition의 `bSectionEndsWithTag`), 효과가 끝나는 때에 끝 섹션을 마칩니다. 그로기 어빌리티의 OwnedTags에는 `State.Groggy`를 넣지 않습니다(넣으면 효과가 끝나도 태그가 남아 그로기가 끝나지 않습니다). 그 밖에 어빌리티가 붙이는 상태 태그는, 어빌리티 내내 붙으면 ActivationOwnedTags에 두고, 일부 구간에만 붙으면(회피의 무적 구간, 후딜 전의 Busy 등) 시간표의 ApplyEffect 구간으로 그 태그를 주는 효과를 겁니다. Task가 도는 동안을 뜻하는 태그(`State.Dashing`, `State.Cutscene`)는 그 Task가 붙이고 끝날 때 뗍니다. | 어빌리티와 같은 방식이라 규칙이 한곳에 모입니다. 두 방식 모두 어빌리티가 끝나면 태그가 떨어지므로, 어빌리티마다 태그를 떼는 코드를 두지 않습니다. 그로기의 시작(효과)과 끝(PP 회복)은 PP·그로기 규칙의 주인인 적 캐릭터가 맡고, 그로기 어빌리티가 끝나는 때는 엔진 트리거가 정합니다. |
| 강인도·슈퍼아머 | 강인도는 `UAgCharacterData::Toughness`이며 어트리뷰트로 만들지 않습니다. 슈퍼아머는 JSON 효과 `SuperArmor`가 `State.SuperArmor`를 부여합니다. 반응 선택은 대미지 결과 처리 컴포넌트가 맡습니다. | 캐릭터 등급과 일시적인 상태를 구분하고, 반응 억제가 피해량·적중 연출·보상 전체를 건너뛰지 않게 합니다. |
| 쿨다운 | 어빌리티(플레이어 액션, 보스 패턴)의 쿨다운은 쿨다운 효과(`Cooldown`) 하나로 셉니다. 어빌리티마다 태그를 두지 않고, 효과의 에셋 태그(`Effect.Cooldown`)와 걸 때 넣은 출처(그 스펙의 어빌리티 인스턴스)로 어빌리티를 구분합니다. 시간은 어빌리티 항목의 `Cooldown`이며 0이면 쿨다운이 없습니다. 충전은 걸린 쿨다운 효과 하나가 쓴 충전 하나이고, 걸린 효과가 `MaxCharges`보다 적으면 발동합니다. 새 효과는 걸린 효과 중 가장 늦게 끝나는 것의 남은 시간에 `Cooldown`을 더한 시간으로 걸어, 효과들이 `Cooldown` 간격으로 줄지어 끝나게 합니다. 다음 충전까지 남은 시간 조회(`GetRechargeTimeRemainingAndDuration`)는 충전이 남아 있어도 가장 먼저 끝나는 효과의 남은 시간과 `Cooldown`을 줍니다. 남은 충전 수 조회(`GetCharges`)는 `MaxCharges`에서 걸린 효과 수를 뺀 값이고, HUD는 충전이 최대보다 적은 동안 매 틱 다시 그립니다. 플레이어와 보스가 이 길 하나를 씁니다. | 엔진의 쿨다운 GE는 클래스(`CooldownGameplayEffectClass`)로만 받아, 코드에서 만든 GE 객체로 쿨다운을 확인·적용하는 함수를 재정의합니다. 시간은 어빌리티 정의에 두고, 공통 효과의 구성은 아래 '코드가 효과를 쓰는 방법'을 따릅니다. 어빌리티마다 태그를 두지 않아 어빌리티를 더해도 태그가 늘지 않습니다. 쿨다운 유무를 시간 하나로 정해, 쿨다운 효과가 있는지와 시간이 어긋나지 않습니다. 충전을 효과의 줄로 세어 한 번에 하나씩 충전되고 쓸 때 흐르던 쿨다운이 다시 시작하지 않으며, 충전 수를 따로 두지 않아 쿨다운 효과를 지우면(치트) 충전도 최대가 됩니다. 엔진 GE 스택은 상한이 GE 정의의 값이라 어빌리티마다 쿨다운 GE가 필요하고, 실행 중에 만든 GE의 스택 방식을 정하는 함수가 에디터 전용이라 쓰지 않습니다. |
| 자원 변화 | 자원이 바뀌는 일마다 그 규칙을 가진 효과를 적용합니다. 어빌리티 비용은 GAS의 비용 흐름(`CheckCost`·`ApplyCost`)에서 자원 효과(`Resource`)를 음수로 걸어 치르고, 적중의 MP·UP 충전도 같은 자원 효과에 얻는 양을 넣습니다. 적중 보상은 피해 Task마다 첫 적중에 한 번, 피격 결과 처리가 공격자에게 보내는 `Event.AttackHit`으로 발동하는 적중 보상 어빌리티(`HitReward`)가 주며, 충전량은 이 어빌리티가 공격한 어빌리티의 태그와 섹션으로 고릅니다. 회복병은 타임라인의 같은 시각(삼키는 순간)에 HP를 회복하는 즉시 효과(`PotionHeal`)와 아이템 쓰기(`UseItem`, 아래 '아이템')를 두므로, 삼키기 전에 끊기면 아무것도 바뀌지 않습니다. PP 회복(그로기·처형 피격이 끝날 때, 페이즈 전환)은 PP를 최대로 덮어쓰는 효과(`PPRefill`)로 처리합니다. | 자원 변경은 GameplayEffect로 적용하고 고정 기획 값은 JSON을 사용합니다. 엔진의 비용 GE는 클래스(`CostGameplayEffectClass`)로만 받아 쓰지 않고, 비용과 얻기가 자원 효과 하나를 함께 씁니다. |
| 아이템 | 플레이어가 가진 아이템의 보유 수는 플레이어 컨트롤러의 컴포넌트 `UAgInventoryComponent`가 맡습니다. 레벨을 열 때마다 컨트롤러가 새로 만들어지므로, 게임 월드에서 컨트롤러를 만들 때(`InitializeComponent`) 저장 서브시스템의 지금 진행(아래 '저장')에서 보유 수를 읽습니다. 지금 `Items.json`에 없는 아이템은 빠지고 최대 보유 수를 넘는 값은 줄며, 휴식으로 채우는 아이템(`bRefill`)은 최대 보유 수로 시작합니다. 보유 수가 바뀔 때마다 저장 서브시스템에 넘기고, 체크포인트의 휴식도 같은 채우기(`Refill`)를 부릅니다. 아이템을 쓰는 행동은 어빌리티 항목의 `Item`에 그 아이템을 적어, `CheckCost`가 1개 이상인지 보고 타임라인의 `UseItem`이 쓰는 순간에 1개를 뺍니다. 어빌리티와 `UseItem`은 GAS 액터 정보의 `PlayerController`(캐릭터가 빙의할 때 `RefreshAbilityActorInfo`로 갱신)에서, HUD와 치트는 자기 플레이어 컨트롤러(`GetInventory`)에서 컴포넌트를 찾습니다. 플레이어 컨트롤러가 없는 캐릭터(적)는 `Item`이 있는 행동을 발동하지 못합니다. 장비 아이템의 착용 상태(슬롯마다의 아이템 ID, 슬롯 수는 상수 `EquipmentSlotCount`)도 같은 컴포넌트가 맡아 보유 수와 함께 읽고 저장하며, 착용 효과(아이템 항목의 `Effect`)를 폰의 ASC에 걸고 지웁니다. 레벨을 열 때는 빙의가 `BeginPlay`의 스탯 초기화보다 먼저이므로, `AAgPlayerCharacter::BeginPlay`가 스탯·어빌리티·시작 효과를 넣은 뒤 인벤토리의 `ApplyEquipment`로 착용 효과를 걸게 하고 HP를 MaxHP로 채웁니다. 보유 수가 0이 된 장비는 해제합니다. | 아이템은 몸이 아니라 플레이어의 것이라, 컨트롤러는 플레이어를, 폰은 몸을 나타내는 엔진의 역할 구분을 따릅니다. 착용 효과는 다른 스탯 변화처럼 JSON 효과라, 해제하면 엔진이 그 증가분만 지웁니다. 발동 조건과 쓰기가 어빌리티 항목의 같은 값을 보고, 발동 조건을 `CheckCost`에서 보므로 HUD 스킬 버튼의 흐림도 따르고, 퀵슬롯 버튼은 같은 아이템의 보유 수로 흐립니다. 쓰는 때가 발동이 아니라 모션의 한 시점이라 발동할 때 치르는 엔진 비용 흐름으로 빼지 않습니다. |
| 저장 | 저장 슬롯은 엔진 `USaveGame`(`UAgSaveGame`)과 `UGameplayStatics`의 슬롯 함수로 읽고 씁니다(`Saved/SaveGames/Slot1.sav` ~ `Slot6.sav`). 주인은 게임 인스턴스 서브시스템 `UAgSaveSubsystem`이고, 언제나 지금 진행을 하나 들고 있습니다. 슬롯을 불러오지 않았으면(에디터에서 스테이지를 바로 플레이, 테스트 창) 시작 보유 수로 만든 진행이며 파일로 쓰지 않습니다. 상태의 주인(인벤토리, 체크포인트, 성문, 보물상자, 퀘스트 서브시스템, 게임 모드)이 자기 값이 바뀔 때 서브시스템의 바꾸는 함수를 직접 부르고, 그 함수가 값을 바꾼 직후 동기로 파일을 씁니다. 함께 바뀌어야 하는 값(보물상자를 열 때의 보유 수와 상자에 남은 아이템)은 `SaveTogether`에 넘긴 람다 안에서 바꾸고, 그 안에서 일어난 저장은 람다가 끝난 뒤 한 번만 씁니다. 체크포인트, 성문, 보물상자는 레벨에 놓인 액터의 이름으로, 퀘스트는 `Quests.json`의 ID로, 던전은 레벨 패키지 이름(PIE 접두사를 뗀 것)으로 구분합니다. 슬롯을 내려놓는 곳은 스테이지 선택 화면의 뒤로 처리와 타이틀로 가는 맵 이동이고, 게임이 꺼질 때는 서브시스템의 `Deinitialize`가 저장합니다. 저장 파일은 엔진 읽기 함수에 넘기기 전에 맨 앞의 엔진 표식('SAVG')을 먼저 봅니다. | 레벨을 다시 열어도 남아야 하는 상태라 전투 통계·언어와 같은 자리에 둡니다. 지금 진행이 늘 있어 쓰는 쪽에 슬롯이 있는지 묻는 분기가 없고, 슬롯 없는 플레이도 같은 코드 길로 돕니다. 호출이 한 방향이라 저장되는 순간을 호출 자리에서 찾습니다. 저장 내용이 작고 저장하는 순간이 드물어, 미뤄 쓰기와 그에 따른 레벨 이동·종료 때의 밀어내기를 두지 않습니다. 묶어 쓰기는 한 함수 호출 안에서 끝나므로 밀어내기가 필요 없고, 두 값이 따로 쓰이면 그 사이에 게임이 꺼졌을 때 아이템만 얻고 상자는 닫힌 채 남습니다. 놓인 액터의 이름은 레벨 파일에 저장되어 실행마다 같고, 사람이 ID를 적지 않아 겹치거나 빠뜨리지 않습니다. 액터를 지우고 다시 놓으면 이름이 바뀌어 저장과 끊기며, 이때는 던전의 시작 지점에서 시작합니다. 엔진은 표식이 다른 파일을 옛 형식으로 보고 파일의 처음을 클래스 이름의 길이로 읽어 그만큼 메모리를 잡습니다. |
| 퀘스트 | 퀘스트의 정의는 `Quests.json`([데이터 로딩과 스키마](<데이터 로딩과 스키마.md>) '퀘스트'), 상태와 진행은 월드 서브시스템 `UAgQuestSubsystem`이 맡습니다. 레벨의 장치, 적 스포너, 잠금 문은 ID로만 잇습니다. 조건을 만족시키고 다음 액션으로 넘기고 완료하는 공통 흐름은 종류를 모르며, 종류마다 다른 일은 조건을 만족하는 순간의 `SatisfyCondition` 호출과 `StartAction`, `ApplyResult`의 분기에만 있습니다. 새 종류는 열거형 값과 이 자리에 더합니다. 다음 액션과 다음 퀘스트는 앞의 것이 끝나는 같은 호출 안에서 시작합니다. 스테이지 결과가 정해진 뒤에는 진행하지 않습니다. | 종류가 적고 하는 일이 짧아, 종류마다 클래스를 두는 것보다 한 파일에서 흐름이 보이는 쪽이 따라가기 쉽습니다. 같은 호출 안에서 다음 웨이브가 전투에 들어가고 잠금 문은 열림을 프레임 끝에 확정하므로, 웨이브 사이에 가두는 문이 열리지 않습니다. 결과가 정해진 뒤에도 진행하면 이미 지운 던전 진행에 완료가 다시 남습니다. |
| 리젠 | PP 리젠은 캐릭터마다 회복 효과 하나(`PPRegen` 등)로 처리합니다. 회복은 주기 효과입니다([데이터 로딩과 스키마](<데이터 로딩과 스키마.md>) '효과'). 리젠 대기는 태그를 주는 지속 효과(`PPRegenDelay`)이고, 회복 효과는 대기 태그가 있는 동안 멈춥니다. 회복 효과의 `RegenDelay`가 자원이 줄 때마다 대기 효과를 다시 걸어 처음부터 다시 셉니다. 회복 효과는 캐릭터 데이터의 시작 효과 목록(`Effects`)에 두어 캐릭터가 시작할 때 겁니다. | 자원 변화를 모두 GameplayEffect로 처리하는 GAS 표준 방식입니다. 회복량, 대기 시간, 대기를 다시 거는 규칙이 효과 정의에 있어 한곳에서 고칩니다. GameplayEffect 타이머는 게임 시간으로 흘러, 히트스톱 중에도 리젠이 계속되는 기획서 규칙과 맞습니다. |
| PP 감소와 그로기 | PP를 잃을 수 있는지(`CanLosePP`)는 적 캐릭터가 정합니다. 적이 아닌 캐릭터(플레이어)는 PP를 잃지 않고, 적은 죽었거나 `State.Groggy`, `State.Execution`, `State.Invincible`(하위 태그 제외) 중 하나가 있으면 잃지 않습니다. PP 감소는 어트리뷰트 세트가 기본값이 바뀌기 전에 이 조건으로 막고, 그로기 판정도 같은 조건을 봅니다. 대미지는 HP를 PP보다 먼저 깎으므로, 죽는 타격의 PP 감소는 사망 뒤에 들어와 그로기를 일으키지 않습니다. | PP와 그로기는 적의 규칙이라 적 캐릭터에 둡니다. 사망·그로기·처형·무적 중에 PP를 잃지 않는 규칙을 한곳에서 확인하고, PP를 줄이는 효과(대미지, 패리로 잃는 PP)마다 조건을 두지 않아 새 효과도 이 규칙을 따릅니다. |
| 누워 있는 동안의 무적 | 넉업·넉다운으로 누워 있는 동안의 무적은 `State.Invincible`의 하위 태그 `State.Invincible.Downed`(효과 `DownedInvincible`)입니다. 대미지 실행(`UAgDamageExecution`)은 `State.Invincible`을 직접 가진 효과가 없으면 대상이 플레이어 팀일 때만 무적으로 보고, `CanLosePP`는 정확히 `State.Invincible`만 봅니다. | 부모 태그를 보는 다른 검사는 그대로 무적으로 다루고, 플레이어만 지키는 예외는 이 두 곳에만 둡니다. |

## 클래스 구조

### 캐릭터

플레이어·적·보스 캐릭터와 컴포넌트, 적 공통 AI 컨트롤러입니다.

| 클래스 | 부모 | 역할 |
| - | - | - |
| `AAgCharacterBase` | `ACharacter`, `IAbilitySystemInterface`, `IGenericTeamAgentInterface` | 플레이어·적 공통. 캐릭터 데이터 연결(BP 기본값 `CharacterDataId`로 `Characters.json` 로드), 자기 종류의 어빌리티 정의 묶음 붙잡기(`AbilitySet`, [데이터 로딩과 스키마](<데이터 로딩과 스키마.md>) '에셋을 메모리에 두는 동안'), ASC, 어트리뷰트, 팀(적대 판정)과 적중 가능 판정(`CanBeHitBy`), 어빌리티 부여와 스펙의 어빌리티 항목 찾기(`FindAbility`, `FindAbilitySpec`), 무기 리소스, 공중 상태(`State.Airborne`)와 이동 사건(`Event.Landed`, 띄울 때마다(`LaunchCharacter`) 켜는 엔진 정점 알림으로 보내는 `Event.Apex`, 이동이 가로막히면 보내는 `Event.MoveBlocked`), 재생 중인 어빌리티의 대상과 간격으로 루트 모션 자르기(최소 간격), 상태 태그 처리(캐릭터 통과, 넉업·넉다운 동안 캡슐도 무기에 맞음, `State.Hidden` 동안 무기까지 숨김), 락온 대상 조회(`GetLockOnTarget`), 이동 입력 방향(`GetMoveInputDirection`), 방향 고정(`IsFacingFixed`)과 등 쪽 90° 판정(`IsBehind`: 백어택, 등 쪽 움찔, 등 뒤의 대상에게 돌지 않기), 피격 흔들림 컴포넌트(`UAgHitPhysicsComponent`, 래그돌 전에 멈춤), 히트스톱 중의 시간 배율, 기본 래그돌 사망 처리 |
| `UAgCharacterMovementComponent` | `UCharacterMovementComponent` | 모든 캐릭터의 회전과 낙하 높이. 엔진 회전을 쓰고, 방향 고정 중에는 돌지 않습니다. 방향 고정(`AAgCharacterBase::IsFacingFixed`)은 `DefaultSlot`을 쓰는 어빌리티 몽타주를 재생하는 동안과 그로기·기절·사망이며, 상체 슬롯만 쓰는 몽타주(회복병)는 재생 중에도 돕니다. 서 있을 때 발을 붙여 두는 것은 애님 인스턴스가 루트 뼈를 반대로 돌려서 합니다. 낙하 높이는 공중에서 마지막으로 발이 가장 높았던 지점(걸어 나가 떨어지면 딛고 있던 바닥)부터 착지한 바닥까지 잽니다. |
| `AAgPlayerCharacter` | `AAgCharacterBase` | 카메라 리그(`CameraBoom`, `FollowCamera`), 입력 매핑, 입력 계층(위 '입력': 입력 태그로 어빌리티 찾기 `FindInputAbilities`, 눌림 상태, 선입력, 입력 제한 검사, 키를 떼면 끝나는 어빌리티의 취소), 달리기·락온 발동과 취소, 락온 대상 전환, 상호작용 컴포넌트(`Interaction`, [상호작용](<상호작용.md>)), 몸 회전, 전투 통계 기록(`CombatStats`), 궁극기 시간 정지 요청, 카메라 설정 붙잡기(`GetCameraData`. 카메라 매니저와 처형 카메라가 여기서 받아 씁니다), 행동을 시작할 때 남은 반격 기회와 다음 타 예약 효과 지우기, 가드가 끝날 때 가드로 건 이동 잠금 지우기, 사망 시 시야를 제외한 입력 차단, 체크포인트 휴식의 회복(`Rest`: HP를 최대로, 쿨다운 효과 제거, `bRefill`인 아이템을 최대 보유 수까지), `BeginPlay`에서 인벤토리의 착용 효과 걸기와 HP를 MaxHP로 채우기. |
| `AAgPlayerCameraManager` | `APlayerCameraManager` | BP 파생 클래스 없이 생성합니다. 락온 보간·시야 입력 판단(엔진 `ProcessViewRotation`에서 락온·처형·대상 비추기 중 회전 차단, 락온 중 대상 전환 튕김 판정)·상대 쪽 회전·대상 비추기(`StartLookAt`·`StopLookAt`, 비추는 동안 락온이 아니면 락온 보간으로 대상 쪽 회전)·요청받은 상황의 연출 재생·달리기 시야각·처형 카메라 시작과 종료·컷신 진입 정리를 맡고, 설정은 `UAgCameraData`에서 읽습니다. 엔진 점유 알림으로 플레이어 ASC에 연결합니다. 기본 모디파이어 클래스는 C++ 생성자의 `DefaultModifiers`에서 지정하고 엔진이 생성합니다. |
| `UAgExecutionCameraModifier` | `UCameraModifier` | 처형 시작 시 `UAgCameraData.Execution`을 복사해 구도·줌·복귀를 계산하는 네이티브 모디파이어 |
| `UAgFieldOfViewCameraModifier` | `UCameraModifier` | 상황별 연출과 달리기의 FOV 변화·중첩·복귀를 처리하는 네이티브 모디파이어 |
| `UAgLookAtCameraModifier` | `UCameraModifier` | 대상 비추기의 구도. 매 프레임 게임 카메라에서 대상의 락온 지점을 잇는 선을 따라 정한 거리까지 당겨 덮는 네이티브 모디파이어로, 비추는 대상을 가집니다. 처형 카메라 뒤, FOV 모디파이어와 셰이크 앞에 적용합니다. 몽타주의 `AgAnimNotifyState_CameraLookAt` 구간이 시작과 끝을 정합니다. |
| `UAgInventoryComponent` | `UActorComponent` | 플레이어 컨트롤러의 컴포넌트(`AAgPlayerController`의 `Inventory`). 아이템별 보유 수, 얻기(`AddItem`, 최대 보유 수까지만 더함)·쓰기(`RemoveItem`, 모자라면 그대로), 휴식으로 채우는 아이템 채우기(`Refill`), 장신구 슬롯의 착용·해제(`Equip`: 장비 아이템이고 보유했으며 다른 슬롯에 없을 때만, 슬롯에 다른 장신구가 있으면 바꿈. `Unequip`)와 착용 효과 걸기(`ApplyEquipment`), 바뀜 알림(`OnItemsChanged`, 착용 상태가 바뀔 때도). 시작 값은 저장 서브시스템의 지금 진행에서 읽고, 바뀔 때마다 그쪽에 넘깁니다. HUD는 이 알림에 회복병 버튼의 '보유 수/최대 보유 수'와 흐림, 스킬 버튼의 흐림을 다시 그립니다. |
| `AAgEnemyCharacter` | `AAgCharacterBase` | 적 공통. 정찰 경로(`PatrolRoute`)·적 그룹 이름(`GroupId`, 같은 이름끼리 한 그룹, 플레이 시작·끝에 `UAgCombatSubsystem`의 그룹에 들고 나며 사망을 알림). 둘과 항상 플레이어를 인식하는지(`AlwaysNoticesTarget`, 웨이브의 적)는 스포너가 생성을 마치기 전에 줍니다(`SetPlacement`). 처음 위치와 방향(생성된 자리), 시야 기준점, `AIStateTree`, 페이즈와 페이즈 전환(전환을 발동할 때 페이즈를 올림), 지금 고를 수 있는 패턴 모으기(`GatherPatterns`)와 쿨다운이 끝난 패턴의 발동 가능 거리 모으기(`GatherReadyPatternRanges`), 패턴(반응형 포함)을 실행 중인지(`IsRunningPattern`, 동시 공격 수의 차례 계산이 씀), PP 감소 허용 여부(`CanLosePP`), 전체 반응(`IsReacting`: 피격 반응·그로기·기절·처형 피격) 조회, 기절 적용(`ApplyStun`, 기절 종료 시 패턴 후딜레이 초기화), `Event.Groggy`를 받아 그로기 효과 걸기, 그로기·처형 피격·페이즈 전환 종료 시 PP 회복, 재생 중인 어빌리티 정의의 사망 모션(`DeathMontage`, 처형 피격), 락온 지점(`GetTargetLocation`), 월드 위치 HUD(락온 마커, 머리 위 네임플레이트)와 그 표시 조건(생존·컷신 중이 아님·스테이지 결과가 정해지기 전·화면 안·`WorldStatic` 가림·락온·전투, 최근 감소는 위젯이 더함). `bCanWalkOffLedges`는 엔진 기본값(켜짐)이라 몽타주 루트 모션과 피격 반응은 낭떠러지 밖으로 나가 떨어질 수 있고, 낭떠러지를 넘지 않는 것은 내비메시 경로 이동(정찰, 다가가기, `FAgEnemyAITask_KeepDistance`의 걷기)입니다. `PerchRadiusThreshold`를 캡슐 반지름으로 두어 캡슐 중심 아래에 바닥이 없으면 떨어집니다(엔진 기본값 0이면 캡슐 아랫면이 모서리에 걸린 채 중심이 반지름 가까이 밖으로 나가 가라앉아 섭니다). 보스 예외는 가상 함수 `HasNameplate`. 샌드백 2종(`BP_Sandbag`, 자식 `BP_AttackSandbag`)도 이 클래스와 `ST_Enemy`를 쓰며, 패턴이 없거나 하나뿐이고 MOV가 0인 데이터로 구분합니다. 일반 샌드백은 락온 어빌리티가 없어 전투 중에도 대상을 바라보지 않습니다. |
| `AAgBossCharacter` | `AAgEnemyCharacter` | 보스 전용. 시야 상실에 따른 비전투 복귀 금지(`CanReturnToNonCombat`), 머리 위 네임플레이트 없음(`HasNameplate`, HUD 보스 상태로 표시), 보스 처치 슬로우모션 값 |
| `BP_Boss02` | `BP_Boss` | 커스터 대형 변형. `Boss` 캐릭터 데이터와 무기 부착을 상속하고 메시 배율·위치와 몸 캡슐 크기를 지정합니다. |
| `UAgNameplateComponent` | `UWidgetComponent` | 적 머리 위 네임플레이트(화면 공간 위젯, `head` 뼈). 락온 대상일 때 엔진 화면 레이어를 바로 위 레이어로 바꿔 다시 등록(`SetFrontmost`) |
| `UAgNameplateWidget` | `UCommonUserWidget` | HP·PP 바 묶음(`WBP_Nameplate`, HUD 보스 상태 `WBP_BossStatus`가 함께 씀). 대상 ASC 구독, 그로기 중 남은 시간으로 PP 바 줄이기와 그로기 연출(`M_GroggyFill`·`M_GroggyBurst`)·처형 피격 중 정지, 최대 PP 0이면 PP 영역 접기, 네임플레이트의 최근 감소 표시 시간과 다시 표시할 때 잔상 정리(`Update`) |
| `AAgEnemyAIController` | `AAIController` | 적 공통 StateTree 실행, 패턴 후딜레이(끝나는 월드 시각 하나), AI 지각의 시야·대미지 감각(놓친 뒤 잊는 시간은 감각의 최대 나이), 플레이어 인식(`IsTargetNoticed`: 웨이브의 적은 항상 인식, 그룹이 있으면 그룹의 인식, 없으면 자기 감각 `PerceivesTarget`), 빙의한 캐릭터의 팀 전달, 자기 캐릭터가 받은 기본 공격 시작 이벤트를 StateTree에 전달. 경로 이동 컴포넌트는 엔진 Detour 군중(`UCrowdFollowingComponent`, 도착 감속 끔)이라 경로로 걷는 적끼리 비켜 걷습니다. |
| `AAgPatrolRoute` | `AActor` | 레벨에 놓는 정찰 경로. 정찰 지점은 루트 스플라인(`Spline`, 닫힌 고리, 직선 점)의 점이고, 게임에서는 점 개수·월드 위치와 수평 거리로 가장 가까운 점(`FindNearestPoint`)만 제공합니다. 여러 스포너가 하나를 함께 쓰고, 스포너를 옮겨도 경로는 그대로입니다. 에디터 기능(바닥 스냅, 경로 확인과 경고, `SetPointLocations`)은 [개발 도구와 검증](<개발 도구와 검증.md>) '정찰 경로 미리 보기'를 따릅니다. |
| `AAgEnemySpawner` | `AActor` | 레벨에 놓아 적 하나를 생성하는 자리([기본 방침](<기본 방침.md>) '적 배치'). 레벨 인스턴스 값은 적 블루프린트(`EnemyClass`, 소프트 참조), 정찰 경로(`PatrolRoute`), 그룹 이름(`GroupId`), 웨이브 ID(`WaveId`)입니다. `WaveId`를 지정한 스포너는 레벨을 열 때 읽기만 하고 웨이브가 시작될 때 퀘스트 서브시스템이 생성시키며, 웨이브 ID를 그룹 이름으로 씁니다. 플레이를 시작하면 적 클래스를, 이어서 그 종류의 어빌리티 에셋을 비동기로 읽은 뒤(`UAgAssetManager::PreloadData`) 자기 위치를 발밑으로 삼아(적 액터는 캡슐 반높이만큼 위) 자기 방향으로 적을 생성하고, 비동기 읽기가 끝나면 알립니다(`OnLoadFinished`, 클래스를 읽지 못했을 때도). 생성을 미뤄 두면(`HoldSpawn`) 읽기를 마쳐도 풀 때(`ReleaseSpawn`)까지 생성하지 않으며, 게임 모드가 레벨을 열 때 모든 스포너의 적을 한 번에 생성하는 데 씁니다. 읽은 클래스와 어빌리티 묶음을 붙잡고 있어, 적을 지우고(`DestroyEnemy`) 다시 생성할 때(`Spawn`)는 읽지 않고 같은 프레임에 생성합니다. 스포너가 지워지거나 스트리밍으로 내려가면 읽기 요청을 취소하고 자기 적도 지웁니다. 에디터에서는 적 외형·시야·정찰 경로를 미리 보여 주고 배치를 검사합니다([개발 도구와 검증](<개발 도구와 검증.md>)). 블루프린트 없이 C++ 클래스를 그대로 놓습니다. |
| `FAgEnemyAITask_Patrol` | `FStateTreeAITaskBase` | 가장 가까운 정찰 지점부터 순서대로 이동을 요청합니다. 부분 경로를 허용하지 않아 요청이 실패한 점은 갈 수 없는 점으로 보고 경고 로그를 남긴 뒤 같은 틱에 다음 점을 요청하며, 연달아 모든 점에 실패하면 처음 자리로 갑니다. |
| `FAgEnemyAITask_KeepDistance` | `FStateTreeAITaskBase` | '간격 지키기'. 첫 틱, 패턴 후딜레이가 끝난 틱, 그 뒤 0.5초마다 패턴을 시작해도 되면(`UAgCombatSubsystem::CanStartPattern`) 쓸 수 있는 패턴을 찾고, 있으면 완료해 패턴 실행으로 넘깁니다. 없는 동안은 목표 거리(공격할 차례면 `GatherReadyPatternRanges`, 기다리는 중이면 `AI.PreferredDistance`)에 따라 다가가기·뒤로 걷기·좌우 걷기·제자리를 고르며, 모두 경로 이동이라 군중 회피를 받습니다. 뒤로 걷기·좌우 걷기는 매 틱 가장 가까운 내비메시 점에서 걷는 쪽으로 엔진 `NavigationRaycast`를 해, 열려 있으면 그 끝, 막혔으면 닿은 점으로 `MoveToLocation`을 요청합니다. 닿은 점이 아주 가까우면 서므로 벽이나 내비메시 끝을 돌아가거나 따라 미끄러지지 않습니다. 나갈 때 경로만 끊고 속도는 감속에 맡깁니다. |
| `FAgEnemyAICondition_ResponseReady` | `FStateTreeAIConditionBase` | 패턴 후딜레이는 보지 않고, 패턴 실행·피격 반응 중이 아닌지는 이 조건을 둔 간격 지키기 상태가 정합니다. 평가할 때마다 반응형 패턴의 발동 확률을 굴리므로, 한 번만 평가하는 이벤트 전환(기본 공격 시작)에만 둡니다. |
| `FAgEnemyAICondition_PatternsBlocked` | `FStateTreeAIConditionBase` | '패턴 금지'. `UAgCombatSubsystem::ArePatternsBlocked`를 그대로 묻습니다. 패턴 실행 상태에서 간격 지키기로 가는 전환에 둡니다. |
| `FAgEnemyAITask_RunPattern` | `FStateTreeAITaskBase` | 후보 패턴을 가중치로 선택해 실행하고, 어빌리티가 끝나면 완료합니다. 패턴을 시작하면 안 되면(`UAgCombatSubsystem::CanStartPattern`) 실패하고(반응형 패턴 상태가 끝나면 간격 지키기를 거치지 않고 이리로 옵니다), 발동하면 반응형이 아닐 때 공격 시작을 서브시스템에 알립니다. 끝난 뒤의 처리는 끝난 까닭(완료, 피격 반응·패턴 금지·플레이어 사망 등의 전환)과 관계없이 상태를 나갈 때 한 곳에서 합니다. 실행 중이면 어빌리티를 취소하고, 피격 반응 중이 아니면 패턴 후딜레이를 걸고(반응형이면 지움), 반응형이 아니면 공격 끝을 알립니다. |
| `UAgAttributeSet` | `UAttributeSet` | 기획서 스탯 12개, 범위 고정과 PP 감소 허용 조건 적용, 사망·그로기 판정 |

- 일반 적 `BP_Cutter`·`BP_DaggerDoll`·`BP_Gunner`는 `AAgEnemyCharacter`를 바로 상속하고 `ST_Enemy`를 공유합니다. 캐릭터별 스탯·시야·후딜레이·적정 거리·어빌리티 구성은 `Characters.json`의 `Cutter`·`DaggerDoll`·`Gunner`로 선택하며, 전용 C++ 캐릭터 클래스는 없습니다.
- 패턴 후딜레이는 `FAgEnemyAITask_RunPattern`이 나갈 때 한 곳에서만 걸거나 지웁니다. 반응형 패턴은 후딜레이 중에도 써야 해서 어빌리티 발동 차단으로 막을 수 없고 고르는 쪽(AI)만 보는 값이라, GAS 효과로 두지 않습니다.

- AI 빙의 시 감각 설정 뒤 `RequestStimuliListenerUpdate`로 청취자의 팀을 다시 읽습니다. 스포너가 생성한 적과 게임 모드가 생성한 적(시뮬레이션 룸) 모두 현재 캐릭터의 팀으로 지각합니다.
- 적 그룹의 인식은 그룹원 각자의 지각을 묻기만 하므로, 시야 상실 대기(감각의 최대 나이)가 그룹 전체에 그대로 적용됩니다. 엔진 팀 감각(`AISense_Team`)은 반경으로 퍼지고 벽을 무시해 쓰지 않습니다. 죽은 적의 지각은 계속 돌아가므로 셈에서 빼고, 죽는 순간 인식 중이었거나 적대 상대에게 죽었으면(한 타에 죽인 타격은 죽은 적의 감각에 아직 없음) 그룹이 시야 상실 대기만큼 인식을 이어 갑니다. 그룹 때문에 전투에 들어간 적도 대상은 적 락온(`EnemyLockOn`의 대상 찾기 범위)으로 잡으므로, 그 범위 밖의 그룹원은 플레이어가 들어올 때까지 제자리에 있습니다.

```mermaid
classDiagram
    direction TB
    class IAbilitySystemInterface {
        <<interface>>
    }
    class IGenericTeamAgentInterface {
        <<interface>>
    }
    class AAgCharacterBase {
        UAgAbilitySystemComponent AbilitySystemComponent
        UMotionWarpingComponent MotionWarping
        UAgHitPhysicsComponent HitPhysics
        USceneComponent WeaponComponent
    }
    class AAgPlayerCharacter {
        <<BP_Player>>
        USpringArmComponent CameraBoom
        UCameraComponent FollowCamera
        UAgCombatStatsComponent CombatStats
        UAgInteractionComponent Interaction
        UInputMappingContext InputMapping
        UInputAction MoveAction 등
    }
    class AAgPlayerCameraManager
    class AAgEnemySpawner {
        TSoftClassPtr EnemyClass
        UAgPatrolPreviewComponent PatrolPreview 에디터 전용
    }
    class AAgEnemyCharacter {
        UWidgetComponent LockOnMarker
        UAgNameplateComponent Nameplate
    }
    class AAgBossCharacter {
        <<BP_Boss>>
    }
    class AAgPatrolRoute {
        USplineComponent Spline
        UAgPatrolPreviewComponent PatrolPreview 에디터 전용
    }
    class AAgEnemyAIController {
        UAIPerceptionComponent PerceptionComponent 엔진 멤버
        UCrowdFollowingComponent PathFollowingComponent 엔진 멤버
        UStateTreeAIComponent StateTreeComponent
    }
    ACharacter <|-- AAgCharacterBase
    IAbilitySystemInterface <|.. AAgCharacterBase
    IGenericTeamAgentInterface <|.. AAgCharacterBase
    AAgCharacterBase <|-- AAgPlayerCharacter
    APlayerCameraManager <|-- AAgPlayerCameraManager
    AAgPlayerController *-- AAgPlayerCameraManager : PlayerCameraManager
    AAgPlayerController *-- UAgInventoryComponent : Inventory
    AAgPlayerCharacter <.. AAgPlayerCameraManager : 피벗·락온 대상
    AAgPlayerCameraManager ..> UAgAbilitySystemComponent : 현재 플레이어 구독
    AAgPlayerCameraManager ..> UAgCameraData : 카메라 설정
    AAgPlayerCameraManager *-- UAgExecutionCameraModifier
    AAgPlayerCameraManager *-- UAgFieldOfViewCameraModifier
    AAgPlayerCameraManager *-- UAgLookAtCameraModifier
    AAgCharacterBase <|-- AAgEnemyCharacter
    AAgEnemyCharacter <|-- AAgBossCharacter

    AAgCharacterBase *-- UAgAttributeSet : AttributeSet
    UAttributeSet <|-- UAgAttributeSet
    AAgCharacterBase --> UAgCharacterData : CharacterData
    AAgEnemyCharacter ..> AAgEnemyAIController : AIControllerClass
    AActor <|-- AAgPatrolRoute
    AAgEnemyCharacter --> AAgPatrolRoute : PatrolRoute
    AActor <|-- AAgEnemySpawner
    AAgEnemySpawner --> AAgEnemyCharacter : 생성한 적
    AAgEnemySpawner --> AAgPatrolRoute : PatrolRoute
    AAgEnemySpawner *-- UAgEnemySightPreviewComponent : 에디터 전용
    UWidgetComponent <|-- UAgNameplateComponent
    AAgEnemyCharacter *-- UAgNameplateComponent : Nameplate
    UAgNameplateComponent --> UAgNameplateWidget : 위젯
    UAgNameplateWidget ..> UAgAbilitySystemComponent : HP·PP·그로기·처형 구독
    AAIController <|-- AAgEnemyAIController
    AAgEnemyAIController ..> AAgEnemyCharacter : GetEnemy
    FStateTreeAITaskBase <|-- FAgEnemyAITask_KeepDistance
    AAgEnemyAIController <.. FAgEnemyAITask_KeepDistance : 후딜레이·이동 요청
    FStateTreeAITaskBase <|-- FAgEnemyAITask_RunPattern
    FAgEnemyAITask_RunPattern ..> UAgGameplayAbility : 실행·상태 종료 시 취소
```

### 게임 모드와 게임 스테이트

| 클래스 | 부모 | 역할 |
| - | - | - |
| `AAgGameMode` | `AGameModeBase` | 시작 화면(타이틀 또는 HUD) 열기, 죽은 캐릭터가 직접 알리는 사망 받기(`HandleCharacterDied`, 구독이 없어 플레이 중에 생긴 캐릭터도 같은 길로 옴), 승패 판정(Stage Clear 조건은 가상 함수 `IsStageCleared`, 기본은 죽은 캐릭터가 보스)과 전투 결과 화면 열기, 결과가 정해지기 전에 보스가 죽으면 그 보스의 값으로 슬로우모션과 보스 처치 카메라 연출 발동, 스테이지 목록 찾기(`FindStages`: `Content/Maps`의 레벨에서 처음 열리는 레벨을 뺀 것), 맵 이동(타이틀, 목록의 스테이지, 불러온 슬롯의 마지막 스테이지가 목록에 있을 때 그 스테이지(`OpenLastStage`), 다시 시작, 종료), 레벨 시작의 로딩 화면(`StartPlay`에서 생성을 기다리는 적 스포너가 있으면 `LoadingScreenClass`를 Menu 레이어에 열고, 모두 끝나면 닫으며 걸린 시간을 로그로 남김), 적 되돌리기(`RespawnEnemies`: 퀘스트를 되돌리고 모든 스포너의 적을 지운 뒤, 웨이브의 스포너를 빼고 모두 다시 생성), 던전을 시작하는 자리(엔진 `RestartPlayer`를 재정의해, 저장 서브시스템이 기억하는 휴식한 체크포인트가 레벨에 있으면 그 체크포인트의 시작하는 자리에 엔진 `RestartPlayerAtTransform`으로 스폰하고 없으면 엔진의 시작 지점), 저장 서브시스템에 알리기(스테이지로 이동할 때 마지막 스테이지, 타이틀로 이동할 때 슬롯 내려놓기, Stage Clear가 정해질 때 그 던전의 던전 진행 지우기), Game Over에서 버튼 없이 다시 시작하는지(가상 함수 `ShouldRestartOnGameOver`, 기본은 다시 시작) |
| `AAgGameState` | `AGameStateBase` | 스테이지 결과(`EAgStageResult`, 먼저 정해진 것으로 한 번만 정함)와 변경 알림(`OnStageResultChanged`) |
| `UAgCombatStatsSubsystem` | `UGameInstanceSubsystem` | 레벨을 다시 열어도 이어 쓰는 이번 실행의 전투 통계 기록 파일(`Saved/CombatStats/<실행 시각>.json`, 기록이 끝날 때마다 엔진 `FJsonObjectConverter`로 전체를 다시 씀) |
| `UAgSaveSubsystem` | `UGameInstanceSubsystem` | 저장 슬롯과 지금 진행의 주인(위 '저장'). 슬롯 6개의 파일을 읽어 상태(빈 슬롯, 저장됨, 읽을 수 없음)와 표시할 값을 돌려주기(`ReadSlots`), 새 게임(고른 슬롯, 저장이 있으면 덮어씀)·불러오기·가장 늦게 저장한 슬롯 불러오기·지우기·내려놓기, 지금 진행 읽기(보유 수, 착용 상태, 마지막 스테이지, 그 월드의 휴식한 체크포인트, 장치가 열렸는지, 보물상자에 남은 아이템), 값을 바꾸고 바로 저장하는 함수(보유 수, 착용 상태, 마지막 스테이지, 휴식한 체크포인트, 연 장치, 보물상자에 남은 아이템, 클리어한 던전의 휴식한 체크포인트·연 장치 지우기), 람다 안의 저장을 모아 한 번 쓰기(`SaveTogether`). 저장할 때마다 플레이 시간을 더하고 저장한 시각을 적음 |
| `UAgSaveGame` | `USaveGame` | 슬롯 하나의 저장 내용. 아이템별 보유 수, 장신구 슬롯 순서의 착용 아이템(빈 슬롯은 `None`), 던전(레벨 패키지 이름)마다 휴식한 체크포인트와 연 장치의 액터 이름, 연 보물상자의 액터 이름과 그 상자에 남은 아이템(`FAgDungeonProgress`), 마지막 스테이지, 플레이 시간, 저장한 시각 |
| `UAgCombatStatsComponent` | `UActorComponent` | 플레이어의 지금 전투 기록. 전투 중인 적 목록이 비었다가 생기면 시작하고 비면 끝내며(플레이어 사망 → 사망, 상대한 적이 모두 사망 → 처치, 그 밖 → 이탈), Stage Clear가 정해지면 바로 처치로 끝냄. 패리·극한 회피는 플레이어 ASC의 `Event.Parry`·`Event.PerfectDodge`, 피격은 엔진 `OnGameplayEffectAppliedDelegateToSelf`의 `Effect.Damage.Result.Hit`로 세고, 전투 시간은 일시정지에 멈추고 시간 배율을 받지 않는 엔진 시계(`GetAudioTimeSeconds`)로 잼. 스테이지 결과가 정해진 뒤에 끝난 기록을 시뮬레이션 룸 결과창에 내줌(`GetStageResultStats`) |
| `UAgCombatSubsystem` | `UWorldSubsystem` | 전투 중인 적 목록(`FAgEnemyAITask_Combat`이 등록·해제, `GetCombatants`)과 변경 알림(`OnCombatantsChanged`), 전투 중인 적이 있는지(`HasCombatants`), 목록의 보스(`FindBoss`), 플레이어가 처형하는 동안의 패턴 금지(`ArePatternsBlocked`), 패턴 시작 허가(`CanStartPattern`: 패턴 금지, 패턴 후딜레이, 동시 공격 수의 차례)와 공격 시작·끝(`StartAttack`, `EndAttack`, 끝나면 재공격 대기), 적 그룹(그룹 이름별 그룹원과 사망한 그룹원의 인식이 끝나는 시각, `IsGroupNoticingTarget`: 살아 있는 그룹원의 자기 감각을 OR. 그룹원이 모두 사라진 그룹은 지워, 다시 생성된 그룹이 이전 인식을 잇지 않음) |
| `UAgQuestSubsystem` | `UWorldSubsystem` | 퀘스트마다의 상태, 만족한 조건, 진행 중인 액션(위 '퀘스트'). 액터의 `BeginPlay`보다 먼저 불리는 `OnWorldBeginPlay`에서 저장된 완료를 읽습니다. 장치를 쓸 수 있는지(`CanActivateDevice`)와 작동(`ActivateDevice`), 휴식할 때 저장된 완료를 뺀 퀘스트 되돌리기(`ResetOnRest`), 바뀜 알림(`OnQuestChanged`). 웨이브는 `WaveId`가 같은 스포너의 적을 모두 생성한 뒤 겹친 캐릭터를 엔진 `TeleportTo`로 가까운 빈자리에 옮기고, 전투 서브시스템이 그룹의 전멸을 알리면(`OnGroupDefeated`) 끝납니다. 저장은 저장 서브시스템의 `AddCompletedQuest`, 잠금 풀기는 `QuestId`가 같은 `AAgLockDoor`의 조건을 풉니다. 생성된 적이 하나도 없는 웨이브는 오류 로그를 남기고 진행 중에 머뭅니다. |
| `AAgSimulationRoomGameMode` | `AAgGameMode` | 후보 적 클래스(`EnemyClasses`), 레벨의 배치 지점을 `Slot` 순으로 수집, 레벨 주소 옵션 `Enemies`(자리 번호 순서의 캐릭터 데이터 ID)로 받은 구성을 플레이어 참가 처리에서 배치하고 놓은 캐릭터마다 플레이어에게 맞은 것과 같은 엔진 대미지 감각 자극(`ReportDamageEvent`)을 보내 시야와 관계없이 전투 진입, 구성이 비었으면 적 선택 화면 열기, 어느 적을 어느 자리에 둘 수 있는지(`CanPlace`), 같은 맵을 구성 옵션으로 다시 열기, 후보 적마다 표시 액터(`EnemyPreviewClass`)를 처음 쓸 때 하나 띄워 두고 그 렌더 타깃을 돌려줌(`GetEnemyPreview`). Stage Clear 조건은 적 팀 캐릭터가 모두 사망. Game Over에서는 버튼 없이 다시 시작하지 않고(`ShouldRestartOnGameOver` false) Game Over UI를 띄움 |
| `AAgEnemySpawnPoint` | `ATargetPoint` | 레벨에 놓는 배치 자리 표시. 자리 번호 `Slot`만 가짐 |
| `AAgCharacterPreview` | `AActor` | 캐릭터 클래스 하나를 AI 빙의 없이 스폰해 정면의 씬 캡처(`Capture`)로 렌더 타깃에 그림. 띄운 캐릭터는 씬 캡처에만 보이고, 자기 조명(`Light`)과 함께 라이팅 채널 1에만 두어 레벨의 조명·그림자와 섞이지 않음. 게임이 멈춘 동안에도 메시와 캡처가 틱하며, 메시 범위로 캡처 높이와 거리를 맞춤 |
| `UAgTimeSubsystem` | `UWorldSubsystem` | 게임 전체 시간 배율의 주인. 슬로우모션(길이는 실제 시간이고, 겹치면 더 느린 속도와 더 긴 남은 시간을 고름)과 궁극기 시간 정지(요청한 캐릭터만 시간 보정으로 계속 움직이고, 정지 중에 요청된 슬로우모션은 정지가 끝날 때 시작) |
| `UAgLanguageSubsystem` | `UGameInstanceSubsystem` | 게임 언어의 주인. 시작할 때 문구 표의 언어 칼럼을 엔진 번역(Polyglot 텍스트 데이터)으로 등록함. 엔진은 번역을 등록하기 전에 시작 언어를 고르므로, 등록한 뒤 엔진과 같은 순서(명령줄, 저장한 언어, 윈도우 언어)로 원하는 언어를 찾아 번역이 있으면 그 언어, 없으면 영어로 다시 고름. 언어 바꾸기는 엔진 `SetCurrentLanguage`로 저장하고, 에디터(PIE)에서는 에디터 UI 언어가 바뀌지 않게 엔진의 게임 번역 미리 보기만 바꿈 |
| `UAgMenuScreen` | `UCommonActivatableWidget` | 메뉴 화면(타이틀, 스테이지 선택, New Game, Load Game, 확인 창, Settings, 적 선택, 일시정지, 전투 결과)과 로딩 화면(`WBP_LoadingScreen`)의 공통 부모. 메뉴 입력 모드(마우스를 잡지 않음)를 정함. 로딩 화면은 이 입력 모드라 떠 있는 동안 게임 입력과 HUD의 뒤로 액션(Esc)이 들어가지 않음. Esc로 닫는 화면(스테이지 선택, New Game, Load Game, 확인 창, Settings, 일시정지)은 엔진 뒤로 처리(`bIsBackHandler`)를 켬 |
| `UAgTitleScreen` | `UAgMenuScreen` | 타이틀 화면. 켜질 때마다(위 화면에서 돌아올 때 포함) 저장 서브시스템의 슬롯 상태로 Continue·Load Game 버튼을 접거나 보이고, 첫 포커스는 보이는 맨 위 버튼. 지난번 포커스를 되돌리는 엔진 기능(`bAutoRestoreFocus`)을 켬. Continue는 가장 늦게 저장한 슬롯을 불러와 마지막 스테이지로 들어가고, 들어갈 수 없으면 스테이지 선택 화면을 엶. New Game은 New Game 화면을 엶 |
| `UAgStageSelectScreen` | `UAgMenuScreen` | 스테이지 선택 화면. 켜질 때마다 스테이지 목록을 채움. 뒤로 처리(Back 버튼과 Esc)에서 슬롯을 내려놓음 |
| `UAgSaveSlotScreen` | `UAgMenuScreen` | 슬롯을 고르는 화면(New Game, Load Game)의 부모. 슬롯 줄(`SlotRowClass`)을 슬롯 수만큼 한 번 만들어 두고 켜질 때마다 저장 파일을 읽어 다시 채움. 포커스를 줄 슬롯을 기억해 첫 포커스 대상으로 답하고(실행하거나 확인 창을 연 줄, 없으면 자식이 고른 슬롯), 확인 창(`ConfirmDialogClass`)을 Modal 레이어에 열고, 스테이지 선택 화면(`StageSelectScreenClass`)을 엶. 줄을 실행했을 때 할 일(`HandleSlotPicked`)과 처음 포커스할 슬롯(`FindDefaultFocusSlot`)은 자식이 정함 |
| `UAgNewGameScreen` | `UAgSaveSlotScreen` | New Game 화면. 모든 줄을 버튼으로 보이게 하고(`bPickAnySlot`), 빈 슬롯은 바로, 저장이 있는 슬롯은 덮어쓰기 확인 창(`OverwriteMessage`) 뒤에 새 게임을 만들어 스테이지 선택 화면을 엶. 처음 포커스는 가장 앞의 빈 슬롯, 없으면 첫 슬롯 |
| `UAgLoadGameScreen` | `UAgSaveSlotScreen` | Load Game 화면. 줄을 실행하면 슬롯을 불러와 Continue와 같이 마지막 스테이지로 들어가고, Delete는 삭제 확인 창(`DeleteMessage`) 뒤에 슬롯을 지움. 처음 포커스는 가장 늦게 저장한 슬롯 |
| `UAgSaveSlotRow` | `UCommonUserWidget` | 슬롯 줄 하나. Load Game 화면에서는 저장된 슬롯만 슬롯 버튼(`UAgSaveSlotButton`: `UAgButton`에 스테이지·플레이 시간·저장한 시각 글자를 더함)과 Delete 버튼을 보이고, 빈 슬롯과 읽을 수 없는 저장은 버튼 대신 슬롯 이름과 상태 글자만 보임. 이때 Delete 버튼은 접지 않고 숨겨 줄의 자리를 맞춤. New Game 화면에서는 모든 슬롯을 슬롯 버튼으로 보이고(빈 슬롯과 읽을 수 없는 저장은 스테이지 자리에 상태 글자) Delete 버튼을 접음. 슬롯 이름 형식과 상태 글자는 위젯 블루프린트 기본값 |
| `UAgConfirmDialog` | `UAgMenuScreen` | 문구와 Yes·No의 확인 창. Yes면 창을 닫고 받은 델리게이트를 부르고, No와 Esc는 창만 닫음. 뒤의 메뉴 화면도 켜져 있으므로 네 방향의 엔진 내비게이션 규칙을 Stop으로 두어 방향키 선택이 창 밖으로 넘어가지 않게 함 |
| `UAgBattleResultScreen` | `UAgMenuScreen` | 전투 결과 화면. 스테이지 결과로 제목을 고르고 페이드(`FadeInAnimation`)가 끝나면 버튼을 켬. Game Over이고 게임 모드가 버튼 없이 다시 시작한다고 답하면 버튼을 숨기고(접지 않아 제목의 자리가 같음), 페이드 뒤에 모습을 바꾸지 않는 위젯 애니메이션(`RestartDelayAnimation`)을 이어 재생한 다음 스테이지를 다시 시작. 시뮬레이션 룸에서는 전투 통계 표를 채움 |
| `UAgSettingsScreen` | `UAgMenuScreen` | 타이틀의 Settings 화면. 안의 Settings 내용(`SettingsPanel`)은 엔진 인스턴스 값 `bAutoActivate`로 화면과 함께 켜지고 스택에서 빠질 때 꺼지며, 첫 포커스는 그 내용의 포커스 대상. Back 버튼은 화면을 끔 |
| `UAgSettingsPanel` | `UCommonActivatableWidget` | Settings 내용. 타이틀의 Settings 화면과 일시정지 메뉴의 Settings 탭이 함께 씀. 분류 목록(`CategoryList`, `UAgTabList`)을 분류 내용 전환기(`CategoryContent`, 엔진 `UCommonAnimatedSwitcher`)에 연결 |
| `UAgDisplaySettings` | `UCommonUserWidget` | Settings의 Display 분류. 창 모드·해상도의 주인인 엔진 `UGameUserSettings`를 직접 읽고 바꾸며(`ApplyResolutionSettings`, `SaveSettings`), 다음 실행에는 엔진이 시작할 때 그 값으로 창을 엶. 고를 수 있는 창 모드(`WindowModeNames`)와 해상도 후보(`StandardResolutions`)는 위젯 블루프린트 기본값이고, Fullscreen은 후보 가운데 엔진이 알려 주는 모니터 지원 해상도와 모니터 해상도, Windowed는 모니터보다 작은 후보 |
| `UAgLanguageSettings` | `UCommonUserWidget` | Settings의 Language 분류. 화면에 붙을 때마다 언어 드롭다운을 언어 서브시스템의 언어 목록(엔진 문화권의 그 언어 이름)과 지금 언어로 채우고, 사람이 고르면 언어 서브시스템으로 바꿈 |
| `UAgPauseMenu` | `UAgMenuScreen` | 일시정지 메뉴. 켜진 동안 게임을 멈추고, 탭 바(`TabList`)를 내용 전환기(엔진 `UCommonActivatableWidgetSwitcher`, 메뉴가 켜져 있을 때 고른 탭의 내용 화면만 켬)에 연결 |
| `UAgTabList` | `UCommonTabListWidgetBase` | 탭 목록(일시정지 메뉴의 탭 바 `WBP_TabList`, Settings의 분류 목록 `WBP_CategoryList`). 탭 배열(`Tabs`: 탭 이름 + 내용 위젯 클래스)로 내용 위젯을 한 번 만들어 전환기에 넣고, 화면에 붙을 때마다 탭을 등록하고 기본 탭(`DefaultTabIndex`)을 고름. 엔진이 화면에서 빠질 때 탭을 모두 지우고, 메뉴가 켜진 뒤에 탭을 바꾸면 지난번 탭이 먼저 켜져 CommonUI의 첫 포커스가 그쪽에 남기 때문. 탭 이름 버튼은 버튼 상자(가로·세로 패널)에 늘어놓고, 양 끝 키 아이콘이 있으면(탭 바) 엔진의 탭 바꾸기 입력 액션을 넘김. 탭 하나를 더하는 일은 내용 위젯 블루프린트 하나와 `Tabs` 한 줄 |
| `UAgTabButton` | `UCommonButtonBase` | 탭 이름. 글자는 버튼 스타일의 글자 스타일이고, 선택되면 선택 표시(`SelectionMark`: 탭 바는 밑줄, 분류 목록은 세로 막대)를 보임. 탭 바의 이름은 방향키 포커스를 받지 않고, 분류 목록의 이름(`WBP_CategoryButton`)은 위젯 블루프린트 기본값에서 포커스를 받으면 선택되게(엔진 `bShouldSelectUponReceivingFocus`) 해 ↑·↓로 분류를 바꿈 |
| `UAgSystemTab` | `UCommonActivatableWidget` | 일시정지 메뉴의 System 탭. Resume은 자신을 담은 일시정지 메뉴를 끄고(엔진 `UCommonUILibrary::FindParentWidgetOfType`), 나머지 버튼은 게임 모드로. 게임 모드가 Game Over에서 버튼 없이 다시 시작하면(`ShouldRestartOnGameOver`) Restart를 접음 |
| `UAgInventoryTab` | `UCommonActivatableWidget` | 일시정지 메뉴의 Inventory 탭. 켜질 때마다 인벤토리와 아이템 데이터로 그리드(CommonUI `UCommonTileView`)를 채우고 남은 자리를 빈 항목으로 채운 뒤(한 줄 칸 수와 보이는 줄 수는 탭의 에셋 기본값) 첫 칸을 고르며, 빈 항목은 리스트의 '고를 수 있는 항목' 판정으로 고르기와 방향키 이동에서 뺌. 고른 칸을 상세 패널에 넘김. 메뉴가 열린 동안 게임이 멈춰 보유 수가 바뀌지 않으므로 바뀜 알림은 받지 않음 |
| `UAgInventoryEntry` | `UObject` | 그리드 항목 하나(아이템 ID, 보유 수). 아이템 ID가 없으면 빈 칸. 엔진 리스트 뷰가 항목을 UObject로 받음 |
| `UAgInventorySlot` | `UCommonButtonBase`, `IUserObjectListEntry` | 그리드 칸. CommonUI 타일 뷰가 버튼 항목의 선택을 리스트의 선택과 맞추므로 모양과 효과음은 버튼 스타일이 맡음. 좌클릭과 방향키로 고르고, 마우스 올림으로는 고르지 않음. 빈 칸은 바탕만 보이고 마우스를 받지 않으며, 칸 위젯이 다른 항목에 다시 쓰이므로 고를 수 있는지는 항목이 바뀔 때마다 다시 정함 |
| `UAgItemDetail` | `UCommonUserWidget` | 아이템 하나의 이름, 카테고리 이름(`CategoryNames`, 문구 표 항목), '보유 수 / 최대 보유 수', 착용 여부(`착용 중`, Inventory 탭만 넘김), 아이콘, 설명 |
| `UAgEquipmentTab` | `UCommonActivatableWidget` | 일시정지 메뉴의 Equipment 탭. 켜질 때마다 전투 여부(`UAgCombatSubsystem::HasCombatants`)로 조작 버튼을 끄고 켠 뒤, 슬롯 리스트(CommonUI `UCommonListView`)를 슬롯 항목으로 채우고 슬롯 1을 고름. 고른 슬롯을 상세 패널(`UAgItemDetail`)이나 빈 슬롯 띠로 보이고, `착용`·`교체`는 상세 자리에 장신구 목록(`UCommonListView`)을 열어 줄 실행으로 인벤토리의 `Equip`, `해제`는 `Unequip`을 부름. 목록이 열린 동안만 뒤로 가기 동작을 등록해(`RegisterUIActionBinding`) Esc가 일시정지 메뉴보다 먼저 목록을 닫고, 탭이 꺼지면 목록을 닫음. 게임이 멈춘 동안 착용 상태가 탭 밖에서 바뀌지 않으므로 바뀜 알림은 받지 않음 |
| `UAgEquipmentSlotEntry` | `UObject` | 슬롯 리스트의 항목 하나(슬롯 번호, 착용한 아이템 ID) |
| `UAgEquipmentSlot` | `UCommonButtonBase`, `IUserObjectListEntry` | 장비 슬롯. 선택과 모양은 `UAgInventorySlot`처럼 리스트와 버튼 스타일이 맡음. 슬롯 이름 형식(`SlotNameFormat`, 문구 표 항목)은 위젯 블루프린트 기본값 |
| `UAgAccessoryRow` | `UAgButton`, `IUserObjectListEntry` | 장신구 목록의 줄. 항목은 `UAgInventoryEntry`이고, 이름을 버튼 글자에, 설명(착용 효과 문구)을 그 아래에 표시 |
| `UAgButton` | `UCommonButtonBase` | 메뉴의 공용 버튼(`WBP_Button`). 글자(`ButtonText`)는 버튼 스타일의 글자 스타일을 따르고, 마우스를 올리면 포커스와 선택을 그 버튼으로 옮김. 키 안내는 엔진 버튼의 키 아이콘 자리(`InputActionWidget`)에 둔 엔진 `UCommonActionWidget`이 맡아, 인스턴스의 `TriggeringEnhancedInputAction`을 정하면 그 키 아이콘을 보이고 그 키로 버튼을 실행하며, 비워 두면 아이콘이 접혀 글자만 가운데에 남음 |
| `UAgEnemySelectScreen` | `UAgMenuScreen` | 적 선택 화면. 배치 자리 수만큼 드롭다운을 만들고, 자리의 선택이 바뀌면 모든 자리의 목록과 Start 잠금을 갱신 |
| `UAgDropdown` | `UCommonUserWidget` | 메뉴 화면(적 선택, 스테이지 선택, Settings)이 함께 쓰는 드롭다운. 엔진 `UComboBoxKey`를 감싸 모양을 위젯 블루프린트(`WBP_Dropdown`, 적 선택의 `WBP_EnemySlot`)에 두고, 화면이 키와 표시 글자로 목록을 채우며, 사람이 고른 변경만 알림. 닫힌 칸 위젯(`SelectedWidgetClass`)을 목록 항목(`OptionWidgetClass`)과 따로 둘 수 있음 |
| `UAgDropdownOptionWidget` | `UCommonUserWidget` | 드롭다운의 닫힌 칸과 목록 항목 하나. 받은 키와 글자 가운데 글자를 표시(`SetOption`) |
| `UAgEnemyCard` | `UAgDropdownOptionWidget` | 적 드롭다운의 닫힌 칸(적 카드). 키로 게임 모드에서 적 클래스와 렌더 타깃을 받아 모델을 표시하고, 후보 적이 아니면(Empty) 빈 자리 표시 |

- 키 아이콘은 엔진 `UCommonActionWidget`이 그립니다. CommonUI의 Enhanced Input 지원(`bEnableEnhancedInputSupport`)으로 로컬 플레이어에 걸린 매핑에서 키를 찾고, 아이콘은 입력 종류마다 등록한 컨트롤러 데이터에서 찾습니다. 엔진은 Enhanced Input 액션에 걸린 키 가운데 첫 키만 보이므로, 키가 여럿인 이동(W·A·S·D)은 CommonUI 입력 액션 표(`DT_CommonInputActions`)에 키마다 한 줄을 두고 키 아이콘 하나에 한 줄씩 지정합니다. UI 매핑(`IMC_UI`, Esc의 뒤로 액션)은 화면과 관계없이 늘 필요해 `AAgPlayerController`가 겁니다. 화면마다 엔진 속성 `InputMapping`으로 같은 매핑을 걸면 한 화면이 닫힐 때 다른 화면의 매핑까지 빠지기 때문입니다. 게임 매핑(`IMC_Default`)이 없는 타이틀에서는 Settings 화면이 열린 동안만 `InputMapping`으로 `IMC_Default`를 겁니다(Controls 분류의 키 아이콘). 타이틀에는 그 액션을 바인딩한 폰이 없어 게임 입력은 생기지 않습니다. 두 화면이 함께 쓰는 Settings 내용에는 걸지 않습니다. 걸면 일시정지 메뉴에서 그 탭이 꺼질 때 게임 매핑까지 빠집니다.
- Settings 내용의 분류 내용(`WBP_ControlsSettings`, `WBP_DisplaySettings`, `WBP_LanguageSettings`)은 활성화 위젯이 아닌 사용자 위젯입니다. 활성화 위젯이면 CommonUI가 가장 안쪽의 켜진 위젯(분류 내용)의 포커스 대상에 첫 포커스를 주어, 열 때 분류 이름이 선택되지 않습니다. 엔진 위젯 전환기는 켜진 자식의 크기만 따르므로, 분류를 바꿔도 크기가 같도록 전환기를 고정 크기 상자에 넣습니다.
- `UAgSettingsPanel`은 분류가 바뀌면 분류 목록의 →를 그 내용의 포커스 위젯으로, 내용의 ←를 고른 분류 이름으로 명시합니다. 엔진 내비게이션은 포커스를 받는 위젯으로만 옮기므로, 포커스 위젯은 사용자 위젯의 Desired Focus Widget을 따라 내려가(분류 내용 → 첫 드롭다운 → 그 안의 콤보 상자) 찾습니다. 기하 탐색에 맡기면 ←가 같은 높이의 다른 분류 이름에 닿아 분류가 바뀝니다.
- 처음 실행의 창 모드(Fullscreen, 모니터 해상도)는 `Config/DefaultGameUserSettings.ini`가 정합니다. 엔진 기본값(`GetDefaultWindowMode`, 테두리 없는 창)은 정적 함수라 하위 클래스로 바꿀 수 없고, 엔진은 이 파일의 `Version`이 엔진 설정 버전과 같을 때만 값을 읽으므로 엔진을 올려 버전이 바뀌면 함께 맞춥니다. PIE에서는 엔진이 해상도 요청을 처리하지 않아(`UGameEngine`만 처리) 창 모드와 해상도는 독립 실행에서 확인합니다.
- 창 크기는 Settings의 해상도로만 바꿉니다. `Config/DefaultGame.ini`에서 창 크기 조절과 최대화(`bAllowWindowResize`, `bAllowMaximize`)를 꺼 둡니다. 켜 두면 창을 끌 때 엔진이 그 크기를 설정의 해상도로 써서, 목록에 없는 해상도가 되어 드롭다운이 지금 해상도를 표시하지 못합니다.
- 엔진 뒤로 처리는 메뉴 입력 모드에서만 받으므로, 게임 입력 모드인 HUD는 뒤로 액션을 게임 입력 모드로 직접 바인딩해 일시정지 메뉴를 엽니다.
- 일시정지 메뉴 탭의 리스트(Inventory 칸, Equipment 슬롯과 장신구 목록)는 위젯 블루프린트에서 엔진 `bReturnFocusToSelection`을 켭니다. CommonUI 리스트는 이미 고른 항목이 있으면 포커스를 받아도 그 항목으로 넘기지 않아, 첫 방향키가 그 항목으로 들어가는 데 쓰이기 때문입니다.
- 일시정지 메뉴의 탭 바꾸기 액션(`IA_PreviousTab` Q, `IA_NextTab` E)과 Settings의 분류 바꾸기 액션(`IA_CategoryUp` W, `IA_CategoryDown` S)도 `IMC_UI`에 있습니다. Q는 게임 매핑의 궁극기와, W·S는 이동과 같은 키라서, 이 액션들은 입력을 소비하지 않게 두고 `IMC_UI`를 게임 매핑(우선순위 0)보다 높은 1로 겁니다. Enhanced Input은 매핑을 다시 만들 때 높은 맥락의 소비 액션이 쓴 키를 낮은 맥락에서 지우므로, 탭 액션이 소비하면 궁극기가 사라지고 `IMC_UI`가 낮으면 CommonUI가 Q를 탭 액션의 키로 찾지 못합니다. 게임 입력 모드에서는 탭 액션을 듣는 위젯이 없어 Q는 궁극기만 냅니다.
- 게임 개요가 키보드·마우스만 지원하므로 CommonInput 플랫폼 설정의 `bSupportsGamepad`를 꺼 둡니다. 켜 둔 채 게임패드용 컨트롤러 데이터가 없으면 패드를 건드릴 때 입력 종류가 게임패드로 바뀌어 아이콘이 사라집니다. 게임패드를 지원할 때는 게임패드용 컨트롤러 데이터를 등록하고, 매핑과 뒤로 액션에 패드 키를 더하고, 이 설정을 켭니다.
- 적 되돌리기는 값을 되돌리지 않고 적을 지우고 다시 생성합니다. 처음 상태(HP, PP, 그로기, 페이즈, 쿨다운, 자리, 비전투, AI 기억)가 레벨을 처음 열 때와 같은 생성 경로에서 나오므로, 되돌릴 항목의 목록을 따로 관리하지 않습니다. 지워지는 적은 엔진의 정리 순서대로 AI가 전투 중 목록에서 빠지고, 그 적을 노리던 락온과 날아가던 그 적의 탄환도 함께 끝납니다.
- 엔진은 이미 메모리에 있는 에셋을 요청해도 완료 알림을 다음 프레임에 주므로(`s.StreamableDelegateDelayFrames`), 스포너의 첫 생성은 늘 두 프레임 이상 걸리고 Restart에서도 로딩 화면이 뜹니다.
- 구성은 같은 맵을 주소 옵션으로 다시 여는 엔진의 기본 경로로 전합니다. `RestartLevel`은 상대 이동이라 옵션이 남아 Restart가 같은 구성을 유지하고, 타이틀 이동은 절대 이동이라 옵션이 버려집니다.
- `UComboBoxKey`를 상속하지 않고 사용자 위젯으로 감싼 것은 모양을 위젯 블루프린트 기본값에 두고, 사용자 위젯만 받는 `UDynamicEntryBox`(적 선택 화면의 자리 줄)의 항목으로 만들기 위해서입니다. CommonUI 버튼이 엔진 버튼을 감싸는 것과 같은 구조입니다.
- 표시용 캐릭터는 그 적의 클래스 그대로 스폰합니다. 블루프린트에서 소켓에 붙인 무기와 ABP를 엔진의 생성 과정이 그대로 만들어 카드의 모습이 게임과 같습니다. UMG의 3D 뷰포트 위젯(`UViewport`)은 엔진에서 Experimental이라 쓰지 않습니다.
- 표시 액터는 카드 위젯이 아니라 게임 모드가 적 종류마다 하나를 레벨 수명 동안 가집니다. `UComboBoxKey`는 목록을 다시 채울 때마다 닫힌 칸 위젯을 새로 만들어, 카드가 가지면 캐릭터를 다시 스폰하고 대기 모션도 처음부터 다시 시작되기 때문입니다.
- 전투 통계의 사망 기록은 Game Over가 정해질 때가 아니라 적이 모두 대기로 빠져 전투 중인 적이 없어질 때 끝냅니다. 쓰러뜨린 공격의 효과 적용 알림이 그 공격의 사망 처리(어트리뷰트 세트 → 게임 모드)보다 늦게 와서, Game Over에서 끝내면 마지막 피격이 빠지기 때문입니다.
- UI 레이아웃(`UAgUILayout`)의 레이어는 HUD, Menu, Modal 세 스택입니다. CommonUI 스택은 맨 위 화면만 보여 주므로, 메뉴 화면을 가리지 않고 그 위에 띄우는 확인 창은 Menu가 아닌 Modal 스택에 엽니다.
- 타이틀 화면은 쓸 수 없는 버튼을 접습니다. 접힌 버튼이 지난번 포커스 대상이면 엔진 기본값은 포커스 복원에 실패한 채 아무 버튼도 고르지 않으므로, `Config/DefaultEngine.ini`의 `[ConsoleVariables]`에 엔진 설정 `CommonUI.FallbackToDesiredOnAutoRestoreFailure=1`을 두어 화면의 첫 포커스 대상으로 넘어가게 합니다. 이 설정은 모든 CommonUI 화면에 적용됩니다.
- 버튼을 접어도 자리가 남지 않도록, `WBP_Title`의 버튼 사이 간격은 버튼을 담은 크기 상자의 바깥 여백이 아니라 안쪽 여백에 둡니다. 엔진 크기 상자는 내용이 접히면 크기가 0이 되지만, 상자 슬롯의 바깥 여백은 남습니다.
- 던전의 다시 시작(사망, Restart)은 모두 레벨을 다시 여는 `RestartStage` 하나이고, 시작하는 자리는 다시 열린 레벨의 게임 모드가 정합니다. 적과 플레이어의 상태를 되돌리는 코드를 따로 두지 않습니다.
- 문구를 유지하는 시간(`RestartDelayAnimation`)을 위젯 애니메이션으로 둔 것은 페이드와 같은 실제 시간으로 흐르게 하기 위해서입니다. 월드 타이머는 게임 시간을 따릅니다.

```mermaid
classDiagram
    AGameModeBase <|-- AAgGameMode
    AAgGameMode <|-- AAgSimulationRoomGameMode
    AAgSimulationRoomGameMode --> AAgCharacterBase : EnemyClasses
    ATargetPoint <|-- AAgEnemySpawnPoint
    AAgSimulationRoomGameMode ..> AAgEnemySpawnPoint : Slot 순으로 수집
    AAgSimulationRoomGameMode ..> UAgEnemySelectScreen : EnemySelectScreenClass
    UAgMenuScreen <|-- UAgEnemySelectScreen
    AAgCharacterPreview --* AAgSimulationRoomGameMode : EnemyPreviews
    AActor <|-- AAgCharacterPreview
    AAgCharacterPreview ..> AAgCharacterBase : ShowCharacter
    UAgEnemySelectScreen *-- UAgDropdown : SlotList 항목
    UAgDropdown *-- UComboBoxKey : ComboBox
    UAgDropdown ..> UAgDropdownOptionWidget : OptionWidgetClass<br>SelectedWidgetClass
    UAgDropdownOptionWidget <|-- UAgEnemyCard
    AAgSimulationRoomGameMode <.. UAgEnemyCard : GetEnemyPreview
    UWorldSubsystem <|-- UAgCombatSubsystem
    UAgCombatSubsystem --> AAgEnemyCharacter : 전투 중인 적·그룹원
    AAgEnemyAIController ..> UAgCombatSubsystem : 그룹 인식
    UAgCombatSubsystem ..> AAgCharacterBase : 플레이어의 처형 상태
    UGameInstanceSubsystem <|-- UAgCombatStatsSubsystem
    UAgCombatStatsComponent ..> UAgCombatSubsystem : 전투 시작·끝
    UAgCombatStatsComponent ..> UAgCombatStatsSubsystem : 기록 저장
    AAgEnemySpawner <.. AAgGameMode : 생성 대기<br>되돌리기
```

```mermaid
classDiagram
    direction LR
    UWorldSubsystem <|-- UAgQuestSubsystem
    AAgWaveDevice ..> UAgQuestSubsystem : 장치 작동
    AAgGameMode ..> UAgQuestSubsystem : 되돌리기
    UAgQuestSubsystem ..> AAgEnemySpawner : 웨이브 생성
    UAgQuestSubsystem ..> UAgCombatSubsystem : 그룹 전멸
    UAgQuestSubsystem ..> AAgLockDoor : 잠금 풀기
    UAgQuestSubsystem ..> UAgQuestSet : 퀘스트 정의
    UAgQuestSubsystem ..> UAgSaveSubsystem : 완료한 퀘스트
```

```mermaid
classDiagram
    direction LR
    UAgMenuScreen <|-- UAgPauseMenu
    UAgHUDWidget ..> UAgPauseMenu : PauseMenuClass
    UAgPauseMenu *-- UAgTabList : TabList
    UAgTabList ..> UAgTabButton : TabButtonClass
    UAgTabList ..> UAgSystemTab : Tabs
    UAgTabList ..> UAgInventoryTab : Tabs
    UAgTabList ..> UAgEquipmentTab : Tabs
    UAgTabList ..> UAgSettingsPanel : Tabs
    UAgMenuScreen <|-- UAgSettingsScreen
    UAgTitleScreen ..> UAgSettingsScreen : SettingsScreenClass
    UAgSettingsScreen *-- UAgSettingsPanel : SettingsPanel
    UAgSettingsPanel *-- UAgTabList : CategoryList
    UAgTabList ..> UAgDisplaySettings : Tabs
    UAgTabList ..> UAgLanguageSettings : Tabs
    UAgInventoryTab *-- UAgInventorySlot : ItemGrid 항목
    UAgInventorySlot ..> UAgInventoryEntry
    UAgInventoryTab *-- UAgItemDetail : ItemDetail
    UAgInventoryTab ..> UAgInventoryComponent : 보유 수<br>착용 여부
    UAgEquipmentTab *-- UAgEquipmentSlot : SlotList 항목
    UAgEquipmentSlot ..> UAgEquipmentSlotEntry
    UAgEquipmentTab *-- UAgAccessoryRow : AccessoryList 항목
    UAgAccessoryRow ..> UAgInventoryEntry
    UAgEquipmentTab *-- UAgItemDetail : ItemDetail
    UAgEquipmentTab ..> UAgInventoryComponent : 착용·교체·해제
    UAgEquipmentTab ..> UAgCombatSubsystem : 전투 여부
```

```mermaid
classDiagram
    direction LR
    UGameInstanceSubsystem <|-- UAgSaveSubsystem
    USaveGame <|-- UAgSaveGame
    UAgSaveSubsystem *-- UAgSaveGame : Current
    UAgInventoryComponent ..> UAgSaveSubsystem : 보유 수<br>착용 상태
    AAgCheckpoint ..> UAgSaveSubsystem : 휴식한 체크포인트
    AAgGate ..> UAgSaveSubsystem : 연 장치
    AAgTreasureChest ..> UAgSaveSubsystem : 남은 아이템
    AAgGameMode ..> UAgSaveSubsystem : 마지막 스테이지<br>체크포인트·성문 지우기
    AAgGameMode ..> AAgCheckpoint : 시작하는 자리
    UAgMenuScreen <|-- UAgTitleScreen
    UAgMenuScreen <|-- UAgSaveSlotScreen
    UAgSaveSlotScreen <|-- UAgNewGameScreen
    UAgSaveSlotScreen <|-- UAgLoadGameScreen
    UAgMenuScreen <|-- UAgConfirmDialog
    UAgTitleScreen ..> UAgNewGameScreen : NewGameScreenClass
    UAgTitleScreen ..> UAgLoadGameScreen : LoadGameScreenClass
    UAgTitleScreen ..> UAgSaveSubsystem : 슬롯 상태<br>이어 하기
    UAgSaveSlotScreen *-- UAgSaveSlotRow : SlotList 항목
    UAgSaveSlotRow *-- UAgSaveSlotButton : SlotButton
    UAgButton <|-- UAgSaveSlotButton
    UAgSaveSlotScreen ..> UAgConfirmDialog : ConfirmDialogClass
    UAgNewGameScreen ..> UAgSaveSubsystem : 새 게임
    UAgLoadGameScreen ..> UAgSaveSubsystem : 불러오기·지우기
```

### 피격 상태와 AI 조건

공통 피격은 `State.HitReaction`의 하위 태그를 부여합니다. 입력·이동·패턴의 공통 차단은 부모 태그를 조회하며, 반응별 예외는 하위 태그로 구분합니다. 모든 태그는 `AgGameplayTags.h`·`.cpp`에 네이티브로 선언합니다.

| 어빌리티 | 부여하는 상태 |
| - | - |
| `Flinch`, `FlinchAir` | `State.HitReaction.Flinch` |
| `KnockUp`, `Juggle` | `State.HitReaction.KnockUp` |
| `KnockDown` | `State.HitReaction.KnockDown` |
| `GuardPushback` | `State.HitReaction.GuardPushback` |

- 공격 데이터의 `Flinch`는 결과 처리에서 행동 중단용 `Event.Hit.Stagger` 또는 저글용 `Event.Hit.Flinch`로 나뉩니다. 저글은 `State.Airborne`과 넉업 하위 상태를 함께 요구하며, 강인도로 정한 반응이 움찔일 때만 보냅니다. `Effect.Damage.IgnoreToughness`가 붙은 공격은 강인도를 소형으로 보고 판정합니다. `Stagger`는 새 공격 반응 종류가 아닌 내부 이벤트입니다.
- 결과 처리는 `Stagger`를 맞은 곳의 하위 태그(`Event.Hit.Stagger.Back`·`Left`·`Right`·`Head`·`ArmRight`·`ArmLeft`·`Body`)로 보냅니다. 피격자 정면에서 공격자(투사체·충격파면 그 액터)까지의 각도(엔진 `UKismetAnimationLibrary::CalculateDirection`, 오른쪽이 +)가 135° 이상이면 `Back`, 45°를 넘으면 그쪽의 `Left`·`Right`, 그 안이면 이펙트 컨텍스트 HitResult의 뼈에서 부모를 따라 처음 만나는 기준 뼈(`neck_01`·`spine_04` → `Head`, `clavicle_r`·`clavicle_l` → 팔, `pelvis` → `Body`)로 정하고, 뼈가 없으면 `Body`입니다. 사람형 캐릭터가 모두 `SK_Mannequin`이라 기준 뼈는 코드 상수입니다. 엔진은 이벤트 태그의 부모를 따라 트리거를 찾으므로 `Flinch`의 트리거는 `Event.Hit.Stagger` 하나입니다.
- 지상 움찔 `Flinch`와 공중 움찔 `FlinchAir`는 태그와 트리거가 같고 `State.Airborne`으로 발동이 갈리며, `bAllowRetrigger`로 다시 시작합니다. 지상 움찔은 `StartSections`의 `EventTag`(어빌리티를 발동시킨 이벤트 태그와 맞을 때만 그 섹션)로 섹션을 고릅니다. 공중 움찔은 루트 모션이 없는 몽타주라 어빌리티를 나눕니다([데이터 로딩과 스키마](<데이터 로딩과 스키마.md>) '몽타주 관리'). 루트 모션 몽타주로는 낙하 중 수평 속도를 덮어씁니다. 행동 제한은 블렌드아웃 시작이 아닌 몽타주 종료까지 유지하고, 별도 피격 시간값이나 전용 실행 클래스는 없습니다.
- 움찔은 넉업·넉다운·가드 피격 중에 발동하지 않습니다.
- 가드 움찔 `GuardFlinch`는 `Event.Guard.Flinch`로 발동하는 덧입힘 몽타주 어빌리티입니다. 피격 반응이 아니어서 상태 태그를 부여하지 않고, 태그도 `Ability.Reaction.HitReaction` 밖에 두어 다른 피격 반응이 끊지 않습니다. ASC는 몽타주를 재생하는 어빌리티를 하나만 기록하고 방향 고정은 그 기록으로 판단하므로, 몸 모션 몽타주가 재생 중인 가드 밀림·패리 중에는 발동을 막습니다.
- 그로기와 기절 효과는 어빌리티와 따로 지속 시간 동안 남고, `RemovalTags`(그로기는 처형·사망, 기절은 그로기·처형·사망)로 지워집니다. 두 어빌리티 모두 움찔을 끊고 비틀거리는 모션을 재생하지만, 다른 피격 반응(넉다운·넉업·가드 밀림) 중에는 발동이 막히고 엔진은 막혔던 태그 트리거를 다시 시도하지 않습니다. 이때와 피격 반응 몽타주가 모션을 끊어 어빌리티가 취소된 때에도 효과는 이어지며, 피격 반응 뒤의 자세는 ABP가 보여 줍니다. 기절의 머리 위 별 VFX(`GameplayCue.Stun`)는 `Stun` 효과의 `GameplayCues`로 연결되어 피격 반응 중에도 유지되고 효과가 지워지면 함께 사라집니다.
- 플레이어 입력은 부모 피격 상태가 있으면 공중의 기본 공격까지 막습니다. 선입력은 상태가 해제된 다음 틱에 재검사해, 재발동 중 태그가 잠시 빠지는 순간에 실행하지 않습니다.
- `ST_Enemy`의 피격 반응 상태는 움찔과 다른 반응을 함께 다루며 `WaitReaction` Task로 종료를 기다린 뒤 간격 지키기로 갑니다. 반응이 끝났을 때 후딜레이가 없고 쓸 수 있는 패턴이 있으면, 간격 지키기가 첫 틱에 바로 패턴 실행으로 넘깁니다. 페이즈 전환 조건은 패턴 실행보다 먼저 확인합니다. 패턴 실행 상태(일반·반응형)는 '패턴 금지'면 간격 지키기로 가며, 피격 반응·사망처럼 상위 상태에 둔 전환보다 우선순위가 낮습니다.

### 레벨 시작에서 BeginPlay까지

```mermaid
sequenceDiagram
    participant E as 엔진
    participant GM as 게임 모드
    participant P as 플레이어
    participant S as 적 스포너
    participant H as HUD
    participant B as 적(보스)
    participant AI as 적 AI 컨트롤러
    E->>GM: 플레이어 참가(PostLogin)
    GM->>P: 스폰(데이터 연결),<br>빙의
    P->>P: 무기 컴포넌트 찾기<br>PossessedBy: 입력 매핑,<br>ASC 액터 정보 갱신<br>SetupPlayerInputComponent
    GM->>H: HUD 레이어에 열기
    H->>P: 스탯·컷신 태그·<br>어빌리티 부여와 커밋 구독
    H->>H: 전투 서브시스템의 전투 중인 적,<br>게임 스테이트의 스테이지 결과<br>변경 구독
    E->>GM: StartPlay
    E->>S: BeginPlay
    S->>S: 적 클래스<br>비동기 읽기 요청
    E->>P: BeginPlay
    GM->>S: 읽는 중인 스포너의<br>생성 미루기(HoldSpawn)
    GM->>GM: 읽는 중인 스포너가 있으면<br>로딩 화면 열기
    S->>S: 이어서 그 종류의<br>어빌리티 에셋 미리 읽기
    S->>GM: OnLoadFinished
    GM->>S: 모든 스포너가 읽기를 마치면<br>ReleaseSpawn
    S->>B: 지연 생성,<br>정찰 경로·그룹 주기
    B->>B: 데이터 연결,<br>처음 위치·방향 기록
    B->>AI: SpawnDefaultController<br>(AutoPossessAI)
    AI->>B: 빙의, PossessedBy:<br>ASC 액터 정보 갱신
    AI->>AI: OnPossess:<br>기본 공격 시작 이벤트 구독,<br>적 캐릭터 기본값의<br>AIStateTree 시작 (비전투)
    B->>B: 무기 컴포넌트 찾기,<br>BeginPlay
    GM->>GM: 로딩 화면 닫기
    Note over AI: 시야로 플레이어를 알아차리면<br>전투 진입(전투 서브시스템에 등록)
```

### 캐릭터 BeginPlay

```mermaid
sequenceDiagram
    participant C as AAgCharacterBase
    participant ASC as 캐릭터 ASC
    participant D as 캐릭터 데이터
    C->>ASC: MOV 변화, 히트스톱·캐릭터 통과 태그, 사망 이벤트 구독
    C->>D: 스탯 초기값
    C->>ASC: 스탯 기본값(최대값 먼저), MOV 반영
    C->>D: 어빌리티 ID 목록<br>(정의는 Abilities.json)
    C->>ASC: 어빌리티 부여
    C->>D: 시작 효과 ID 목록<br>(정의는 Effects.json)
    C->>ASC: GameplayEffect 적용<br>(리젠)
    C->>C: 루트 모션 자르기 연결
    Note over C,D: 플레이어: 시간 정지 태그 구독, 어빌리티 시작, 상태 태그 구독, 락온 회전 방식, 착용 효과 걸기, HP를 MaxHP로<br>적: 그로기 이벤트·태그, 어빌리티 끝 구독
```

### 어빌리티 실행

```mermaid
sequenceDiagram
    participant I as 입력·AI
    participant ASC as 캐릭터 ASC
    participant A as UAgGameplayAbility
    participant M as 재생 Task
    participant T as 구간 Task
    I->>ASC: 발동 요청(입력, 패턴,<br>이벤트·태그 트리거)
    ASC->>A: CanActivateAbility<br>부여 당시 태그·발동 조건 비교,<br>태그·비용·쿨다운·필수 대상
    ASC->>A: ActivateAbility
    A->>A: 정의를 Definition에 복사,<br>대상 찾기, CommitAbility<br>(비용·쿨다운 효과)
    A->>A: 발동 Task(Tasks) 모두 시작
    A->>M: 정의의 Montage 사본으로<br>재생 Task 시작
    M->>M: 시작 섹션 고르기
    M->>ASC: 몽타주 재생
    M->>M: 시작 위치 판정
    loop 매 틱(몽타주가 진행된 뒤)
        M->>T: 지난 구간을 시각 순서로<br>시작·끝
    end
    T->>M: Transition
    alt 섹션 이동
        M->>T: 같은 시간표로<br>옮긴 위치에서 판정
    else 다시 재생(BlendTime)
        M->>A: 대상 다시 찾기
        M->>T: 켜진 구간 끝,<br>같은 사본으로 판정
    end
    M->>A: 재생 완료: 켜진 구간과<br>재생 Task 끝
    A->>A: End가 Tasks이고<br>남은 Task가 없으면<br>EndAbility
    Note over ASC,T: 취소(다른 어빌리티의 CancelAbilitiesWithTag, 다른 몽타주에 끊김):<br>엔진이 남은 Task를 모두 끝내고 재생 Task는 몽타주를 멈춤<br>End가 TriggerTag이면 트리거 태그가 빠질 때 엔진이 끝내고,<br>InputReleased이면 키를 뗄 때 입력 계층이 취소함
```

### GameplayEffect

효과 정의의 JSON 형식은 [데이터 로딩과 스키마](<데이터 로딩과 스키마.md>) '효과'를 따릅니다. 이 절에서는 효과를 거는 객체의 역할과, 코드가 효과를 만들고 쓰는 방법(아래 '코드가 효과를 쓰는 방법')을 정리합니다. 대미지 효과의 계산과 결과 처리는 `UAgDamageExecution`과 `UAgDamageResultGameplayEffectComponent`가, 낙하 대미지 계산은 `UAgFallDamageMagnitude`가 맡습니다. 어빌리티 비용·쿨다운은 어빌리티가, 어빌리티가 거는 효과(패리 구간, 패리·극한 회피의 보상과 회피 반격 기회)는 ApplyEffect가, 극한 회피 구간은 판정 상자와 함께 PerfectDodgeWindow Task가, 적중 충전은 HitReward Task가, 히트스톱, 가드 반격 기회(가드·패리 결과), 가드 뒤 이동 잠금과 패리 대미지는 피격 결과 처리 컴포넌트가, 그로기 효과와 PP 회복(그로기·처형 피격·페이즈 전환이 끝날 때)은 적 캐릭터가, 시작 효과, Kill과 낙하 대미지는 캐릭터가, 리젠 대기는 회복 효과의 리젠 대기 컴포넌트가, 슬로우모션은 슬로우모션 효과의 컴포넌트가 겁니다.

| 클래스 | 부모 | 역할 |
| - | - | - |
| `UAgDamageExecution` | `UGameplayEffectExecutionCalculation` | 피해(보너스 대미지 포함) 계산과 결과 태그 생성 |
| `UAgEnvironmentDamageExecution` | `UGameplayEffectExecutionCalculation` | 환경 대미지의 극한 회피·무적 판정과 고정 HP·PP 피해 출력 |
| `UAgFallDamageMagnitude` | `UGameplayModMagnitudeCalculation` | 스펙의 떨어진 높이, `CombatRules.json`의 두 높이, 대상의 MaxHP로 낙하 대미지의 HP 감소량을 계산합니다. |
| `UAgDamageResultGameplayEffectComponent` | `UGameplayEffectComponent` | 강인도·슈퍼아머·현재 상태에 따른 반응 이벤트 선택, 물리 피격, 전투 결과와 실제 반응의 GameplayCue 전달·히트스톱·타의 첫 적중 알림(`Event.AttackHit`), 패리한 공격자에게 패리 대미지(패리한 공격의 PP 배율만 담은 `Damage` 스펙, 결과 연출과 대미지 숫자 없음. 투사체는 패리 대미지 대신 되돌려 보냄, `AAgProjectile::Reflect`), 가드한 쪽의 이동 잠금(`MoveLock`). 반응 억제와 다른 적중 처리를 분리합니다. |
| `UAgGameplayCueNotify_Burst` | `UGameplayCueNotify_Burst` | 일회성 효과 재생 뒤 전투 카메라 연출을 요청합니다. 공통 정적 함수는 네 전투 태그만 처리하며 BurstLatent에서도 호출합니다. |
| `AAgGameplayCueNotify_BurstLatent` | `AGameplayCueNotify_BurstLatent` | 화면 효과(`UAgPostProcessComponent`)가 있는 일회성 큐. 화면 효과가 실제 시간으로 끝나면 회수하며, 길이는 큐의 `Duration`이고 없으면 진행 중인 슬로우모션의 길이입니다. 전투 카메라 연출도 요청합니다. |
| `AAgGameplayCueNotify_Looping` | `AGameplayCueNotify_Looping` | 지속 큐에 엔진 큐 데이터로 안 되는 칸을 더합니다. 무기에 붙이기, 나이아가라 색·값 파라미터, 두 소켓 사이에 놓기, 대상의 시간 배율 따르기(히트스톱, 시간 정지 보정), 화면 효과, 반복 실행마다 놓는 메시와 그 자리의 꺼질 때 효과입니다. |
| `UAgGameplayCueNotify_DamageFloater` | `UGameplayCueNotify_Static` | 플레이어가 준 피해의 대미지 숫자(`AAgDamageFloater`)를 띄웁니다. |
| `UAgRegenDelayGameplayEffectComponent` | `UGameplayEffectComponent` | 회복 효과의 `RegenDelay`([데이터 로딩과 스키마](<데이터 로딩과 스키마.md>) '효과'). 효과가 걸릴 때 회복하는 어트리뷰트의 변경을 구독하고 지워질 때 풉니다(엔진의 대상 태그 조건 컴포넌트가 태그 변경을 구독하는 방식). |
| `UAgSlowMotionGameplayEffectComponent` | `UGameplayEffectComponent` | 효과의 `SlowMotionSpeed`·`SlowMotionDuration`. 효과가 실행될 때 시간 서브시스템에 슬로우모션을 겁니다. |

```mermaid
classDiagram
    direction TB
    class UGameplayEffect {
        <<코드 전용 효과와 JSON 효과>>
    }
    UAgEffectSet ..> UGameplayEffect : GetEffect(EAgEffect)<br>FindEffect(효과 ID)
    UGameplayEffectExecutionCalculation <|-- UAgDamageExecution
    UGameplayEffectExecutionCalculation <|-- UAgEnvironmentDamageExecution
    UGameplayModMagnitudeCalculation <|-- UAgFallDamageMagnitude
    UGameplayEffect ..> UAgDamageExecution : Executions(Damage)
    UGameplayEffect ..> UAgEnvironmentDamageExecution : Executions(EnvironmentDamage)
    UGameplayEffect ..> UAgFallDamageMagnitude : Modifiers(FallDamage의 HP)
    UGameplayEffectComponent <|-- UAgRegenDelayGameplayEffectComponent
    UGameplayEffect *-- UAgRegenDelayGameplayEffectComponent : GEComponents(RegenDelay)
    UAgRegenDelayGameplayEffectComponent ..> UGameplayEffect : 대기 효과
    UGameplayEffectComponent <|-- UAgSlowMotionGameplayEffectComponent
    UGameplayEffect *-- UAgSlowMotionGameplayEffectComponent : GEComponents(SlowMotionDuration)
    UAgAbilitySystemComponent ..> UAgEffectSet : GetEffect
    UAgGameplayAbility ..> UAgAbilitySystemComponent : MakeEffectSpec(비용, 쿨다운, ApplyEffect)
    UAgDamageResultGameplayEffectComponent ..> UAgAbilitySystemComponent : MakeEffectSpec(히트스톱, 패리 대미지)
    UAgDamageResultGameplayEffectComponent ..> UAgGameplayAbility : 패리·극한 회피·첫 적중 이벤트
    UGameplayCueNotify_Burst <|-- UAgGameplayCueNotify_Burst
    UAgDamageResultGameplayEffectComponent ..> UAgGameplayCueNotify_Burst : 엔진 GameplayCue 전달
    AAgGameplayCueNotify_BurstLatent ..> UAgGameplayCueNotify_Burst : PlayCombatCameraReactions
    UAgGameplayCueNotify_Burst ..> AAgPlayerCameraManager : PlayCameraReaction
    AAgEnemyCharacter ..> UGameplayEffect : Groggy(Event.Groggy),<br>PPRefill(그로기·처형 피격 끝, 페이즈 전환 끝)
    AAgCharacterBase ..> UGameplayEffect : 시작 효과, Kill, FallDamage, EnvironmentDamage
```

전투 연출은 `GameplayCue.Hit`·`GameplayCue.Guard`·`GameplayCue.Parry`·`GameplayCue.PerfectDodge`로 전달합니다. `GC_Hit`·`GC_Guard`·`GC_PerfectDodge`는 `UAgGameplayCueNotify_Burst`, `GC_Parry`는 `AAgGameplayCueNotify_BurstLatent`를 사용합니다. 각 Cue가 기존 이펙트·소리·포스트프로세스 실행 뒤 공통 `PlayCombatCameraReactions`를 호출하고, `OriginalTag`로 결과를 구분합니다. `IsOverride=true`이며 부모 Cue 전파는 사용하지 않습니다. 스펙 태그는 `AggregatedSourceTags`, 이번 타격의 실제 반응은 `AggregatedTargetTags`로 전달해 이전 타격의 상태와 구별합니다. 카메라 수치와 셰이크 참조는 `Camera.json`에서 읽습니다.

#### 코드가 효과를 쓰는 방법

- `EAgEffect`는 코드가 지정해 사용하는 효과(`Damage`, `Resource`, `Cooldown`, `Kill`, `Hitstop`, `PPRefill`, `FallDamage`, `EnvironmentDamage`)입니다. 효과 세트(`UAgEffectSet`)가 처음 값을 받을 때 값마다 `AgEffectData::MakeNativeEffect`로 한 번 만들어 `NativeEffects`에 UPROPERTY로 보관하며, JSON 재로딩 대상에서 제외합니다. 효과별 GE 클래스는 만들지 않습니다.
- `UAgEffectSet::GetEffect(EAgEffect)`는 `NativeEffects`에서 찾습니다.
- `UAgEffectSet::FindEffect(FName)`와 `DataId = "Effects"` 검증은 JSON 효과만 대상으로 합니다. 두 저장소는 서로 덮어쓰지 않습니다. 어빌리티가 아닌 코드가 JSON 효과를 거는 곳(피격 결과 처리 컴포넌트의 `GuardCounterChance`·`MoveLock`, 적 캐릭터의 `Groggy`)은 효과 ID를 그 파일의 상수로 둡니다.
- 코드 전용 효과의 구성은 아래 표를 따릅니다. 구성 뒤 `OnGameplayEffectChanged`로 컴포넌트의 태그를 모읍니다. 적용할 때마다 새 스펙을 만들고, 스펙에만 공격 값·비용·쿨다운 시간·히트스톱 시간을 넣습니다.

| 효과 | 코드에서 고정하는 구성 |
| - | - |
| `Damage` | 즉시 효과. `Effect.Damage`, `State.Dead` 대상 제외, `UAgDamageExecution`과 `UAgDamageResultGameplayEffectComponent` |
| `Resource` | 즉시 효과. MP·UP 각각에 대응하는 SetByCaller 값을 더함. 바꾸지 않는 자원도 스펙에 0을 넣음 |
| `Cooldown` | 지속 효과와 `Effect.Cooldown`. 지속 시간과 어빌리티별 출처는 적용할 스펙에 지정 |
| `Kill` | 즉시 효과. `State.Dead` 대상 제외, HP를 0으로 덮어씀 |
| `Hitstop` | 지속 효과와 `State.Hitstop` 부여. 지속 시간은 `CombatRules.json`의 `HitstopDuration`을 적용할 스펙에 지정 |
| `PPRefill` | 즉시 효과. 대상의 MaxPP를 스냅샷 없이 읽어 PP에 덮어씀 |
| `FallDamage` | 즉시 효과. `State.Dead` 대상 제외, HP에 `UAgFallDamageMagnitude`가 계산한 값을 더함. 캐릭터가 착지할 때마다 무브먼트 컴포넌트가 잰 떨어진 높이를 스펙에 넣어 겁니다 |
| `EnvironmentDamage` | 즉시 효과. `Effect.Damage`, `State.Dead` 대상 제외, `UAgEnvironmentDamageExecution`과 `UAgDamageResultGameplayEffectComponent`. 캐릭터의 `ApplyEnvironmentDamage`가 고정 HP·PP 피해와 피격 반응을 스펙·컨텍스트에 넣어 겁니다 |

- 걸 효과의 수와 종류를 데이터가 정하는 자리는 데이터의 효과 ID 목록으로 둡니다. 거는 때를 코드가 정하면, 코드는 그때 이벤트를 보내고 그 이벤트로 발동하는 어빌리티의 `ApplyEffect`가 겁니다(패리 보상은 ParryReward, 극한 회피 보상은 PerfectDodge). 패리 모션 중의 추가 패리는 실행 중인 Parry를 다시 발동하지 않으므로, 패리 보상은 Parry와 나눠 둡니다. 적중 보상은 충전량을 공격마다 골라야 해서, HitReward 어빌리티의 HitReward Task가 고른 양을 자원 효과에 넣어 겁니다. 그로기 효과는 PP·그로기 규칙의 주인인 적 캐릭터가 `Event.Groggy`를 받아 직접 겁니다.
- 걸 효과를 GE 클래스로만 받는 엔진 기능(추가 효과 컴포넌트, 실행의 조건부 효과)은 쓰지 않고 효과 ID 필드로 대신합니다. 엔진의 다른 효과 지우기 컴포넌트는 자기 자신을 GE 클래스의 기본 객체와 비교해 가려 내 실행 중에 만든 GE에서는 자기 자신을 가려 내지 못하고, 스택 방식은 정하는 함수가 에디터 전용이라, 리젠 대기는 걸린 대기 효과를 태그로 지우고 다시 겁니다.
- 데이터가 거는 효과(어빌리티 정의와 시간표의 ApplyEffect)는 효과 ID로 적습니다. 구간에 두는 효과는 `Infinite`입니다. 구간의 길이는 시간표가 정하기 때문입니다.
- `SuperArmor`는 `Infinite`와 `State.SuperArmor`만 가진 JSON 효과입니다. 현재 캐릭터의 시작 효과나 스킬·패턴에는 연결하지 않습니다. 여러 효과가 같은 상태를 부여할 때는 태그를 직접 지우지 않고 각각의 효과 핸들을 제거해 나머지 효과의 보호를 유지합니다.
- 스펙은 GE 객체로 만듭니다(ASC와 어빌리티의 `MakeEffectSpec`). 넘길 값이 없는 효과는 ASC의 `ApplyGameplayEffectToSelf`에 GE 객체를 넘깁니다. 어빌리티의 `ApplyGameplayEffectToOwner`는 받은 GE의 클래스 기본 객체로 스펙을 만들어 쓰지 않습니다.
- 스펙에 값을 넣는 일은 그 값을 가진 구조체가 맡습니다(`AddToSpec`).
- 실행 중에 만든 GE는 모두 같은 클래스라, 걸린 효과는 엔진의 GE 클래스 기준 조회 대신 효과의 `AssetTags`나 부여 태그로 찾습니다.
