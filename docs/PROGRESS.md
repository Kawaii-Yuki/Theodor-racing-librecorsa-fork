# 현재 진행 상태
갱신: 2026-12-18 (KST). 개발 브랜치: ue5-mit-dev. 기준: 70b4bf7fb42e410c91782687f49af1bb3ae0161b.

## M0 — 초기 설정
- 확인: 저장소 visibility=private, 관리자/쓰기 권한 정상.
- 확인: main 작업 전 HEAD 400bbf9eeb09badf263e77024d35fe62ffb5717c; 변경 금지.
- 확인: MIT 변경 전 LICENSE 원문 및 AGPL 전환 커밋의 단일 부모, 원본 저장소에서 같은 부모, main의 LICENSE 변경 이력.
- 확인: 기준 트리 4b4fb30a6fa977159ebadaa29649ae8870bd1d42, docs 및 sim 디렉터리 목록, 핵심 파일 헤더/워크플로우와 package.json.
- 이 커밋은 초기 계획 문서 6개만 추가하도록 준비. 기존 코드, 자산, LICENSE, CREDITS, main을 수정하지 않는다.
- 실행한 검증: GitHub API를 통한 파일/커밋/디렉터리 읽기. 아직 로컬 clone/npm 설치/컴파일/레퍼런스 테스트/UE 실행은 하지 않았다. 물리 정확도나 실제 성능은 미검증.

## 다음 작업: M1.1
1) 기준 ref에서 VehiclePhysics.ts, F12026CarSim.ts, F12026CarConfig.ts, ContactPatch.ts, brush-tyre.ts, suspension-kinematics.ts, runtime/sim-protocol.ts, sim-runtime.ts의 imports 및 호출 경로만 수집.
2) 순수 타입·수학 / Three.js math·geometry / 브라우저·트랙 / 외부 데이터 의존으로 분류하고 최소 이식 그래프 작성.
3) 250Hz worker·500Hz physics·2kHz substep 실제 호출을 검증하고 문서에 근거 경로/함수 기록. 코드는 아직 바꾸지 않는다.
4) 다음 단계에 필요한 정확한 실행 명령·최소 테스트를 기록. 모든 자산·외부 계수는 allowlist 전까지 제외.

## 차단 및 주의
- UE 버전, 컴파일러/환경, 제품명, 독자 차량 데이터, 출시 범위 미확정.
- 원본의 몇몇 physics config/tyre curve는 별도 권리. 원본 hosted assets, 배포 스크립트, 외부 AI review를 실행하지 않는다.
- 모델별 분담은 수동 인계. 자동 스케줄링이나 사용량 예약 미설정.
- 후속 작업은 날짜 / 작업 ID / 변경 파일 / 명령·결과 / 미검증 항목 / 다음 작업 / 차단 사유를 추가.
