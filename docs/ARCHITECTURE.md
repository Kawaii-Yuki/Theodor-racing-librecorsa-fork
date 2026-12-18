# UE5 차량 시뮬레이터 아키텍처 (초안 0)
기준: 70b4bf7fb42e410c91782687f49af1bb3ae0161b. 조사된 파일 및 주석을 바탕으로 작성한 설계안이며, 구현·성능 측정 완료를 의미하지 않는다.

## 확인한 원본 구조
| 경로 (src/lib/sim 기준) | 역할 |
|---|---|
| f12026-car/VehiclePhysics.ts | 6DOF 강체, 스프렁/언스프렁 시스템, 접지·타이어·파워트레인. Three.js 직접 의존 |
| f12026-car/F12026CarSim.ts | SimulatorCar 래퍼, 제어입력·텔레메트리·트랙 통합 |
| f12026-car/ContactPatch.ts | 바퀴당 5점 노면 샘플을 접촉 높이/법선으로 결합 |
| f12026-car/TrackColliderQuery.ts | Three.js 트랙 콜라이더, XZ 삼각형 격자, 지면/재질 |
| f12026-car/brush-tyre.ts, tyre-slip.ts, tyre-pressure.ts, wet-tyres.ts | 타이어 계열, 슬립·압력·젖은 노면 |
| suspension-kinematics.ts | 더블 위시본 3D 하드포인트, 조향/캠버·롤센터 |
| runtime/sim-protocol.ts, sim-runtime.ts, sim-worker.ts | 순수 메시지 계약, 4ms 워커 스케줄링, 렌더 분리 |
| lut.ts, auto-gearbox.ts, brake-physics.ts, aero-wake.ts | 보간·변속·제동·공력 후보 |
M1.1 정적 코드 분석으로 F12026CarSim 경로의 250Hz(4ms) 런타임 → 500Hz(2ms) 제어 및 VehiclePhysics outerStep → 2kHz(0.5ms) substep을 확인했다. 정상 4ms 틱당 8 substeps. Worker wake/report의 실제 주기는 wall-clock 및 누산 상태에 따라 달라진다. [상세 의존성·호출 근거 및 다음 실행 계약](M1.1_DEPENDENCIES.md). 전이 의존성 전체와 실제 수치/성능은 미검증. 기본 config 및 suspension의 LC26 데이터가 rain pack에 연결되므로 독자 데이터와 계약 분리가 선행되어야 한다.

## 제안 구조 (미생성)
- native/core/ : 표준 C++20(제안), SI, math/geometry, integrator, suspension, tyres, drivetrain, aero, state 및 ground-query 인터페이스. UE/Three.js/DOM/네트워크에 의존하지 않는다.
- native/tests/ : CMake/CTest의 단위·시나리오 테스트, 합성 구성 데이터와 TS 비교 fixture. 외부 라이브러리는 승인 후.
- native/tools/ : 작은 CLI, JSON/CSV fixture exporter, 동일 입력 replay/diff, 프로파일러. TS reference는 기준 SHA를 기록하고 독자 테스트 데이터만 사용.
- unreal/ : UE 버전 확정 후 독자 플러그인(모듈 이름 TAWVehicleDynamics 가칭). 차체 pose/입력/텔레메트리를 연결. UE는 렌더, 입력, 오디오, UI, 트랙 충돌 어댑터를 담당. UI/차량/트랙은 독자 디자인.

## 계약과 시간
Core API 가안: VehicleConfig, VehicleState, ControlInputs, GroundSample/IGroundQuery, Step(dt, input, ground), TelemetrySnapshot. 차량 정의는 질량/관성, CoG, 서스펜션 하드포인트, 타이어, 엔진 토크맵, 변속비·LSD, 공력 맵 등 데이터 구동; FF/FR/AWD 및 로터리 확장은 검증 후.
Core 고정 스텝 2ms, 서브스텝 0.5ms를 초기 참조값으로 사용하고 테스트로 확정. UE 게임/렌더 Tick에 dt를 종속시키지 않는다. 입력 버퍼, 시간 누산, catch-up 제한, pause/reset, snapshot 보간을 명시. 프레임 주기와 물리 주기를 분리하고 단일 스레드 기준 구현 후 프로파일에 따라 물리 스레드를 분리.
원본 synthetic flat track(+Z forward, +Y up, -X right)에서 UE(+X forward, +Z up, +Y right)로 위치 예시: (z,-x,y)*100(cm). 이 매핑은 반사 포함; 방향/속도/축벡터·토크·각속도·쿼터니언을 독립 검증하며 부호를 추정으로 적용하지 않는다. 중복 질량·힘 적분 방지를 위해 차량 강체 권위를 한 계층에만 둔다. Chaos 차량 솔버와 custom core의 이중 적분 금지; 충돌 impulse의 권한/타이밍을 이후 ADR로 확정.

## 검증
- 테스트 fixture: 원본 코드 SHA, 독자 설정 hash, seed, dt, 초기 상태, 입력 시퀀스, 결과 단위로 저장.
- 먼저 LUT/수학, 브러시 타이어, 하드포인트와 접촉 샘플 비교. 이후 정지 평형, 가감속, 스키드패드, 턱/요철, 저속/휠락, 프레임 분할/스텝 수렴 비교. FFB/열/마모/AI는 단계별.
- 초기 허용오차는 변수 절대/상대 + near-zero 기준을 M1에서 기준 재현성으로 설정; 실제 측정 전 숫자 정확도 주장 금지. NaN/Inf, 에너지/부호 비정상, dt 불일치 실패. 교차 플랫폼 bitwise 동일 보장하지 않음.
- 원본에서 확인된 스크립트: scripts/verify-fixed-tick.ts, verify-step-convergence.ts, verify-tyre-model.ts, verify-powertrain.ts, verify-sim-runtime.ts, lib/flat-track.ts. 전체 실행 전 개별 의존성과 외부 데이터 권리를 확인한다.

## 2026-12-18 구현 상태
- native/core/vehicle.hpp의 Vehicle이 물리 상태를 소유한다. drive.hpp, linkage.hpp, tyre.hpp, steering.hpp, mechanics.hpp가 계산을 분담한다. 게임은 session.hpp의 브러시 모델, 시험은 고정된 합성 MF 조건을 사용한다. 단일 구동축은 8회 제약 풀이, AWD는 단순 배분과 반사 관성 근사다. 건조 합성 지오메트리 전용이며 모든 차량의 범용 해석기가 아니다.
- race.hpp가 코스, 게이트, 셋업을 맡는다. unreal/의 TAWVehicleDynamics 플러그인은 실시간 입력, HUD, 절차 생성 블록과 카메라를 연결한다. 자세는 4 ms 구간 안에서 보간하고 랩 판정은 2 ms 이력을 읽는다. 열·마모와 공력은 게임용 간이 모델이다. 패키지 명세, 테스트 결과와 차단점은 PROGRESS 및 M2.5_DIAGNOSTICS 참조.

## Alpha
The UE pawn samples input. Session.advance breaks monotonic elapsed time into at most 80 ms calls to the original Clock. Commands and course crossings update at 500 Hz, wheel integration at 8 kHz. Poses and wheel angles interpolate the last 4 ms pair. The benchmark driver is separate from the visual Guide. A suspension above 10 s pauses and records dropped time.
Quay owns road bands and planar barrier response. The player uses one kinematic presentation pawn with no Chaos body integration. AlphaVisual builds meshes at runtime. Sound synthesises mono signed 16-bit PCM at 48 kHz on the game thread into a procedural sound wave. Avoid feeding render or audio decisions back into the model.
