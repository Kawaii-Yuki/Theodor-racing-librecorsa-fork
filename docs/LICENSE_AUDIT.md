# 라이선스 감사 — 1차 (2026-12-18)
이 문서는 개발 통제용이며 법률 자문/전체 권리 확인이 아니다.

## 기준 증거
- [MIT 기준 커밋](https://github.com/librecorsa/librecorsa/commit/70b4bf7fb42e410c91782687f49af1bb3ae0161b), 2026-11-15 12:15:30 UTC, tree 4b4fb30a6fa977159ebadaa29649ae8870bd1d42.
- [전환 커밋](https://github.com/librecorsa/librecorsa/commit/59956f5f45aff41654d14464e289ad7758bc10af), 12:25:14 UTC, 단일 parent가 기준 SHA임을 두 저장소의 Git commit API로 확인.
- 기준 LICENSE blob 5b586a88f8e599a3815475cc8b91e5f1939a2d87: MIT, Copyright (c) 2026 KhazP. 전환 후 LICENSE는 GNU AGPL v3. main의 LICENSE 변경 목록도 확인. 전환 메시지는 기존 공개된 코드와 MIT 기여분의 라이선스 유지 및 자산별 별도 라이선스를 명시.
- [기준 CREDITS](https://github.com/librecorsa/librecorsa/blob/70b4bf7fb42e410c91782687f49af1bb3ae0161b/CREDITS.md)와 LICENSE 원문을 실제 읽음. MIT 허용 범위는 코드이며 고지/저작권 표시 보존 필요. MIT 당시 공개 여부를 기준 ref로 제한. 해당 커밋은 unsigned; 릴리스 서명 검증을 했다는 뜻은 아니다.
- [Epic UE EULA](https://www.unrealengine.com/eula/unrealengine), 2026-12-10 버전 제약: UE 기술이 다른 조건으로 라이선스되도록 요구하는 방식의 결합/배포는 금지. AGPL/ShareAlike 결합 위험을 회피. 배포 시 사용자 적용 버전/조건 및 최신 EULA 재검토.

## 분류 (예비; "허용"은 아래 조건 충족 시)
| 항목 | CREDITS 근거 / 정책 |
|---|---|
| src/, scripts/ 일반 MIT 코드 | 후보; 각 파일/의존성 라이선스 확인 및 MIT 고지 유지 |
| public/tracks/rwanda_official*, scripts/rwanda-official/ 트랙 출력 | CC BY-NC-SA 4.0; 사용/포팅/배포 제외 (코드·콘텐츠 분리 검토) |
| 2026 prototype 및 AM26 steering wheel, LC-LMDH 모델 | CC BY 4.0로 기재; 고지 등 확인 전 사용 금지, 독자 asset 우선 |
| Red Bull/Oracle livery 및 로고 | 라이선스 미확인/상표; 제외 |
| AMG/BMW GT3 모델, Cxjovich tyre texture 및 외부 열·마모 곡선 | NC-SA 또는 별도 허가; 제외 |
| Suzuki Liana mesh/audio, Dunsfold | 배포 허가 없음/불명; 제외 |
| SuzukiLianaConfig.ts, Mtr496rConfig.ts, classic Nissan config | 외부 물리 데이터 허가가 원 프로젝트에 한정될 수 있음. 계수/구성 복사·fixture 사용 금지, 독자 합성 데이터 대체 |
| hosted circuit/model/audio와 기타 permission-only asset | 별도 권리; 원본 서버에서 다운로드/재배포 금지 |
| 폰트·합성 오디오·npm 의존성 | 개별 고지 및 라이선스 확인 전 제외; 필요한 의존성만 allowlist |

기준 스냅샷에 포함된 기존 restricted 파일을 여기서 삭제하지 않았으며 보관 상태와 제품 포함 여부는 다르다. 원본 UI/게임 및 서킷/차량 같은 구체적 에셋은 복제하지 않고 독자 구현·제작. 배포/패키징은 native/ 및 독자 asset allowlist 기반으로만.

## 각 신규 파일/데이터의 기록
경로 | 출처 URL + 정확한 commit/version | 저작권자 | SPDX/허가 범위 | 수정 여부 | 의무/notice | 승인 상태. 미확인 항목은 blocked.
첫 구현 전 import graph와 파일별 제3자 데이터 분리; 배포 전 전체 SBOM/asset manifest, notices, 공식 EULA, 테스트 데이터 provenance 감사. 현재 파일별 전체 감사나 법률 검토는 미완료.

## 2026-12-18 local test scope
- native/core/mechanics.hpp patch and brush adapted from MIT 70b4bf7fb42e410c91782687f49af1bb3ae0161b ContactPatch.ts and brush-tyre.ts (KhazP 2026, preserve root LICENSE). Other new C++ tests/core and JS/PS harness are project work. sweep.hpp derived from project synthetic points using MIT suspension solver. No product approval.
- native/tests/sources.json records LF-normalised hashes including original files before in-memory removal of default car, rain and geometry data. These hashes are not a shipping allowlist. Three.js 0.187.0 MIT test only, npm archive integrity from package-lock, licence retained at ../package/LICENSE. Toolchains outside repo. No release audit, notices approval or packaging performed.

## M6 local source inventory
- Run & ./native/tools/check-source.ps1 after creating ../build. audit.mjs lists 20 paths, validates MIT licence blob and JSON, rejects symlinks and path extras in extracted candidate. Round trip compares SHA-256. A fresh inventory is not a trusted signature or a legal approval.
- MIT 70b4bf7fb42e410c91782687f49af1bb3ae0161b KhazP (2026), modified calculations in native/core/{mechanics,tyre,steering,vehicle,drive,linkage}.hpp from ContactPatch, brush-tyre, steering-torque, VehiclePhysics road-texture, ac-tyre and suspension-kinematics. Preserve LICENSE and CREDITS.md. Other core files original except synthetic sweep generated with MIT linkage. No meshes, real tracks, packs, TS scripts, test data, Three, binaries or UE engine source staged. Original UE module uses engine APIs and ProceduralMeshComponent at build time.
- [Epic Unreal Engine EULA](https://www.unrealengine.com/eula/unreal) §6(c) non-compatible licences checked 2026-12-18, also review §§4–5, credits, royalty addendum and terms applicable to actual engine/licensee before any distribution. Engine and plugin binary inventory, link dependencies, notices, cooked asset registry, release tests and entitlement review OPEN. No distribution authorised.

## Alpha inventory
North Quay scenery and coupe sections in AlphaVisual.h, procedural sound.hpp waveforms and guide geometry in quay.hpp were authored for this build. No sample libraries, ported course data, branded meshes or external texture packs. Unreal BasicShapeMaterial is an engine runtime dependency, tinted through dynamic instances. It is not part of the MIT source inventory. Engine libraries and cooked resources stay in the private local build with NOTICES.txt. Preserve original LICENSE and CREDITS.md. This is not distribution clearance.
