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

## M1.2 진행 중 (2026-12-18 KST)
- docs/M1.2_SMOKE.md 및 이 문서 변경. Node --version v24.24.0, package-lock v3 헤더 확인. [재현 명령과 결과](M1.2_SMOKE.md). node --permission --allow-fs-read=. --input-type=module 종료 0. 원본 brush 수식과 독자 합성 평지 모델 1초, 4ms/2ms 묶음 일치.
- 리뷰 workflow 파일은 Markdown 제외, 활성 상태 API는 404로 미확인. 코드 push 전 유료 리뷰 차단 확인 필요. 빌드, 설치, 외부 서비스 실행 없음.
- 다음 한 작업은 원본 VehiclePhysics 생성에 필요한 합성 config 및 지면 인터페이스 분리. 기본 데이터와 제한 곡선의 런타임 의존 미해결. 전체 차량 테스트와 M1.3 미착수.

## 차단 및 주의
- UE 버전, 컴파일러/환경, 제품명, 독자 차량 데이터, 출시 범위 미확정.
- 원본의 몇몇 physics config/tyre curve는 별도 권리. 원본 hosted assets, 배포 스크립트, 외부 AI review를 실행하지 않는다.
- 모델별 분담은 수동 인계. 자동 스케줄링이나 사용량 예약 미설정.
- 후속 작업은 날짜 / 작업 ID / 변경 파일 / 명령·결과 / 미검증 항목 / 다음 작업 / 차단 사유를 추가.

## M1.2 추가 검증 2026-12-18 KST
- docs/M1.2_CONTACT.md와 docs/PROGRESS.md 변경. [실행 명령 및 결과](M1.2_CONTACT.md). Node 24 권한 제한 모드에서 독자 4륜 직진 모델과 원본 접지·타이어 계산을 2회 실행, 종료 0 및 출력 일치. M1.3용 단위·입력·해시·간격별 차이 기록.
- Node require.resolve('three') 실패, npm cache에 three 없음. 전체 원본 차량, UE 및 빌드 미실행. 기존 리뷰 설정을 유지해 문서만 커밋.
- 다음 M1.2 작업은 Three.js 의존성과 기본 config 데이터를 분리한 VehiclePhysics 참조 구성. 전체 차량과 C++ parity 미완료.

## 2026-12-18 — 합성 직진 비교기 준비
- native/README.md, native/tests/reference.mjs, native/core/straight.hpp, native/tests/parity.cpp, native/CMakeLists.txt 및 이 문서. M1.2 합성 참조를 실행 파일로 분리하고 M1.3 및 M2의 직진 비교 골격을 먼저 준비함. 전체 단계 완료 처리 없음.
- Node 24.24.0에서 node --permission --allow-fs-read=. native/tests/reference.mjs --csv 실행 성공. 해시 일치 및 500행 확인. stripTypeScriptTypes 실험 경고. g++ -std=c++20 -Wall -Wextra -pedantic -fsyntax-only native/tests/parity.cpp 성공. 빌드/링크/CTest/UE 미실행. CMake 미설치.
- 외부 리뷰 방지용 [skip ci] 커밋 사용. 향후 코드 push도 유료 호출 방지 필요. 워크플로 설정 변경 없음.
- 다음은 M1.2 전체 차량 설정과 데이터 의존 분리. 빌드 허용 후 native/README.md의 비교 및 실패 경로 검사 필요. C++ 결과 및 허용오차 미검증.

## 2026-12-18 KST M1.2 / M1.3 — full synthetic baseline
- Local sparse clone ue5-mit-dev d4dd4a9, LICENSE blob verified. native/tests/{full.mjs,sources.json} pin LF-normalised sources before stripping. Node 24.12.0 (experimental transform), lock v3 Three 0.187.0 MIT npm pack SHA512 checked, extract only package/build/three.core.js and LICENSE beside checkout. No npm scripts. Exclude config defaults, rain pack, imported and fallback suspension tables in memory. Explicit eight-point geometry. Dry only, no walls, wings, ERS output or external car data.
- Run node --permission --allow-fs-read=. --allow-fs-read=../package/build/three.core.js native/tests/full.mjs --csv > ../build/full.csv. 1000 x 2ms after reset(0,0,0,10), no RNG, +Z forward +Y up +X left. throttle .4 for 500 ticks, steer right .08 for 250, brake .35 for 250. CSV position m, velocity m/s, quaternion xyzw, LF RF LR RR rad/s, FFB normalised (kingpin Nm / 600, clipped per substep). Config SHA256 076dff31af93bac7609b9a60ca2d2eeec54563e1fd74dae06a2f14fe9cf1cbab. Repeated same Node trace SHA256 70cc2ae2bfba5a39095b06f19cf3c73ea2e346267c0d532c448cd0ff08fa86e2, sanity and finiteness passed. Phase end vz 11.395326, 10.978240, 9.737971. Exact digest only for this runtime.
- CMake 4.5.1 Ninja Clang 23.1.8 LLVM-MinGW Release. native/README.md commands with ../build replacing out, -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=Release. CTest straight 500 ticks max abs 0, retain 1e-9 + 1e-10 |ref| floating margin for straight only. Changed first speed to 123 exits 1, 499 rows exits 2. Full vehicle C++ tolerance uncalibrated. Next M2.1. UE editor absent from scanned drives.

## 2026-12-18 M2.1–3 component trials
- native/core/{mechanics,sweep}.hpp, native/tests/{components.cpp,full.mjs}, native/CMakeLists.txt. Same Node command with --components instead of --csv, keep lines matching ^[KTP] followed by space in ../build/parts.txt. CMake build and ctest --test-dir ../build -V 2/2. UE reflection quaternion, normalisation, LUT clamp, missing centre, 4 ramp/step patches max error 0, 18 dry slips including lock max normalised error 2.22e-16 at 3000 N. Synthetic load law only sign/scale checks.
- Synthetic eight-point TS paired bump sweep at 0 steer and .306 m radius generated sweep.hpp every 10 mm. 33 points including withheld 5 mm midpoints max camber/toe/roll height errors 4.029e-5 rad, 3.106e-5 rad, .001486 m. Limited LUT, no general asymmetric 3D solver. Next M2.4 drive and brake energy trials.

## 2026-12-18 M2.4
- native/core/drive.hpp and tests/drive.cpp, native/CMakeLists.txt. Independent synthetic 5-speed, crank Nm LUT per 1000 rpm, auto shifts, torque split, capped speed bias, brake impulse. CMake build + CTest 3/3, FF FR AWD torque conservation, bias dissipation, power bound at one speed set, shift cut/downshift and no brake reversal. No dynamic clutch or reference differential equivalence. Next M2.5.

## 2026-12-18 KST M2.5 — STOP / handoff after second full parity failure
- Files native/core/{vehicle,drive}.hpp, native/tests/{trial.cpp,fixtures.ps1,full.mjs}, native/CMakeLists.txt, native/README.md, docs/{PROGRESS,ROADMAP,DECISIONS,LICENSE_AUDIT}. Repro from repository root in PowerShell 7 with ../llvm-mingw-20261215-ucrt-x86_64/bin, ../cmake-4.5.1-windows-x86_64/bin and .. (Ninja) on PATH.
  1. cmake -S native -B ../build -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=Release
  2. & ./native/tests/fixtures.ps1
  3. cmake --build ../build
  4. ctest --test-dir ../build --output-on-failure
- First standalone trial.exe ../build/full.csv exited 6. Max position .299212 m, velocity .360502 m/s, attitude .00919471 rad, spin 2.07562 rad/s. FFB comparison invalid due to Nm vs normalised. Corrected unit, unloaded rolling radius minus deflection/3, reflected crank inertia, overrun efficiency, brake demand credit and wingless drag. No threshold relaxation.
- Second run built successfully. CTest 4/5. straight, components, drive, scenarios passed. Static rest, air, acceleration/braking, 40 mm unilateral kerb peak 8888 N, steady input yaw rate -.23645 rad/s, frame accumulator, endpoint differences .000631 m then .000316 m at 1/.5/.25 ms. full_parity FAILED maxima .0948906 m, .22259 m/s, .00864828 rad, 1.46243 rad/s, 1.08048 normalised FFB. Only attitude within provisional gates. At 1s C++ vz 11.4131 vs 11.3953. At 2s 9.84714 vs 9.73797. Do not mark M2 complete.
- AGENTS two-failure handoff. Next single task for successor: isolate steering onset ticks 490–550 with per-wheel Fx/Fy, loaded radius, twist, Mz and kingpin moment in both traces. C++ uses a constant trail proxy, missing full kinematics, gyro and twist. Evaluate residuals before changing parameters. Other gaps include low-speed coupling, dynamic clutch, brake temperature and asymmetric suspension. M3–M6 unstarted, no UE editor found in scan, no UE build, FFB hardware, performance, game, package or EULA verification. Local only, no push.

## 2026-12-18 M2.5 isolate steering torque and trace release
Explicit user override removes retry cap in AGENTS.md. full.mjs --trace via fixtures.ps1 exports front pair per substep after reset. steering.cpp + steering.hpp Release replay 8000 samples max errors kingpin 1.7053e-13, pneumatic 0, twist 2.70006e-13 Nm. Same input replay, not coupled parity. Reset TS Y=.479475256 vs C++ .48 m, initial TS pitch quaternion x=.00136530 vs 0 after TS pins 1200 substeps on microtexture. First LF at 0.5 ms TS Fx/Fy/Fz -4.872/-1284.911/3318.595 N vs legacy 0/0/2943. Mz 43.139, twist 235.470, kingpin 276.274 Nm. First diff precedes steering. Inward LF -1 RF +1. TS takes local axis dot (contact arm cross force + normal Mz + forward Mx), not fixed trail. Implicit slip before drive, torque before pose. Full fixture selects MF, falloff=1 gives C=1.0001, stiffness 170370424 N at first LF. Next couple and measure.

## 2026-12-18 M2.5 couple tyre torque and rolling settle
native/core/{vehicle,tyre,drive}.hpp and tests/trial.cpp. Dry MF, implicit slips, 6-band microtexture, 1200-step pinned release, contact at road height, twist, gyro, crank kW. trial before gyro max p=.08317 v=.08580 q=.00387 spin=1.225 FFB=1.647 fail 6. After gyro and power interpolation .10465/.101396/.003873/1.24132/1.55708, convergence .0022491 → .0042545 fails 5. Drive test exit 0. Preserve failure, continue independent UE adapter. Remaining suspension links and speed constraints approximate.

## 2026-12-18 M3 add UE5 sandbox host and procedural geometry
unreal/ game and editor targets, runtime plugin, generated blocks, camera and keyboard, analytic plane authority. PowerShell JSON parse and include path resolution only. UE version unspecified. No SDK/UHT, build, play or packaging validation. Next independent input and local measurements.

## 2026-12-18 M4 input telemetry and bounded torque preview
session.hpp, vehicle.hpp, tests/session.cpp, CMake and TAWMode. Keyboard slew, pad dead zone, wheel Blueprint injection with timeout, 512 samples, synthetic heat/wear and aero for game brush mode only. No change to full MF test. No actuator connection. session.exe exit 0 frame invariance, input limits, thermal, ring, pause. 2000 batches local Release 4ms simulated median .008 ms p99 .0115 ms, no rendering. UE/hardware untested.

## 2026-12-18 M5 add North Quay time trial and garage
race.hpp, tests/race.cpp, CMake, TAWMode. Original loop, directed gates, invalid laps, best time and setup controls. race.exe exit 0 reverse, shortcut, two valid laps, drive/body/wing bounds. Generated visual edges have no collision. UE HUD and driving unverified. Next package scope.

## 2026-12-18 M6 verify local source inventory only
native/tools/{audit.mjs,check-source.ps1}, docs/LICENSE_AUDIT.md. git archive attempted lazy fetch from sparse repo, blocked. Replaced by offline 20-path zip round trip. Same SHA256 inventory after extract, 6 negative path tests, release false. UAT, cook and executable checks unavailable. Return to M2.5.

## 2026-12-18 M2.5 solve independent links and coupled brake clutch differential
native/core/{drive,vehicle,linkage,tyre}.hpp, tests/{full.mjs,components.cpp,trial.cpp,fixtures.ps1}, CMake, audit.mjs. Replaced LUT in dynamics with independent wishbone and tie-rod + contact path jacking. Paired sweep 33 camber and angle checks within 1e-10. 8 impulse passes for single axle. Corrected former wingless assumption: body drag 1 and lift 1+1 required even with no wings. Failed full_parity max .00336689 m/.0223005 m/s/.000617143 rad/2.06976 rad/s/1.18877 FFB. Wheel first violation tick 59, FFB 65, zero-based. run full.mjs --sensitivity: same TS adding 1e-12 m/s initial vx gives 1.88892 rad/s and 1.07717 FFB first exceeds limits 215/64. Independent .8 falloff control matched with same bounds .000107514/.000806009/.000080117/.00192653/.00008745. Original digest, thresholds and failure retained. Next review launch and UE integration.

## 2026-12-18 M3 M4 M5 verify simulated laps and interpolate poses
native/tests/lap.cpp drives without pose injection, native/tests/session.cpp interpolation checks, session.hpp, TAWMode and CMake. CTest session and physical_lap pass. Release lap.exe ../build/lap.csv FR 75.720 FF 76.494 AWD 75.452 s, <=2.161 m from centreline. Game brush model only. UE wheel blocks, fixed-tick gates, Blueprint readback not built.

## 2026-12-18 M2.5 trace settle, split shaft work and match first FFB reading
drive/vehicle/tyre.hpp, onset.cpp, sensitivity.cpp, fixtures.ps1, full.mjs, CMake. Release onset.exe ../build/settle.txt records first >1e-10 deltas. At zero-based settle step 1 rear LF-equivalent hub velocity mismatch from treating shaft force as a patch load. Split patch and hub rates with previous brake and drive torque, update dry wear at 500 Hz. First read includes pinned FFB. LF Mz delta -3.516e-8 Nm at step 1, release Y=.47947525576336 m, vx=.00012676028391605. Full limits crossed wheel tick 205 FFB 181. C++ versus itself vx+1e-12 wheel 222 FFB 64 (max 2.03516/1.3104). Control max wheel/FFB 2.558e-13/4.370e-14 vs TS. Original red. Next verify different compiler settings and source inventory.

## 2026-12-18 M3 M6 add local UE automation and UAT preflight
TAWMode.cpp and native/tools/check-ue.ps1. Added TAW.Simulation.Core UE automation test, editor compile/report validation and optional local Development archive probe. Only missing-UE_ROOT guard executed. No UE editor, driver, UAT or runtime validation. Strict Debug (-Wall -Wextra -Wpedantic -ffp-contract=off -fno-fast-math) CTest 9/10 full_parity failed with same maxima. Next verify clean source roundtrip.

## 2026-12-18 M2.5 M6 validate operation order and record remaining divergence
- docs/M2.5_DIAGNOSTICS.md, ARCHITECTURE, ROADMAP, DECISIONS, LICENSE_AUDIT, native/README, core and tests. Added ULP logging, matched linkage rotation and contact/relaxation evaluation order. Hardened CSV and quaternion checks. No reference or threshold relaxation.
- Final Release and strict Debug CMake builds, ctest --test-dir ../build -V and ctest --test-dir ../strict --output-on-failure both exit 8, 9/10. full_parity fails wheel speed 1.96519 rad/s and FFB 1.46131. Position .000859755 m, velocity .0250032 m/s, orientation .000470969 rad. Earliest LF Fx and kingpin deviations 1 ULP at first settle. First failing 2ms ticks FFB 69 and spin 203. TS and native sensitivity diagnostics independent. Control SHA256 checked. Separate physics laps pass FF FR AWD. Latest session 4ms simulation batch median .0216 ms p99 .0493 ms.
- M6 source-only roundtrip 20 files, extracted headers compiled -std=c++20 -fno-exceptions and 500-tick launch exit 0. No UE_ROOT, UE compile/play/cook and binary audit blocked. No hardware FFB, no external distribution. Next isolate V8/C++ transcendental differences on single-wheel perturbation without changing full parity. M2.5 and UE milestones remain open.

## 2026-12-18 M2.5 reproduce long horizon sensitivity with one wheel
native/tests/{full.mjs,fixtures.ps1,isolated.cpp}, CMake, docs/M2.5_DIAGNOSTICS.md. node full.mjs --isolated and isolated.exe isolated.txt. No chassis, first Fx difference 4.55e-13 N at 793, wheel >1 rad/s at 3516, peak 2.52278 rad/s. Control 1.07e-14. Diagnostic exit 0 means trace read, not parity. Release CTest rerun 9/10 exit 8. UE and binary gates open.

## 2026-12-18 Guard ue5-mit-dev against external review
Remote private fork metadata: Actions enabled, no registered workflows, no webhooks or open PR from dev, no previous dev runs. Guard Claude push and job on this branch, retain skip ci and verify remote after a single fast forward. Deployment YAML scoped to main/master. Pre-work snapshot local-snapshot-dfc122f.

## 2026-12-18 M2.5 isolate feedback instability and add independently pinned refinement
CMake, core/{tyre,vehicle}.hpp and native/tests. feedback.exe captured 5200 substeps x four corners x 17 TS/C++ channels. Tangent predicted and measured spectral radius 12.245 at 0.5 ms. Native integration enum retains original by default. Independent 16-step matched run changes TS runtime SUBSTEPS only after verifying baseline. No threshold changes. Both Debug and Release CTest original 9/10 (full_parity still fails), refined 10/10 (refined_parity replaces full_parity only in separate profile). Refined max spin 0.0108102 rad/s and FFB .030135. No claim of compatibility with original 4-step trajectory. Next document reproduction and UE prerequisites.

## 2026-12-18 Reproduce original and refined tests and document Windows UE build
native/tools/verify-matrix.ps1, README, docs/M2.5_STABILITY.md, UE5_WINDOWS.md and DECISIONS.md. Fresh Release/Debug matrices completed. 4-step original fails full_parity in both. Separate 16-step runs pass 10/10 in both. Script correctly returned an overall failure. Local 20-path source inventory checked. UE installation, build and wheel hardware not run. Next verify remote branch and Actions after approved private push. No main or deployment changes.

## 2026-12-18 Build UE 5.9 editor and instrument refined gameplay
Started at origin/ue5-mit-dev d55a870. Win64 Development TAWSandboxEditor succeeded with UE 5.9.0 CL 61469031, VS Community 18, toolset family 14.50.35717 (compiler 19.50.35741) and SDK 10.0.26100.0. Quote dotted version flags in PowerShell. Fixed generated C4309 by placing reflected components before large inline session history. Updated include order. Empty Content directory retained for directory watcher.
Refined Release and Debug CTest each passed 10/10 after rebuilding. Original 4-substep profile remains separate. Game now selects 16 substeps per 2 ms after garage start. Count actual sub() calls. Optional -TAWBenchmark uses circuit feedback driving and records elapsed frame and simulation times for 35 seconds. Editor automation and packaging results pending.

## 2026-12-18 Verify Windows package and measure 8 kHz gameplay
See UE59-RUN.md. Editor automation passed D3D12 and final NullRHI. UAT Win64 Development archive succeeded after disabling AndroidFileServer to avoid generated mobile settings. Local output matched all 41 archive file SHA-256 hashes before adding notices and instructions. Packaged game exited 0. NullRHI benchmark 240032 steps in 30.005 s with zero dropped time. Rendered game validation deferred while another game is active. No deployment.

## 2026-12-18 Separate driver controls and validate axle tuning at 8 kHz
Controls now process each 2 ms command independently of the 16 physical substeps. Added per-wheel brake deltas for ABS/ESC, slip-limited throttle, sideslip correction and separate profiles. Chassis setup uses the single supported 1200 kg model. Added axle rates, geometry offsets, camber thrust approximation, differential parameters and raw contact telemetry. Preserved neutral reference parameters and original regression thresholds. Fixed Drive aggregate order after native compilation exposed an initializer mismatch. Refined Release and Debug passed 11/11 including existing 10 and new handling tests. No claim of resolving original 4-substep parity.

## 2026-12-18 Package Sport garage profiles and live wheel telemetry
See HANDLING.md for settings, quantitative trade-offs and limitations. Win64 Development UAT succeeded and 41 output hashes matched. Updated offline candidate inventory passed. UE TAW.Simulation.Core succeeded under NullRHI. Packaged Sport run exited 0 at 7999.74 steps/s and p99 0.549 ms with no clock drops. No rendered HUD or device verification while another game was active. Next evaluate human keyboard path correction, brake modulation and physical device binding.

## Alpha driveline, course guidance and procedural audio
Player mode adds rear 1900 Nm handbrake per wheel, manual shifts, reverse and clutch. Quay supplies shared miter geometry, tyre surfaces and planar wall response. Guide samples 216 points with bounded smoothing and cyclic speed sweeps. Added procedural PCM mixer and native alpha test. Refined Debug and Release each 12/12. FF/FR/AWD handbrake, downshift, reverse, path, sector and sound tests passed. No change to reference tolerances.

## Connect North Quay presentation and recover fixed steps across render stalls
Added the procedural coupe, scenery, adaptive HUD, chase and driver cameras, synthesised audio queue, garage controls and bind capture. D3D12 initial run exposed UE delta clamping during severe contention and an additional 100 ms Clock cap. Session.advance chunks measured wall intervals and samples feedback and gate crossings per tick. Original clock and comparison thresholds retained. Release and Debug 13/13 including 180 s, two valid laps, 1,440,000 substeps and matching 60/144 Hz versus 2 s stalls. UE TAW.Simulation.Core Success via commandlet. Engine startup separately logged Condition failed before automation. Local source inventory passed.

## 2026-12-18 Alpha Win64 acceptance and local CI record
See docs/ALPHA.md and docs/ALPHA_TESTS.md for feature limits, commands, timings, startup diagnostic and next verification. Final Development package succeeded. Offscreen RX 9070 XT 900p 45.08 FPS and 4.94 FPS slowest 1%. 720p reduced settings 37.27 and 4.33. NullRHI 119.98 ticks/s. Zero dropped time on all final benchmark intervals. Renderer stalls remain unresolved. No external assets, distribution or remote review.

## P0 reject wildcard recovery keys and trace the pose pipeline
2026-12-18. Confirmed Action34=AnyKey in saved Alpha settings. UE input replay at 320 Hz cap against c038649 reproduced Recover on Enter, W, A, D and S. Repair invalid and duplicate slots in memory, reject virtual keys during capture and dispatch, guard garage transition. Recovery resets transient controls and both pose endpoints. Add opt-in P0 timeline and continuity analyser. Editor Core and ResetBindings success. Refined CTest 13/13 both configurations. Replay isolation passed. UAT Win64 Development archive built and matched 41 files. Rendered endurance results follow.

## Document P0 recovery regression and rendered endurance results
2026-12-18. docs/P0_POSITION.md records A/B replay, isolation modes, full timeline schema, timing and limitations. Packaged D3D12 FF, FR, AWD 186s each, two valid laps per layout and zero resets, backward jumps or clock drops. 320 FPS capped D3D12 replay dispatched only the requested keyboard and pad resets. Physical hardware not exercised. Next check manual use with the affected player. Local CI only, existing review and deploy branch exclusions retained.

## Refine launch controls, shift planning, tyre limits and synthesis
2026-12-18. Kept 16 physics steps per control tick. New player policy uses slip speed at launch, independent steering rates and driven-axle traction limits. Added wheel-force comparisons, assisted/manual shift options, tyre footprint track limits, bisected gates and separate combustion and tread sources. Release and Debug CTest both passed 14/14 including refinement. response captures the two-direction launch comparison.

## Reconnect procedural audio on garage exit and expose driver options
2026-12-18. Each start owns a fresh procedural wave. Previously 14 of 21 launches stalled with queued bytes. UE deterministic mixer now reports 21 audible signal envelopes at start and 21 on resume. Added input-driven trial, HUD, gear and assist controls and gate posts. UE Core and ResetBindings passed under both languages. Language selection for the automated command avoids a Korean-only engine startup diagnostic. See REFINED.md for the control run.

## Record Refined Win64 regression evidence and driving guide
See REFINED.md for before and after measurements and unresolved issues. FR D3D12 offscreen 186.018 s, two laps, no unexpected recovery or dropped simulation time. Rendering under concurrent load remains uneven. Old packages preserved. No binary distribution.

## Integrate AT paddle holds, keyboard direction changes and per-wheel slip control
2026-12-19. AT now accounts for brake demand, lift, acceleration and steering. Closed-loop TC and ABS use tyre state and independent brake requests. Fixed separate raw analogue pedal mapping and automatic clutch handbrake regressions without changing tests. Native Release and Debug CTest 16/16 each, including 72 traction cases, 24 brake cases and six acceleration/deceleration cycles.

## Expose driver controls and verify the Win64 input path
2026-12-19. See DRIVE.md. UE automation passed 2/2 and final D3D12 replays passed for FF, FR and AWD. New local TAW-Alpha-Drive-Win64 package. Split-grip stability costs distance. Hardware and subjective checks remain open.
