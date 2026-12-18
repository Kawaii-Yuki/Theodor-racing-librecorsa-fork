# 단계별 로드맵
상태는 docs/PROGRESS.md에서 관리한다. 작업마다 작은 커밋, 측정 가능한 종료 기준, 실패 기록. M0 및 M1.1 정적 조사를 완료했으며 M1.2 합성 차량 실행 및 M1.3 기준 기록 완료. M2.1–4 부분 검증, M2.5 휠 속도·FFB 비교 실패. M3 UE 소스 작성, M4–5 독립 주행 검증, M6 로컬 소스 감사 진행. UE 빌드·패키징 미검증.

| ID | 작업 | 완료 조건 |
|---|---|---|
| M0 | MIT 기준 검증 및 개발 준비 | 기준 SHA/라이선스 증거, 독립 브랜치, 6개 인계 문서, main 보존 |
| M1.1 (완료: 정적) | 핵심 의존성 조사 | 최소 물리 파일 import 그래프, 순수 수학/Three.js/외부 데이터 분류, 실제 250/500/2000Hz 호출 경로 기록 |
| M1.2 | 실행 가능 참조 구성 | Node 24 및 lockfile 확인, 독자 합성 차량과 flat ground, 1개 headless 재현/결과 기록; 없으면 차단 명시 |
| M1.3 | parity 계약 | 버전/seed/단위/초기상태 명세, fixture+허용오차 측정, 기준 결과 재현 |
| M2.1 | 독립 C++ 코어 골격 | CMake/CTest, Vec/Quat/LUT, 좌표·단위·정규화 테스트 |
| M2.2 | 접지·서스펜션 | GroundQuery plane/step, 5점 접촉, hardpoint sweep/부호·평형 비교 |
| M2.3 | 타이어 | 순수/combined slip, 하중 변화, 저속/휠락 parity; 열/마모 나중에 |
| M2.4 | 파워트레인·브레이크 | 토크맵/기어/LSD/제동, 합성 FF/FR/AWD, 에너지 및 단위 체크 |
| M2.5 | 차체·공력 통합 | 6DOF, 고정 스텝 및 가감속·스키드패드·턱·스텝 수렴; 측정된 기준 오차 충족 |
| M3 | UE 플러그인 | UE 버전 및 툴체인 확정 후 core 연결, 원본 자체 제작 블록형 차체 및 노면으로 구동 테스트 |
| M4 | 운전감·계측 | 입력(키보드/패드/휠)과 FFB, 텔레메트리, 열/마모·공력 확장, 성능 측정 |
| M5 | 독자 게임 | 독자 UI·오리지널 차량/트랙, 설계/셋업 에디터, AI·멀티플레이는 이후 |
| M6 | 배포 감사 | 신규/외부 코드·에셋 license allowlist, EULA 및 배포 검사, 패키징 검증 |

작업 크기: 한 작업에서 한 모듈/한 fixture만 먼저. 광범위 검색·빌드·네트워크 자동화는 필요성과 비용 검토 후. UE 실제 빌드는 엔진 설치 및 실행 가능 환경 확인 후. 사용량 잔량을 추정해 보장하지 않는다.

## Playable Alpha milestone
Local Win64 time trial and 8 kHz regression suite delivered. Next profile a foreground run without competing games and test bindings, clutch and audible balance on hardware. Future work includes true glazing and instrument materials, independent structure collision, improved low-grip guidance, persistent setup profiles and a wheel backend. M6 remains local only.
