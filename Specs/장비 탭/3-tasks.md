# 장비 탭 작업 태스크

- [x] 1. `UAgCombatSubsystem::HasCombatants`
- [x] 2. `UAgItemDetail`: `SetItem`의 착용 여부, `EquippedText`. `UAgInventoryTab`이 `IsEquipped`를 넘김
- [x] 3. `UAgEquipmentSlotEntry`·`UAgEquipmentSlot`·`UAgAccessoryRow` (필요하면 `UAgButton::SetButtonText`)
- [x] 4. `UAgEquipmentTab`: 켜질 때 초기화, 슬롯 선택과 상세, 전투 중 버튼 끄기, 목록 열기·닫기, 착용·교체·해제, 목록이 열린 동안의 Esc 바인딩, 꺼질 때 취소
- [x] 5. 빌드, 포맷 검사(`Scripts/FormatCpp.ps1`)
- [x] 6. 문구 표 10줄
- [x] 7. 위젯 에셋: `WBP_ItemDetail`에 `EquippedText`, 새 `WBP_EquipmentSlot`·`WBP_AccessoryRow`·`WBP_EquipmentTab`(Spec '배치' 수치), `WBP_PauseMenu` 탭 목록과 기본 탭 번호. `WBP_Button` 스타일의 Disabled 모양 확인
- [x] 8. 시나리오 테스트(테스트 창): Spec 완료 조건 1~7. 전투 중은 시뮬레이션 룸의 적을 전투에 넣어 확인, 불러오기는 타이틀 → Continue. 회귀 시나리오 `equipment_tab.py` 추가, 기존 회귀(`equipment.py`, 일시정지 메뉴·Inventory 관련) 실행. 화면 스크린샷으로 배치 확인
- [x] 9. `4-test.md` 기록
