# 현재 진행 상태
갱신: 2026-12-18 (KST). 개발 브랜치: ue5-mit-dev. 기준: 70b4bf7fb42e410c91782687f49af1bb3ae0161b.

## M0 — 초기 설정
- 확인: 저장소 visibility=private, 관리자/쓰기 권한 정상.
- 확인: main 작업 전 HEAD 400bbf9eeb09badf263e77024d35fe62ffb5717c; 변경 금지.
- 확인: MIT 변경 전 LICENSE 원문 및 AGPL 전환 커밋의 단일 부모, 원본 저장소에서 같은 부모, main의 LICENSE 변경 이력.
- 확인: 기준 트리 4b4fb30a6fa977159ebadaa29649ae8870bd1d42, docs 및 sim 디렉터리 목록, 핵심 파일 헤더/워크플로우와 package.json.
- 이 커밋은 초기 계획 문서 6개만 추가하도록 준비. 기존 코드, 자산, LICENSE, CREDITS, main을 수정하지 않는다.
- 실행한 검증: GitHub API를 통한 파일/커밋/디렉터리 읽기. 아직 로컬 clone/npm 설치/컴파일/레퍼런스 테스트/UE 실행은 하지 않았다. 물리 정확도나 실제 성능은 미검증.

## M1.1 — 물리 의존성 및 호출 주기 분석 (완료: 정적 조사)
- 날짜: 2026-12-18 KST. 작업 시작 HEAD 6865a64ac6094e919b5afdfae8d21013b8307bfb, 분석 소스는 MIT 기준 SHA로 한정.
- 변경 파일: docs/M1.1_DEPENDENCIES.md (상세 근거), docs/ARCHITECTURE.md, docs/PROGRESS.md, docs/ROADMAP.md. 문서만 변경.
- 검증: GitHub API로 branch ref, commit/tree 및 기준 핵심 소스 imports/함수·관련 스크립트 읽기. 250Hz runtime → 500Hz 제어 & outer step → 2kHz substep 확인(F12026CarSim 경로). 정상 4ms 틱당 8 substeps. 제한 및 FFB/입력 edge 처리 기록.
- 확인: config 및 suspension 기본값이 외부 rain pack·데이터에 연결됨. 전체 transitive graph/권리 검증은 미완료이며 제한 데이터 사용 금지.
- 미실행: clone/install, build, verify scripts, 수치·성능 테스트, UE, hosted assets, 외부 AI/유료 서비스. 테스트 PASS를 주장하지 않음.

## 다음 작업: M1.2
- [M1.1 분석](M1.1_DEPENDENCIES.md) §4의 순서와 차단 조건에 따라 Node 24/lockfile/Actions 확인 및 독자 합성 차량·flat ground로 한 개의 offline headless reference fixture 준비.
- 기존 registry, restricted data import/hosted runner 피하기. 안전한 의존성 분리 필요 시 기록하고 차단된 실행은 하지 않는다. 정확한 실행 명령 후보와 최소 검증은 분석 문서 참조.
- M1.2 미착수. 사용자 승인 범위를 넘어 구현/실행하지 않음.

## 차단 및 주의
- UE 버전, 컴파일러/환경, 제품명, 독자 차량 데이터, 출시 범위 미확정.
- 원본의 몇몇 physics config/tyre curve는 별도 권리. 원본 hosted assets, 배포 스크립트, 외부 AI review를 실행하지 않는다.
- 모델별 분담은 수동 인계. 자동 스케줄링이나 사용량 예약 미설정.
- 후속 작업은 날짜 / 작업 ID / 변경 파일 / 명령·결과 / 미검증 항목 / 다음 작업 / 차단 사유를 추가.
