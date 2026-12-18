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
