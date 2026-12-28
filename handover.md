# Handover: ASK21 winch DLL

State at 28 December 2026, branch `winch-pdk`.

The aim is to run the C++ `FlightModel` inside Prepar3D (P3D) v5 as a PDK SimObject (`ASK21_Winch.dll`), instead of driving the aircraft from outside with `P3DWinch`. The DLL now loads, flies, takes the pilot's controls and can run a winch launch.

## Where we are

- Steps 1-5 of the launch plan are written and pass in a test harness. A launch has now worked in P3D; the table below shows what is left to check.
- Step 6, the instructor controls, has not been started.
- Everything is committed on `winch-pdk`, but not pushed.
- `ASK21_Winch.dll` in `x64\Debug` was last built at 09:56 on 28 December, after the step 5 changes, and the launch sounds are beside it.

### What has been confirmed in P3D

| Feature | Harness | P3D |
|---|---|---|
| DLL loads and the glider starts | - | Yes |
| Stick and rudder controls | Yes | Yes ("controls work"; individual axes not listed) |
| Position kept after slew | Yes | Not confirmed |
| Even time steps (visual jitter) | Yes | Not confirmed |
| Control surface animation | Yes | Not confirmed |
| Wheel brake, lever and button | Yes | Not confirmed |
| Winch launch and cable release | Yes | Launch works; releasing and aborting not confirmed |
| Launch sounds and properties | Yes | Not confirmed |
| `P3DWinch` after the time step and launch code changes | Build only | Not confirmed |

## What's been done

### Earlier commits

| Commit | What |
|---|---|
| `b0066f0` | Expanded README, added `CLAUDE.md` |
| `bfbbb05` | DLL startup, slew, and even time steps through `Simulation::advance()` (used by both programs) |
| `43e5099` | Pilot controls: control map, `ControlInputs` held in `WinchableGlider`, airbrake lever range |
| `7ea20b7` | Control surface animation and wheel brake |

### Winch launch (steps 1-5), committed with this file

- **Shared launch code:** `LaunchController` now lives only in `FlightModel`. It reports through the `LaunchAnnouncer` interface, implemented by `SimConnectAnnouncer` in `P3DWinch` (text and `.m4a`) and `PdkAnnouncer` in the DLL (`.wav` through P3D's sound service).
- **Cable release:** one control does both jobs. When parked, pull and let go to launch. During a launch, pull to drop the cable. Letting go after an abort doesn't relaunch.
- **Launch in the DLL:** timed by simulated time, so it pauses with the sim. Slew or repositioning cancels it.
- **Properties:** `LaunchStage` (0-6, see `LaunchController::Stage`), `CableTensionNewtons` and `WinchPower` (0-1).
- **Reported tension:** `winch.cpp` now reports zero tension when the throttle is closed.
- **Default buttons:** see below.
- **`CLAUDE.md`:** `LaunchController` removed from the list of duplicated files.

That commit also includes debug output lines in `dllmain.cpp` and a local debugger setting in `ASK21_Winch.vcxproj.user`.

## P3D setup that isn't in the repo

A new machine needs all of these.

1. **Add-on file:** `Documents\Prepar3D v5 Add-ons\ASK21_Winch\add-on.xml`, with a `DLL` component of type `PDK` whose path is the built DLL. On this machine it points at `P3DInstruments\x64\Debug\ASK21_Winch.dll`. P3D does not load the DLL from the aircraft folder.
2. **`aircraft.cfg`:** in `SimObjects\Airplanes\ASK 21_SimulatorWinch`, `[General]` needs:
   ```
   CategoryId={22e0950b-abd1-4e5c-af6c-e070fd0a8ebd}
   ControlMapName=ASK21Winch2
   ControlMapFile=Controls\DefaultControlMap.xml
   ```
   The version before the control map lines were added is `aircraft.cfg.bak`.
3. **Control map:** copy `ASK21_Winch\Controls\DefaultControlMap.xml` to `Controls` in the aircraft folder. The copy on this machine is up to date.
4. **Changing the default buttons:** P3D saves its own copy of the map in `%APPDATA%\Lockheed Martin\Prepar3D v5\Controls\Standard.xml` and then ignores changes to our file. After changing the defaults, give the map a new name in both `DefaultControlMap.xml` and `aircraft.cfg`. This is why it's now `ASK21Winch2`. Buttons are numbered from 0 here, so button 2 is the one Windows calls button 3.

| Control | Press | Release | T.A320 default | Other joysticks |
|---|---|---|---|---|
| Cable release | `CableReleasePull` | `CableReleaseClose` | Button 2 | Button 0 |
| Wheel brake | `WheelBrakeOn` | `WheelBrakeOff` | Button 0 (trigger) | Not assigned |

The aircraft folder also holds an old `add-on.xml` and `ASK21_Winch.dll`, which are no longer used.

## Next steps

1. Fly it in P3D and work through the "Not confirmed" rows above. Try a launch in `P3DWinch` too.
2. Step 6, instructor controls: events for winch power up/down, power fade and wing drop. `P3DWinch` has these as console keys.
3. Fix the power fade in `LaunchController::tick()`. `fraction` starts from `targetThrottle` instead of 1, so power drops at once (by 20% at the default setting) before fading.

## Open questions

- Does `TOW_PLANE_RELEASE` reach a PDK aircraft? The instructor station sends it for both its winch and yellow knob buttons. The DLL doesn't handle it yet.
- Is the Teensy's cable release P3D button 0? It's the first button in `joystick.ino`, so it should be.

## Known gaps

- The wheel doesn't turn and the canopies don't open, because the DLL doesn't provide `CENTER WHEEL ROTATION ANGLE`, `CENTER WHEEL RPM` or `EXIT OPEN`.
- `P3DWinch` can start another launch when the release is let go after a ground-run abort. The DLL guards against this.
- The Python test `test_rolling_right_positive_yaw` fails (32 of 33 pass). It was failing before this work.
- The launch settings are fixed: 1,200 m to the winch, 10,000 N weak link and 80% power.

## Testing

Build commands are in `CLAUDE.md`. Close P3D before rebuilding the DLL, as it locks the file.

The harness drives the real `WinchableGlider` through a fake P3D object. It is **not in the repo**: it's in a temporary folder that can be cleared at any time, `C:\Users\bruce\AppData\Local\Temp\claude\s\963631155418\scratchpad\slew`. `test.cpp` covers slew, timing, controls and animation, and `launch.cpp` covers launches, sounds and properties. It would need tidying up before being added to the repo.
