# Synthetic straight-line reference

Run from the repository root with Node 24.24.0. No package installation required.

```sh
mkdir -p out
node --permission --allow-fs-read=. native/tests/reference.mjs --csv > out/reference.csv
```

The script checks SHA-256 of both upstream TS sources before in-memory type stripping. It substitutes an empty scratch-object factory in ContactPatch and checks a flat plane and a slope. See [the fixture contract](../docs/M1.2_CONTACT.md) for the original measurements. The CSV has no header. Each of 500 rows follows a 2 ms tick and contains distance (m), forward speed (m/s), and four wheel speeds (rad/s) in cfg.wheels order. Exact JSON digest is a regression guard for the recorded Node environment. Investigate differences before updating it.

When builds are authorised, from the same directory:

```sh
cmake -S native -B out
cmake --build out --config Release
ctest --test-dir out -C Release --output-on-failure
```

The C++ fixture assumes constant normal load on flat ground. It specialises the MIT brush law for zero lateral slip, no falloff and a 0.1 peak. It does not model steering, load transfer or the full VehiclePhysics solver. The comparator accepts absolute difference up to 1e-9 plus 1e-10 times the absolute reference value per component. These provisional double-precision thresholds need calibration on first execution. Exit 1 indicates divergence and 2 indicates malformed or missing input. Test the failure paths with a changed speed and a truncated copy of the CSV.

Upstream MIT source at 70b4bf7fb42e410c91782687f49af1bb3ae0161b: src/lib/sim/f12026-car/{brush-tyre,ContactPatch}.ts. Retain root LICENSE with any distribution. Synthetic parameters and harness created for this project. Keep generated files out of commits.

## Current full trial
The instructions above cover straight only. For all five tests use the M2.5 commands in ../docs/PROGRESS.md. Requires Node 24.12, PowerShell 7, source tree src/lib/sim and lockfile-verified three@0.187.0 package/build/three.core.js and package/LICENSE in the checkout parent. Run fixtures.ps1 after configure. Do not use CTest success for individual scenarios as evidence of full parity. The full_parity test currently fails. No hardware output.

## Local reproduction (2026-12-18)

Run from the repository root on ue5-mit-dev. Use PowerShell 7, CMake, Ninja, clang++ with its runtime bin directory in PATH. Node 24.12.0 consumes the pinned TypeScript sources, and ../package/build/three.core.js from the SHA512-checked three@0.187.0 archive. Retain ../package/LICENSE. Keep generated fixtures outside the repository. After a new sparse checkout, include docs, native, unreal and src/lib/sim/f12026-car with its ancestor source files.

```powershell
cmake -S native -B ../build -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=Release
& ./native/tests/fixtures.ps1
cmake --build ../build
ctest --test-dir ../build -V
../build/onset.exe ../build/settle.txt
../build/sensitivity.exe
../build/lap.exe ../build/lap.csv
& ./native/tools/check-source.ps1
```

See [diagnostics](../docs/M2.5_DIAGNOSTICS.md). Run full_parity with the original full.csv. conditioning_control uses a separate finite.csv and the same comparator. The clock batches pairs of 2 ms ticks. Session uses the brush game model, heat/wear and smoothed inputs. Lap CSV uses enum 0 front, 1 rear, 2 all. Samples every 10 ticks. FFB is dimensionless and preview only.

### UE host (source only)
Set UE_ROOT to an installed UE5 root with Engine/Build/Build.version and run native/tools/check-ue.ps1 for a local Editor build and null-RHI automation. Optional -Package invokes Development BuildCookRun into a new verification directory. Neither path has been exercised with an SDK. No publishing step. The reviewed source ZIP alone omits developer tools. Keep native/core and unreal siblings.

The Entry map selects ATAWMode. Tab selects setup, arrows edit, Enter starts, WASD drives, P pauses, R returns to setup. Gamepad left X and triggers, or inject normalised pedal and steering samples via SupplyWheel within 100 ms. ReadTelemetry returns LF/RF/LR/RR order. No hardware driver. North Quay uses a flat analytical surface, visual kerbs and an invalidation boundary at 9 m. No collision with barriers, no AI opponents or multiplayer. No remote telemetry.

## Integration study
From the repository root, run `& ./native/tools/verify-matrix.ps1` to reproduce both CMake profiles in Release and Debug. It returns an error if either fails. The original 4-substep reference remains the default. The separate 16-substep experiment uses Vehicle::Integration::Refined and a matching, independently hashed TS trace. It does not fix the original 4-substep parity gate. See [stability and diagnostics](../docs/M2.5_STABILITY.md) and [Windows UE setup](../docs/UE5_WINDOWS.md).
