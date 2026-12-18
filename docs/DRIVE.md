# TAW Alpha Drive · 2026-12-19

## Garage and driving

The new local folder is TAW-Alpha-Drive-Win64. Run TAWSandbox.exe. Keep previous packages separate. No new assets, dependencies or external services.

* Garage rows 17 and 29 select the device to edit and the transmission. Rows 53/54 select ABS/TCS OFF or 1–5 for that device. The earlier enable switches still work. Select the keyboard preset before fine tuning. Light starts with ABS 4 and TC 3. Row 60 adjusts paddle timeout from 1 to 10 s in 0.5 s steps, initially 4 s. Setup values remain session-local.
* In Normal, Sport and Race press Q/E or bound down/up buttons. A valid shift renews PADDLE on the HUD, automatically opens the clutch and matches revs. AT blocks downshifts at or above redline even with manual protection off. During the hold the limiter still cuts power. Invalid requests do not renew the timer. H still selects MT. AT cannot paddle into or out of reverse.
* In keyboard AT hold S to brake then reverse, W to brake then drive forwards. Release at the stop to stay in the current direction. Both keys brake. The opposite key must be held alone with horizontal speed at most 0.12 m/s for 75 consecutive ticks. Direction changes clear paddle hold and interrupt torque for 140 ms. Handbrake and active shifts block direction changes. MT and analogue inputs retain separate controls.
* The HUD shows aid levels. Amber means intervention. T displays individual pressure percentages, ABS relief, traction and stability commands. With automatic clutch, rear drive disconnects when using the handbrake. Rear ABS, countersteer, ESC and traction regulation suspend during handbrake use.

## Design and test method

16 integration steps per 2 ms control tick. Player-only controls use previous contact observations. The tyre solver exposes its existing thermal and surface grip multiplier. No force curve, integration tolerance or grip change. The brush model saturates at combined slip 0.10 longitudinally. In straight travel this corresponds to drive k = 1/9 and brake magnitude 1/11. Levels tune target, lateral reserve and response. Actual slip varies with speed and combined load.

The former traction cut used an instantaneous threshold and common torque reduction. The new regulator blends relaxed slip with longitudinal slip speed normalised by hypot(v,2 m/s), limits integral windup by estimated axle capacity and uses the larger of ESC and TC cuts. Differential braking uses paired slip errors, LSD bias estimate and available torque. AWD can brake the slipping side before reducing all four shafts. The bias is an estimate, and brake heating is not simulated.

The old ABS used a fixed 18% threshold and scaled pressure relief. The new controller estimates wheel slip independently, predicts the next 8 ms trend and releases, holds or rebuilds pressure. Load, tyre grip and lateral force constrain targets. Slip normalisation uses hypot(v,0.65 m/s). Pressure returns to full below 0.65 m/s. On split grip the higher-grip side tracks opposite capacity with yaw rate and accumulated heading feedback. An intermediate version held sideslip to 1.85 degrees but drifted 23.27 m sideways. The final test also checks lateral displacement.

The old shift planner had no brake input. Player AT now uses brake demand, lift, longitudinal and lateral acceleration, steering angle, load and predicted wheel forces. Brake hold lasts 320 ms and corner hold 420 ms after detection. Minimum post-shift dwell is 1.45/1.00/0.72 s plus shift time. Kickdown and engine protection have exceptions. Corner hold exposed rear driveline torque fighting the handbrake in first gear. The automatic clutch now releases instead of relying on an upshift.

## Release measurements

Native braking uses FR from 100 km/h to below 0.25 m/s. Distances are travelled path, lock is summed wheel seconds with ratio below -0.95 above 2 m/s forward. Slip is mean positive braking magnitude above that speed. Split OFF spins, so its metric window ends early. The tyre plateau means a locked wheel can retain high longitudinal force.

| Surface | Distance m OFF → ABS 4 | Lock wheel s | Slip | Peak yaw rad/s |
|---|---|---|---|---|
| Dry | 50.71 → 50.79 | 0 → 0 | .046 → .045 | ≈0 → ≈0 |
| Low .35 | 117.81 → 126.21 | 28.616 → 0 | .941 → .072 | ≈0 → ≈0 |
| Split .30/1 | 74.85 → 150.60 | 4.692 → 0 | .671 → .037 | 1.296 → .014 |
| Steering .70 | 60.92 → 74.96 | 9.666 → 0 | .683 → .065 | .018 → .324 |

Split ABS 4 peak sideslip 0.19 degrees and final lateral offset 0.23 m. The cost of this stability is a long stop. Steering case used a 10% command for 0.878 s. More yaw there reflects steering response. Further work should balance stopping distance and yaw while keeping grip unchanged.

Each mode repeated 30–200–30 km/h twice. No braking upshifts. Normal downshifted once per stop, Sport twice and Race three times. In a 12 s cruise targeting 90 km/h they shifted 2/1/0 times with zero reversals. Corner entry braking and exit acceleration held gear through the measured turn in all three modes. Race uses a higher power band and shorter dwell. A lap time advantage is unverified.

Traction runs use 2.5 s of native simulation per condition with unfiltered device input. Mean slip speed in m/s and end speed in m/s compare OFF with TC 3.

| Layout and case | Slip speed | End speed | Peak sideslip degrees |
|---|---|---|---|
| FF .32 launch | 15.98 → .43 | 3.13 → 3.05 | ≈0 → ≈0 |
| FR .32 launch | 15.69 → .44 | 3.46 → 3.38 | ≈0 → ≈0 |
| AWD .32 launch | 13.17 → .31 | 7.05 → 6.49 | ≈0 → ≈0 |
| AWD split .25/1 | 8.03 → .56 | 9.97 → 9.43 | 4.16 → .77 |
| FR .72 corner exit | 8.54 → .76 | 10.13 → 14.28 | 84.85 → 4.57 |

Traction.csv uses layout 0/1/2 for FF/FR/AWD and cases 0–3 for dry, low, split and corner. Per-wheel columns average positive driven slip using the existing 1 m/s denominator floor. Non-driven entries are zero. MeanCut is the requested throttle reduction fraction. MeanBrakeNm sums estimated wheel brake commands and meanDriveNm sums shaft torques. Braking.csv uses dry, low, split and steering. Shift.csv mode 0/1/2 is Normal/Sport/Race. Shift rows record cycle, brake time, from/to, km/h and rpm. Cycle rows record cycle number, acceleration time, peak speed, upshifts, braking time, downshifts and braking upshifts.

Use -TAWDriveReplay with default bindings and optionally -TAWFF or -TAWAWD in Development. Validate the UE log with node native/tools/check-drive.mjs file.log FF|FR|AWD. The replay uses the PlayerController input stack and a one-second timeout. For a human run -TAWInputTrace records action states and responses only while driving. Physical hardware, human timing and subjective feel require separate assessment.

## Final verification

Release and Debug CTest each passed 16/16. UE 5.9 NullRHI Core and ResetBindings passed 2/2. The archived Win64 Development build passed three separate 12 s D3D12 offscreen PlayerController replays at 1280×720 without sound. FF, FR and AWD stayed in AT Normal. Each accepted E/Q/E, expired the override, braked to reverse, rejected E in reverse and braked back to forward drive. Each showed ABS and TC intervention with no AT upshift under braking. Sport and Race paddle logic was exercised natively. The replay does not measure USB device delivery. The 41 archive files matched the clean local package copy. Inner executable SHA256 73EC514706F8E93E316633A490F17A1C53464D0B89AD01763E39E901A446FB84.
