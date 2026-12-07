# 장비 아이템 작업 태스크

- [x] 1. `EAgItemCategory::Equipment`, `FAgItemData::Effect`, 로드 때 효과 ID 검증
- [x] 2. `Effects.json` 착용 효과 2개, `Items.json` 장신구 2종, 문구 표 5줄
- [x] 3. `UAgAttributeSet::PostAttributeChange`: 최대값이 줄면 현재 값의 기본값을 자름
- [x] 4. `UAgInventoryComponent`: 슬롯, `Equip`·`Unequip`·`ApplyEquipment`, 보유 수 0이면 해제, 저장 읽기·정리
- [x] 5. `UAgSaveGame::EquippedItems`, `UAgSaveSubsystem` 읽기·쓰기
- [x] 6. `AAgPlayerCharacter::BeginPlay`에서 착용 효과 걸기와 HP 채우기
- [x] 7. 치트 `AgEquipItem`·`AgUnequipItem`, `DefaultInput.ini` 자동완성 줄
- [x] 8. 빌드, 포맷 검사(`Scripts/FormatCpp.ps1`)
- [x] 9. 시나리오 테스트(테스트 창): Spec 완료 조건 1~5, 상자에서 얻기는 시나리오가 임시 상자를 놓아 확인. 회귀 시나리오 `equipment.py` 추가, 기존 회귀 실행
- [x] 10. `4-test.md` 기록
