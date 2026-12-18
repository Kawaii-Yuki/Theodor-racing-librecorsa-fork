# TAW Alpha Refined · 2026-12-18

## Driving

Start TAWSandbox.exe in TAW-Alpha-Refined-Win64. Garage arrows select rows and change values. Enter drives, R returns, P pauses, T shows raw and filtered telemetry. W/S accelerate and brake, A/D steer, Space applies rear brake torque. Backspace recovers. F2 opens the binding section. Bindings persist, tuning is session-local. Existing builds and user files remain separate.

* Row 29 selects AT Normal, Sport, Race, MT or MT + Manual Clutch. H toggles MT and the last AT outside reverse. E shifts up, Q down. From first below 1 m/s use Q for reverse and E to leave. Hold left Shift in manual clutch mode. Row 30 switches the two MT variants, 31 toggles blip, 58 rev matching and 59 manual overrev protection. AT manages clutch and overrev protection itself.
* Row 17 selects the device being edited. Row 51 resets keyboard values to Raw, Light (default), Standard or Assisted. Tune individual rates after choosing the preset. Rows 52–55 adjust countersteer, ABS, TCS and ESC strength. Rows 56–57 tune keyboard reversal and launch. F1 disables aids. The keyboard label identifies the base preset after edits.
* Light retains ABS and TCS. Speed scaling starts at 5 m/s. Launch steering depends on throttle and drive layout. Reversal has its own rate. Handbrake suspends launch limiting, stability and traction cuts, countersteer and rear ABS. Front ABS remains available. Wheel input bypasses keyboard shaping.

## Native evidence

Sport setup, 500 Hz control, 16 integration steps per tick. Rebuild response and pass a CSV path to reproduce. Both simultaneous W+A and W+D held from rest gave symmetric peaks. Each pair below compares previous defaults with Light. Several controls changed together.

| Layout | Peak traction reduction 0–2 s | Peak absolute yaw °/s 0–2 s | Peak absolute sideslip ° 0–4 s | Approximate U-turn s |
|---|---|---|---|---|
| FF | 93.6% → 47.5% | 14.19 → 40.38 | 14.60 → 18.60 | 5.088 |
| FR | 89.2% → 19.5% | 16.08 → 35.91 | 15.83 → 10.66 | 5.338 |
| AWD | 50% → 1.86% | 58.57 → 37.54 | 14.32 → 11.82 | 4.470 |

Small road speed amplified slip ratio and triggered deep torque cuts. TCS now uses driven tyre slip speed divided by road speed with a 5 m/s floor, retaining original tyre physics. FR reserves grip when sliding. The larger of ESC and TCS cuts wins. Countersteer ramps from 7 to 13 m/s and takes priority over ESC. FF sideslip and both single-axle yaw peaks increased. Human assessment and more FF tuning remain warranted. Native tests cover parking, reversal, 100 km/h alternating inputs, handbrake slides, kickdown, clutch and reverse. Release and Debug each passed 14/14.

Shift planning samples the existing engine curve, gear and final ratios, efficiency and predicted wheel force every 2 ms. Load, lateral acceleration and dwell gate shifts. All three layouts currently share one engine and gear set. At 35% throttle the first upshift moved from 6500 rpm to 2821/3973/5574 rpm (Normal/Sport/Race). At full throttle it moved to 6877 rpm for all three. 0–100 km/h took 6.718/6.700/6.664 s versus 6.674 s before. These are simulation results for this setup only.

Gate normals bisect adjacent road segments. Edge posts use the road mitre. The player lap invalidates when all four treads clear the ±9 m limit. Each tyre uses centre and two shoulders at ±0.12 m projected onto the road. This approximates contact width without modelling patch length or lift. Tests crossed both edges of all nine gates and checked partial and complete departures.

## Audio and UE

The stopped wave retained 6144 queued bytes. A refill condition also gated Play, leaving the component stopped. Each drive now gets a fresh wave and synthesis state. Playback checks are independent of queue depth. Original 48 kHz synthesis uses configurable combustion intervals and resonances, intake, exhaust and mechanical components, and four separate rolling and slip noise sources driven by dissipated energy. Only the default four-cylinder voice is tuned.

Run editor -game -RenderOffscreen -DeterministicAudio -TAWAudioTrial and check the log with node native/tools/check-audio.mjs. Old FR lost 14/21 starts. New rotating FF/FR/AWD had 21/21 starts and 21/21 resumes with callbacks and minimum measured peak 0.034524. The test injects Enter, W with alternating A/D, P and R through PlayerController. It uses default bindings. A 12 s native mono sample peaked at 23832 with no clipped samples or silent 10 ms blocks. Identical static synthesis across buffer sizes passed. Headphones, real devices, live audio latency, subjective quality and physical manual key operation remain unverified.

UE 5.9 NullRHI Core and ResetBindings passed 2/2 under English culture, Korean language with English locale and English language with Korean locale. Only Korean language produced 14 startup Condition failed lines before the test queue. The runner now uses English for automation and requires both tests. The underlying engine call site remains unresolved. No engine files or user language preferences changed. Packaged NullRHI key replay passed with only the two requested recoveries.

## Packaged verification

Win64 Development BuildCookRun succeeded. All 41 archive files matched the new local copy. FR ran 186.018 s, D3D12 offscreen 1280×720, 60 fps cap, no sound, benchmark driver. Two laps, 93008 ticks, 1488128 substeps, zero resets, backwards discontinuities, contacts, off-track frames and external writes. Peak speed 12.74 m/s. No long D3D12 FF or AWD trial in this revision. Audio and key replay used separate runs.

After warm-up, 28.31 fps mean, 7.89 fps slowest 1%, frame p50/95/99 29.69/79.97/106.30 ms, worst 306.80 ms. Physics p50/99 1.46/5.20 ms, 7999.94 steps per wall second, zero dropped time and zero batches above physics budget. Another game was detected, so this run cannot establish isolated rendering performance. Retest without competing workloads. Resolve the Korean startup assertions before treating that configuration as clean.
