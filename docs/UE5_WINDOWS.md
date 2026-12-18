# TAW Sandbox Windows 빌드 준비

2026-12-18 확인. 이 문서는 로컬 검증 절차다. 엔진 설치, 새 약관 수락, 계정 연결, 결제, 배포는 실행하지 않았다.

## 이 PC에서 확인한 상태

Windows 23H2 빌드 22631, Epic Games Launcher와 .NET SDK 10.0.401이 있다. UE_ROOT, UE 편집기, 설치 레지스트리, VS Installer의 vswhere.exe, 기본 Windows Kits 10 Include 경로는 찾지 못했다. 네이티브 물리만 LLVM-MinGW 23.1.8, CMake 4.5.1, Ninja, Node 24.12.0으로 검증했다. 이 결과로 MSVC, UHT, UBT 또는 UE 빌드 성공을 판단할 수 없다.

## 설치 순서

1. 실행할 계정에서 Epic Games Launcher → Unreal Engine → Library → Engine Versions의 + 버튼을 누른다. 이 프로젝트의 엔진 버전은 아직 고정하지 않았다. 아래 도구 조합은 Epic 5.9 문서 기준 후보이며 Launcher에서 정식 버전 제공 여부를 확인한다. Preview를 자동 선택하지 않는다. 다른 버전이면 해당 버전의 호환표를 다시 확인한다. [Epic 설치 절차](https://dev.epicgames.com/documentation/en-us/unreal-engine/install-unreal-engine)
2. SSD 경로 예시는 D:\EpicGames\UE_5.9 이다. 조사 시점 여유 공간은 D 약 169 GiB, C 약 149 GiB였다. 설치 옵션에 표시되는 용량과 추가로 셰이더·DDC·Intermediate·패키징 공간을 확인한다. Windows 대상과 엔진 코어를 포함하고 모바일 대상·템플릿·Starter Content·별도 마켓 에셋은 이 샌드박스에서 요구하지 않는다. 런처에서 엔진 검증을 수행한다.
3. [Epic의 Visual Studio 호환표](https://dev.epicgames.com/documentation/en-us/unreal-engine/setting-up-visual-studio-development-environment-for-cplusplus-projects-in-unreal-engine)에 맞춰 Visual Studio Installer에서 Desktop development with C++, Game development with C++를 선택한다. Epic은 .NET MAUI, C++ profiling tools, AddressSanitizer와 Unreal Engine installer도 안내한다. 이 프로젝트의 엔진은 Launcher에서 관리한다.
4. 5.9 문서상 VS 2022 17.14 이상 또는 VS 2026 18.0 이상이다. VS 2026을 사용할 때 .NET 10과 MSVC x64/x86 도구를 확인한다. MSVC 14.44.35211 이상, 권장 14.50.35723 이상이며 14.51은 지원 제외다. VS 2026 18.10 이상은 v14.50 LTSC 구성 요소 Microsoft.VisualStudio.Component.VC.14.50.18.0.x86.x64를 추가한다. Windows SDK 최소 10.0.22621.0, 권장 10.0.26100 이상이다. Windows OS 빌드 번호만으로 SDK 설치를 판단하지 않는다.
5. 원본 저장소에서는 ue5-mit-dev를 사용한다. native/core와 unreal은 같은 부모 아래에 둔다. 플러그인은 ProceduralMeshComponent와 C++20을 사용한다. 솔루션 파일은 필수가 아니다. 편집 시 .uproject에서 Generate Visual Studio project files를 실행할 수 있다. UE 코드와 바이너리, Saved, Binaries, Intermediate, DerivedDataCache, .vs는 커밋하지 않는다.

## 로컬 빌드와 시험

PowerShell 7에서 저장소 루트로 이동한 뒤 실제 설치 경로를 넣는다. UE_ROOT는 Engine 폴더의 부모다. 소스 전용 ZIP에는 검증 스크립트가 없으므로 Git 체크아웃을 사용한다. 게임 중에는 편집기와 UAT 실행을 미룬다.

```powershell
$env:UE_ROOT = 'D:\EpicGames\UE_5.9'
Get-Content "$env:UE_ROOT\Engine\Build\Build.version"
& "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
Get-ChildItem "${env:ProgramFiles(x86)}\Windows Kits\10\Include" -Directory
& ./native/tools/check-ue.ps1
```

스크립트는 TAWSandboxEditor Win64 Development 빌드, NullRHI에서 TAW.Simulation.Core 자동화, unreal/Saved/Verification/<실행 ID>/index.json의 Success 판정을 순서대로 확인한다. 이 테스트는 코어 실행만 확인한다. 에디터에서 별도로 /Engine/Maps/Entry, ATAWMode, 절차 생성 메시, HUD·입력·시점, 일시정지, 랩 무효화와 프레임 분할을 확인한다. 실제 휠 구동 신호는 연결하지 않는다.

로컬 Development 패키징 검증은 다음 명령으로 진행한다. 스크립트가 다시 빌드와 자동화를 수행하고 RunUAT BuildCookRun을 호출한다.

```powershell
& ./native/tools/check-ue.ps1 -Package
```

아카이브에 실행 파일과 pak이 생성되는지 점검한다. 이후 실행 검증, 쿠킹된 파일 목록, 바이너리 의존성, 엔진·플러그인 및 고지 감사가 남는다. 외부 업로드·배포는 금지한다. 현재 환경에서 확인한 것은 UE_ROOT 누락 시 중단되는 경로뿐이다.
