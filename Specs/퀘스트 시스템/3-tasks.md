# 퀘스트 시스템 작업 태스크

- [x] 1. `1-spec.md`에 조건·액션·결과를 여러 개 쓰는 규칙, 저장 액션, 저장과 잠금 풀기의 자리 규칙 추가 (2-plan 4절)
- [x] 2. `Quests.json`과 `UAgQuestSet`, `UAgQuestSubsystem`: 조건·액션·결과 배열과 종류, 만족한 조건 기억, 액션 순서 진행, 종류마다의 처리, 저장된 완료 읽기
- [x] 3. 잠금 문: 퀘스트 ID를 목록에서 고르기, `UnlockQuestCondition`에서 저장 빼기, `lock_door_conditions.py` 맞추기
- [x] 4. 적 스포너: `WaveId`, 미리 읽기와 생성 나누기, 겹친 캐릭터 밀어내기, 등장 큐
- [x] 5. 적 캐릭터와 AI 컨트롤러: 웨이브의 적은 항상 인식
- [x] 6. `AAgWaveDevice`와 문구
- [x] 7. 게임 모드: 휴식할 때 퀘스트 되돌리기
- [x] 8. `Quests.json` 검사와 맵 검사 경고
- [x] 9. 포맷 검사와 빌드
- [x] 10. 에셋: `BP_WaveDevice`, `GC_EnemyAppear`
- [x] 11. 시나리오 테스트: 1-spec의 완료 조건 14개와 아래 경계 상황, 결과는 `4-test.md`
  - 나타나는 순간 AI의 전투 진입과 락온
  - 한 퀘스트 안의 웨이브 이어짐과 여러 퀘스트의 이어짐
  - 마지막 두 적의 동시 사망, 처형으로 끝난 웨이브
  - 벽 옆과 적 여럿 사이에서 밀어내기
  - 웨이브 사이의 모든 프레임에서 가두는 문이 닫혀 있는지
- [x] 12. 회귀: `lock_door_conditions`, `lock_door_blocking`, `checkpoint_rest`, `checkpoint_rest_combat`, `enemy_group_kill`, `train`, `interaction_gate`, `interaction_chest`
- [ ] 13. 기획 의도 확인 뒤 정본 동기화, `Specs/퀘스트 시스템` 삭제

레벨 배치(놀이동산 등)는 이 작업에 넣지 않고 기획자가 합니다.
