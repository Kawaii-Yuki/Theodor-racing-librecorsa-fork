# 기술적 의사결정 기록 (ADR)
2026-12-18. 아래는 초기 제안·채택된 개발 방침으로 실제 구현 검증과 구분한다.

## ADR-001: MIT 기준 분기 (채택)
기준 70b4bf7fb42e410c91782687f49af1bb3ae0161b를 선택. AGPL 전환 59956f5f45aff41654d14464e289ad7758bc10af 이후 main은 보존; cherry-pick/merge 금지. 이유: 저작권 고지와 허가된 코드 범위 안에서 독자 개발·향후 배포 선택지 확보. 별도 데이터 감사 필수.

## ADR-002: standalone C++ core 우선 (초기 채택)
UE/Chaos 직접 구현 대신 engine-agnostic C++와 headless 검증 후 어댑터를 작성. 이식 실패를 작은 단위로 찾을 수 있으며 렌더 프레임과 물리 시간을 분리한다. 비용: 자체 충돌 계약 및 변환 검증 필요. C++20/CMake는 제안이며 컴파일러 확인 후 확정.

## ADR-003: 원본 모델 수치 검증 후 개선 (초기 채택)
기존 고정 스텝과 모델 계산식을 재현하는 테스트를 먼저 만들고, 이후 독자 설계 확장. UI, 차량·서킷 외형, 사운드 등은 독자 제작. 외부 자산을 재사용하지 않고 합성 테스트 구성/노면을 우선. 실차와의 정확도는 별개 검증.

## ADR-004: 저비용 작업 단위 및 인계 (채택)
좁은 의존성 탐색, 경량 모델 기본, focused tests, 작은 커밋, PROGRESS로 상태 공유. 고비용 모델 호출은 사용자 의사 및 가용 한도에 따르며 자동 사용량 보장이나 장시간 반복 작업을 하지 않는다.

## ADR-005: 외부 CI/서비스 차단 (초기 채택)
기준에 .github/workflows/claude-review.yml(외부 API 키 사용 시 비용), deploy-pages.yml(main/master push 또는 수동 배포)이 있다. 자동 리뷰/원본 배포/호스팅 API를 켜지 않는다. 지금은 문서 변경만, 워크플로우 파일 손대지 않음. 첫 코드 push 이전 저장소 Actions 상태 확인 및 로컬/안전한 CI 구성 결정. 별도 승인 없이 repo 전체 설정 변경 금지.

## ADR-006 — M2.5 local comparison (2026-12-18)
Dry synthetic 1200 kg development probe. One C++ authority, body angular rates in local axes, world vertical hub states, 4 ms clock with two 2 ms ticks and four 0.5 ms substeps each. Frame time above 100 ms is recorded and discarded. Disabled aero area for wingless reference. Steering bump LUT from paired travel is an approximation. Use normalised substep mean for comparison only. Never route this signal to hardware. Provisional engineering gates (position .05 m, speed vector .1 m/s, attitude .01 rad, spin 1 rad/s, normalised FFB .5) set for failure discovery, no claim of physical accuracy. Reassess against component data before adoption. No broadening to pass.

## ADR-007 — 수치 민감도와 게임 실행 분리
원래 full_parity를 필수 실패 게이트로 유지한다. 추가 대조군은 falloff_level 한 항목만 .8로 변경하고 별도 SHA256과 같은 비교기를 쓴다. 게임용 브러시 Session은 조작 및 시스템 시험용으로 한정한다. 외부 장치 출력은 연결하지 않는다. 실시간 차량은 입력·포즈를 로컬에서만 처리한다. 반복 실패 횟수로 중단하지 않고 별도 실험과 재검증 기록을 남긴다.

## ADR-008 — 적분 프로필과 GitHub 검증
원본 4회와 추가 16회 프로필을 분리한다. 외부 500 Hz와 차량·입력·오차 한계를 유지하고 각 해상도의 TS와 C++을 대조한다. 수렴을 통과하지 못한 32회는 채택하지 않는다. 16회는 명시적 선택이며 기본 4회 수치 동등성 실패가 남는다. verify-matrix.ps1은 어느 한 프로필이라도 실패하면 실패를 보고한다. 이번 사용자 승인에 따라 비공개 포크의 ue5-mit-dev에만 fast-forward push한다. Claude workflow push 제외, job 차단과 skip ci를 사용하며 배포 workflow·main·저장소 전체 설정은 변경하지 않는다.

## Alpha timing
Long D3D12 frame gaps under contention caused both UE delta clamping and the original 100 ms per-call limit to omit time. Retain Clock and the reference session API. Add Session.advance for elapsed game time, with deterministic chunking and individual 2 ms lap crossings. Endurance compares 60 Hz and 144 Hz to two-second stalls. Frame catch-up cannot reconstruct input changes that occurred between samples.
