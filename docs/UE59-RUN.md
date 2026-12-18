# TAWSandbox Win64 local verification

UE 5.9.0 Development, Windows x64. Keep the full directory together. Run TAWSandbox.exe. Tab selects the setup field, arrows change it, Enter starts, WASD drives, P pauses and R returns to the garage. Procedural test geometry only. No physical FFB device output.

## Reproduce in PowerShell 7 from the repository

Install the Epic Games Launcher engine with Win64 support and VS Community 2026 Game development with C++, MSVC x64 v14.50 and Windows SDK 10.0.26100.0. Tested VS directory C:\Program Files\Microsoft Visual Studio\18\Community. UBT resolved compiler 14.50.35741 in VC\Tools\MSVC\14.50.35717. Use quoted version switches when several toolsets are installed.

```powershell
$env:UE_ROOT='D:\EpicGames\UE_5.9'
$p=(Resolve-Path unreal/TAWSandbox.uproject).Path
& "$env:UE_ROOT\Engine\Build\BatchFiles\Build.bat" TAWSandboxEditor Win64 Development "-Project=$p" -WaitMutex -NoHotReload '-CompilerVersion=14.50.35717' '-WindowsSdkVersion=10.0.26100.0'
if($LASTEXITCODE){throw 'build'}
./native/tools/check-ue.ps1 -Package
```

The verification helper rebuilds with UBT defaults. The measured run used the same automation test via UnrealEditor.exe -RenderOffscreen and UnrealEditor-Cmd.exe -nullrhi, and BuildCookRun with -nodebuginfo and explicit toolchain flags. Both editor runs reported TAW.Simulation.Core Success. The second used the final AndroidFileServer-disabled project. Windows archive contains engine runtime files and notices. Keep local.

## Benchmark

Run the inner TAWSandbox/Binaries/Win64/TAWSandbox.exe with -TAWBenchmark -nullrhi -RenderOffscreen -nosound -unattended -NoAnalytics -ExecCmds="t.MaxFPS 120". After automatic exit run node native/tools/benchmark-ue.mjs on the resulting TAWSandbox/Saved/TAWBenchmark.csv. Preserve previous CSV before repeating.

One vehicle, brush tyres, thermal model, feedback driver, 5 s warmup then 30.005 s while another game was detected. 3,600 frames, 240,032 actual substeps, 7,999.73 per wall second. Simulation advanced 30.004 s. The residual is within the 4 ms accumulator interval. No clock drops or batches over their simulated duration. Mean 5.566 microseconds per substep including driver and session overhead. Physics batch median 0.348 ms, p95 0.520 ms, p99 0.582 ms, max 0.967 ms. Peak 12.8824 m/s, target gates 1 through 5. NullRHI tick rate 119.98/s capped at 120. This measures throughput with batched steps and cannot establish 125 microsecond scheduling deadlines or displayed FPS.

Next run a rendered D3D12 benchmark without competing games and verify interactive garage, camera, controls and display. Original four-substep parity remains separate.
