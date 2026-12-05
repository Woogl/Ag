# 보물상자 작업 태스크

- [x] 1. `UAgSaveGame`·`UAgSaveSubsystem`: `FAgTreasureChestItems`, `FAgDungeonProgress::Chests`, `FindChestItems`·`SetChestItems`
- [x] 2. `AAgTreasureChest`: 컴포넌트, 인스턴스 `Items`(아이템 ID 드롭다운), 안내, `Interact`, 뚜껑 틱, `BeginPlay`의 이미 연 상자 처리
- [x] 3. 문구 표에 `Interaction.OpenChest` (상자 열기 / Open Chest)
- [x] 4. 빌드, 포맷 검사
- [x] 5. `BP_TreasureChest`: 임시 몸통·뚜껑(엔진 기본 도형), 흰 구 표시, 안내 지점 1.2m, 범위 반지름 2m, `OpenTime` 1초, `InteractionText`
- [x] 6. 테스트 창에서 완료 조건 1~7, 레벨 다시 열기 확인, `4-test.md` 기록, 회귀 시나리오
- [ ] 7. 정본 동기화: 게임 플로우 '보물상자' 절, 아이템 시스템 '얻기', 플레이어 시스템, 용어집, 상호작용·데이터 로딩과 스키마('JSON 외부 데이터 위치')·캐릭터 기반 구조와 GAS, `Specs/보물상자` 삭제
