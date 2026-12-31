# Handover: ASK21 winch DLL

State at 29 December 2026, branch `winch-pdk`.

The aim is to run the C++ `FlightModel` inside Prepar3D (P3D) v5 as a PDK SimObject (`ASK21_Winch.dll`), instead of driving the aircraft from outside with `P3DWinch`. The DLL now loads, flies, takes the pilot's controls and can run a winch launch.

## Where we are

- The winch can be controlled from P3DControl's web API and Lua, and from a new Winch tab on the instructor station. It's tested end to end against a fake P3D, but hasn't been tried in the real one. **The DLL, P3DControl and the instructor station all need rebuilding.**
- Steps 1-5 of the launch plan are written and pass in a test harness. A launch has now worked in P3D; the table below shows what is left to check.
- Step 6, the instructor controls, is written and passes in the harness. It hasn't been tried in P3D.
- The instrument readings are written and pass in the harness. They haven't been tried in P3D.
- Crashing works in P3D: its crash message shows and the scenario resets 5 seconds later. The individual limits have only been checked in the harness.
- Limit and crash detection and everything before it is committed on `winch-pdk` and pushed.
- The drag has been tuned to the flight manual's polar and the wing sections corrected. It's committed and pushed, but hasn't been tried in P3D.
- The pause at the start of a launch in the DLL has been removed: the 4 second settling wait is skipped and the silence at the start of the three sound files is trimmed. It passes in the harness but hasn't been timed in P3D.
- `ASK21_Winch.dll` in `x64\Debug` was last built at 21:23 on 28 December. It needs rebuilding to remove the launch pause.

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
| Instructor controls (step 6) | Yes | Not confirmed |
| Winch control from the web API, Lua and instructor station | Yes, with a fake P3D | Not confirmed |
| Instrument readings and yaw string | Yes | Not confirmed |
| Limits, crash and reset | Yes, with a fake P3D | Crash and reset work; individual limits not confirmed |
| Drag tuning and wing sections | Yes | Not confirmed |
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
- **Launch timing in the DLL:** "cable on" as soon as the release is let go, wings level from 3 s, "take up slack" at 5 s and "all out" at 10 s. `P3DWinch` starts with a 4 second wait for the glider to settle after it takes control, so everything is 4 s later there.
- **Launch in the DLL:** timed by simulated time, so it pauses with the sim. Slew or repositioning cancels it.
- **Properties:** `LaunchStage` (0-6, see `LaunchController::Stage`), `CableTensionNewtons` and `WinchPower` (0-1).
- **Reported tension:** `winch.cpp` now reports zero tension when the throttle is closed.
- **Default buttons:** see below.
- **`CLAUDE.md`:** `LaunchController` removed from the list of duplicated files.

That commit also includes debug output lines in `dllmain.cpp` and a local debugger setting in `ASK21_Winch.vcxproj.user`.

### Instructor controls (step 6)

Events in the DLL, with default keys in the control map. The keys only work on the PC running P3D.

| Event | Key | What it does |
|---|---|---|
| `WinchPowerDown`, `WinchPowerUp` | Ctrl+F5, Ctrl+F6 | Changes winch power by 10%, before or during a launch. Goes back to 80% when the launch ends. |
| `WinchPowerFade` | Ctrl+F7 | Fades the power to nothing over 10 seconds. Ignored until "all out". |
| `WingDropLeft`, `WingDropRight` | Ctrl+F8, Ctrl+F9 | Pushes that wing down until the cable comes off. Ignored unless launching. |

Fixes in the shared `LaunchController`, so they also affect `P3DWinch`:

- The power fade is now smooth, works during the ground run, and isn't restarted by repeating it.
- The wing drop force is removed however the launch ends. It used to stay on after a weak link break in the ground run.
- Roll rate no longer builds up while the wings are held, so a wing drop set early isn't sudden.

### Winch control from P3DControl and the instructor station

- **Web API and Lua:** launch, release, set power, fade, wing drop and status. The commands, an example script and how they reach the DLL are in `P3DInstruments/P3DControl/EVENTS.md`.
- **DLL:** `WinchRemote` has its own SimConnect connection. It also takes P3D's `TOW_PLANE_RELEASE`.
- **P3DControl's log:** it now adds to the day's log instead of overwriting it. It also logs scripts that stop with an error, and requests that fail unexpectedly. If the UDP port or web address can't be used, it logs that once and tries again every 5 seconds, instead of ending. Tested outside P3D only.
- **P3DControl closing with P3D:** it used to crash if a request arrived while it was closing (six times on the development PC), as its log had already been deleted. It now stops its web and UDP threads and waits for scripts before clearing up. If a script is still running a second later, it ends without clearing up, and the log says so. Tested against a fake SimConnect only.
- **Surviving bad requests:** P3DControl now answers `FAILED` to a bad number or a script with a syntax error, and carries on if a client gives up waiting. Finished scripts are now tidied up; before, that waited forever. The station sends its commands in order, with a time limit. Tested against a fake SimConnect only.
- **Moving the station onto the web API:** the plan is in `CGC_Sim_IOS/API_MIGRATION.md`. All five steps are done, and the station no longer uses SimConnect. The buttons for pause, slew, cable release, aerotow, reset, freeze, scenarios and snapshots go through P3DControl, so **they do nothing if it isn't running**; the station shows a message above the airspeed if so. It gets P3D's state from the new `sim/status` command, and the wind from `weather/here` and `weather/set_wind`, so **P3DControl and the station must be updated together**. It also gets its scenario and script lists from P3DControl, and closes P3D through it. Tested against a fake P3D only.
- **Instructor station:** a Winch tab (`WinchPanel.xaml`) shows the stage, power and cable tension. Buttons are only enabled when they'd work, and the reason is shown if a command is refused.
- **Station project file:** this branch had an old copy that couldn't build. It now uses .NET 4.8 and includes `IgcManager.cs` and `LuaScriptManager.cs`, as on `ios_altimeter`. That was the only working change to the station there; the rest is formatting, generated files, signing keys and build output.
- **Station settings:** the P3D program, the default scenario and P3DControl's address are now in `App.config` (`CGC_Sim_IOS.exe.config` once built), set for P3D v5. They replace the `P3Dv5` build setting, so `V5 Release` on `origin/Fly_Elise_1` isn't needed. **Check `P3DProgram` and fill in `DefaultScenario` on each machine.** The station no longer looks for a scenario with `_DEFAULT_` in its name; if the setting is empty, P3D starts with its own default. On the development PC, P3D is in `C:\Program Files\Lockheed Martin\Prepar3D v5`.
- **Station's messages and errors:** every message it shows is also saved, with the time, in `CGC_Sim_IOS messages.log` in Documents. Over 5 MB, the next start begins a new file and keeps the last as `.old.log`. An unexpected error no longer closes the station once its window is open; the details go in `CGC_Sim_IOS errors.log`, and a repeating one is logged at most once a minute. If the aircraft or recorded traffic list can't be loaded, it gives the reason and tries again when the tab is next opened. The weather themes list would give the reason too, but nothing loads it and it's hidden. Tested off-screen with a pretend P3DControl, not with P3D.
- **Station startup and shutdown:** the window can be used while P3D starts, and buttons that need P3D do nothing until it's connected. Closing P3D and shutting down the PC now happen when the window closes, instead of in a destructor. Tested off-screen without P3D; the PC shutdown hasn't been tested.

### Instrument readings

The DLL now provides these under P3D's standard names, for the cockpit gauges and `P3DInstruments`. P3D (since v4.5) uses an aircraft's own property in place of its standard one.

| Property | Notes |
|---|---|
| `AIRSPEED INDICATED`, `AIRSPEED TRUE` | Speed through the air, so includes wind |
| `KOHLSMAN SETTING MB` | Always the actual sea level pressure (QNH); there's no altimeter knob |
| `ATTITUDE INDICATOR PITCH/BANK DEGREES` | P3D's signs: nose up and right bank are negative |
| `DELTA HEADING RATE`, `TURN INDICATOR RATE` | Positive to the right |
| `TURN COORDINATOR BALL` | Positive to the right, full scale at 0.5 rad. |
| `G FORCE` | |
| `VARIOMETER RATE` | Total energy. `P3DInstruments` ignores it and works out its own from height and airspeed. |
| `YAW STRING ANGLE` | Positive when the free end is to the right; follows the airflow including wind, so a crosswind moves it on the ground; fully follows it from 2 m/s (4 knots), straight below 1 m/s. Moves the yaw string in the 3D cockpit, see P3D setup below. |
| `TURN INDICATOR SWITCH`, `VARIOMETER SWITCH` | Always on |

Altitudes, compass and radio are left to P3D. `P3DInstruments` now sends `yawstringangle`, but no panel in `CondorInstrumentsJFX` shows it.

**Changing aircraft:** P3D ties a SimConnect data definition to the aircraft that was loaded when the definition was made. One made with the winch glider loaded reads the DLL's properties, such as `AIRSPEED TRUE`, as 0 once another glider is loaded. The other way round, the winch glider's airspeed leaves out the wind. So `P3DCommon` makes its definitions for the user's aircraft again on `SimStart` and `AircraftLoaded` (`SimObjectData::renewDefinition`). That covers `P3DControl`, `P3DInstruments` and `P3DToPDA`. Any other SimConnect program needs to do the same, or be restarted.

### Limits and crash detection

`LimitMonitor` in `FlightModel` has two levels: going past a limit is recorded, and going far enough past it is a crash. The DLL then stops the glider, calls P3D's `SetCrashMode()`, which shows P3D's crash message, and resets the scenario 5 seconds later. That only happens if P3D's crash detection setting is on. `P3DWinch` doesn't use it yet.

| | Recorded | Crash (`CrashCause`) |
|---|---|---|
| Speed | Over 280 km/h (less above 2,000 m), or 150 on the winch | Over VNE / 0.9, 311 km/h (1) |
| G in flight | Over +6.5/-4.0 up to 180 km/h, sliding to +5.3/-3.0 at 280; +3.5/0 with airbrakes out | 1.5 times those; -1.5 with airbrakes out (2) |
| Touchdown sink rate | Over 1.77 m/s | Over 3 m/s (3) |
| Wingtip on the ground | Moving faster than 2 m/s | Airspeed over 80 km/h (4) |
| Nose, canopy or fin on the ground, or on its side or back | - | Always (5) |

- **Sources:** the limits are from the ASK21 flight manual and EASA type certificate A.221. The 0.9, 1.5, 1.77 m/s and -1.5 G come from CS-22, which is newer than the ASK21's certification. The 3 m/s, 80 km/h and 2 m/s are judgements, and the nose, canopy and fin positions in `ask21.h` are estimates.
- **G** is smoothed over 0.2 s, and isn't judged while touching the ground. Nothing is judged for 1 second after a reset or slew.
- **Properties:** `OVERSPEED WARNING`, `MAX G FORCE`, `MIN G FORCE`, `LimitsExceeded` (bit flags, see `LimitMonitor::Exceeded`), `CrashCause` and `TouchdownRate` (m/s). The record is cleared by the next launch.
- **Resetting:** P3D shows its message but doesn't reset by itself, so the DLL sends `SITUATION_RESET` through SimConnect (`WinchRemote`). The 5 seconds are real time, so pausing doesn't stop them. Resetting by hand, slewing or changing aircraft first cancels it. The reason for the crash is also shown along the top of the screen.
- **Use a scenario saved with the winch glider.** The reset brings back the scenario's own aircraft, and the joystick stopped working when that was a different one.
- **Not covered:** hitting trees and buildings, unless P3D detects that itself. The DLL doesn't reset the scenario after those.

### Drag and wing sections

The model used to glide at only 19:1. It's now tuned to the polar in the ASK21 flight manual, at 570 and 470 kg, in both the C++ and Python models. The results are in `P3DInstruments/FlightModel/polar` (`polar.html` and `polar.csv`).

- **Wing sections:** the root and tip were swapped. The flight manual gives FX S02-196 for the inner wing and FX 60-126 for the tip.
- **Aspect ratio:** now span squared over the panels' own area (17.04), because the lift coefficients are based on that area.
- **Fitted values:** fuselage `C_d0` 0.0045 (was 0.015), `span_efficiency` 1.0 (was 0.95) and `profile_drag_factor` 0.5 (new). The last halves the wing sections' drag, and fades out between 10 and 15 degrees angle of attack so the stalled wing is unchanged. They're a fit, not measurements of each part.
- **Match:** best glide 32.5:1 (manual about 33:1). Sink is within 0.08 m/s of the manual from 80 to 181 km/h, but about 0.1 m/s too high close to the stall.
- **Side effects:** the glider speeds up faster in a dive, and an 80% power launch now peaks at 152 km/h, just over the 150 limit.

## P3D setup that isn't in the repo

A new machine needs all of these.

1. **Add-on file:** `Documents\Prepar3D v5 Add-ons\ASK21_Winch\add-on.xml`, with a `DLL` component of type `PDK` whose path is the built DLL. On this machine it points at `P3DInstruments\x64\Debug\ASK21_Winch.dll`. P3D does not load the DLL from the aircraft folder.
2. **`aircraft.cfg`:** in `SimObjects\Airplanes\ASK 21_SimulatorWinch`, `[General]` needs:
   ```
   CategoryId={22e0950b-abd1-4e5c-af6c-e070fd0a8ebd}
   ControlMapName=ASK21Winch3
   ControlMapFile=Controls\DefaultControlMap.xml
   ```
   The version before the control map lines were added is `aircraft.cfg.bak`.
3. **Control map:** copy `ASK21_Winch\Controls\DefaultControlMap.xml` to `Controls` in the aircraft folder. The copy on this machine is up to date.
4. **Changing the default buttons:** P3D saves its own copy of the map in `%APPDATA%\Lockheed Martin\Prepar3D v5\Controls\Standard.xml` and then ignores changes to our file. After changing the defaults, give the map a new name in both `DefaultControlMap.xml` and `aircraft.cfg`. This is why it's now `ASK21Winch3`. Buttons are numbered from 0 here, so button 2 is the one Windows calls button 3.
5. **Yaw string:** the string in the 3D cockpit is a gauge, `panel\b21_yawstring_v2\yawstring.xml`, drawn on the model's `$PAN4` texture. It used to follow the slip ball, which made it move only about half as far as it should. Its rotation script is now `(A:YAW STRING ANGLE,radians)`. The original is `yawstring.xml.bak`.
6. **`exe.xml`:** in `C:\ProgramData\Lockheed Martin\Prepar3D v5`, starts P3DControl, P3DInstruments and P3DToPDA. Add `-minimised` to each `<CommandLine>` to start them minimised, as P3D has no setting for that and the instructor station no longer does it. Install the new programs first: older ones stop if they're given an option they don't know.

| Control | Press | Release | T.A320 default | Other joysticks |
|---|---|---|---|---|
| Cable release | `CableReleasePull` | `CableReleaseClose` | Button 2 | Button 0 |
| Wheel brake | `WheelBrakeOn` | `WheelBrakeOff` | Button 0 (trigger) | Not assigned |

The aircraft folder also holds an old `add-on.xml` and `ASK21_Winch.dll`, which are no longer used.

## Next steps

1. Fly it in P3D and work through the "Not confirmed" rows above. Try a launch in `P3DWinch` too.
2. Check winch control in P3D. Load the winch glider with P3DControl running and open `http://localhost/p3dapi/winch/status`: it should say `available: true`. Then try the Winch tab, and the Yellow Knob button during a launch.
3. Check the instructor station with P3D: that it starts P3D with the default scenario, lists the scenarios, that Kill P3D closes it, and that a release build closes P3D and shuts down the PC.

## To investigate

### Glider froze during a launch on the simulator (reported 31 December 2026)

With the release DLL on the simulator (Windows 10), the launch started correctly. At roughly 60 knots and a couple of hundred feet the glider stopped responding to the controls. Its attitude was frozen, and it kept rising vertically without moving forward. **The cause isn't known.**

- **Ruled out:** the station's Slew tab wasn't in use. WinchX was shut down before the launch, and can't have left a freeze behind because the DLL won't launch while one is set. The simulator has the same P3D version as the development PC, 5.4.9.28482.
- **Not reproduced:** 400 simulated launches with the release code, in the harness with a fake P3D, and several launches in P3D on the development PC with the same release DLL plus logging. One reached 1,200 ft.
- **The log:** the DLL now writes `ASK21_Winch.log` beside itself, and shows "Winch launch stopped: ..." in red if something interrupts a launch. Both work in P3D.

Tests in P3D on the development PC, 31 December 2026. In every one the glider stopped dead and stayed at the same height, **unlike on the simulator, where it kept rising**:

| Test | Attitude | Forward | Height |
|---|---|---|---|
| Slew on (Y) | Frozen | Stopped | Stopped |
| Position frozen (Ctrl+Shift+P) | Frozen | Stopped | Stopped |
| Lat/lon only frozen (`FREEZE_LATITUDE_LONGITUDE_SET`) | Frozen | Stopped | Stopped |
| Crash, on landing | Frozen | Stopped | Stopped |

So once the DLL stops flying the glider, P3D leaves it where it is, and something else must have been raising it. What the simulator's log shows after it freezes should tell which:

| Log | Cause |
|---|---|
| "slew is on", height rising | Slew with a climb command. The main suspect: on the development PC, joystick button 2 is "slew up" in slew, and on the Teensy that's the gear lever's "up" switch. |
| Moved by another program, or a freeze with height rising | Another program setting the height, such as a script or `P3DWinch` |
| Mode normal, height rising, "sent" the same as P3D's position | The DLL still flying it, but wrongly. "Flight model has replaced ... invalid numbers" means a calculation failed. |
| Mode normal, "sent" different from P3D's position | P3D not doing what the DLL asks. Look for "P3D refused to ...". |
| Lines stop, or "updates" falls to almost nothing | P3D no longer updating the DLL |

"Sent" is the position the flight model last asked P3D for, and "updates" is how often P3D has called the DLL since the previous line. The log also has SimConnect and sound failures. In a launch to 1,460 ft in P3D on the development PC, "sent" matched P3D's position on every line and nothing was refused.

**Next visit:** take `P3DInstruments/x64/ForSimulator` (not in git) and follow its `READ ME FIRST.txt`. Run `Check.cmd` before starting P3D, as versions of P3DControl from before 31 December 2026 overwrite the day's log when they start. It collects the flight log, P3DControl's logs (without the logons), the instructor station's messages and errors, the joystick assignments and the likely programs. Note the scenario, whether crash detection is on, and whether anyone had just moved the gear lever or touched the keyboard.

### Airbrake lever on the simulator

The Teensy sends the airbrake lever on the Z axis (`joystick.ino`), but the `Generic` map in `DefaultControlMap.xml`, for joysticks other than the T.A320, has `Spoiler` on the slider, which is the throttle knob. So by default the lever does nothing, and the knob may open the airbrakes slightly.

- **Wanted:** the same assignments as the original K21. They're saved in P3D on the simulator, in `Standard.xml`; `Check.cmd` brings back a copy.
- **Don't guess the direction.** If it's the wrong way round, closing the lever opens the airbrakes and puts the wheel brake fully on.
- **When changing it,** give the map a new name (see P3D setup below).

### Installing on a PC without Visual Studio

Use the release build: a debug build needs runtime files that only come with Visual Studio, so P3D can't load it. The release build needs the x64 Visual C++ 2015-2022 Redistributable, which the simulator now has.

### The DLL's own use of SimConnect

Decided on 31 December 2026 to leave this as it is for now. P3DControl is a separate program, so SimConnect is the right link for it, and the DLL needs a connection as the other end. The DLL also uses that connection for two things of its own: the on-screen text and the scenario reset after a crash.

- **Problem:** if SimConnect doesn't open, that's only reported to a debugger. A crash would still stop the glider, but with no message and no reset. It isn't known whether this has happened.
- **Possible changes, not made:** put SimConnect failures and exceptions in `ASK21_Winch.log`, and don't stop the glider after a crash if there's no connection to reset it.
- **Alternative for the reset:** `LoadScenario` in the PDK's `IScenarioManagerV453` could reload the current scenario without SimConnect. It may be slower than `SITUATION_RESET`. No simple PDK call was found for the on-screen text.

## Open questions

- Is P3D's wind vector (`m_vWind`) the way the wind blows, as the DLL assumes, or where it comes from? The SDK doesn't say. Check with a parked glider: a headwind should show on the ASI, and a crosswind from the right should blow the yaw string left.
- Does the station's Yellow Knob button release the winch cable? Probably not: P3D gives two SimConnect errors when the DLL starts, an unknown name (7) then an unknown ID (3), and their packet numbers match the DLL's request for `TOW_PLANE_RELEASE`. P3DControl asks for the same name, so may have the same trouble. Try the button during a launch. The Winch tab doesn't depend on it.
- Is the Teensy's cable release P3D button 0? It's the first button in `joystick.ino`, so it should be.

- After a scenario reset changes the winch glider to another aircraft, P3D seems to keep the winch glider's joystick assignments, so the joystick does nothing. Its saved assignments aren't affected. Does choosing the aircraft again in the Vehicle screen fix it? Using a scenario saved with the winch glider should avoid it.

## Known gaps

- The model weighs 687 kg, but the ASK21's maximum is 600 kg. That affects its speeds and G.
- The wheel doesn't turn and the canopies don't open, because the DLL doesn't provide `CENTER WHEEL ROTATION ANGLE`, `CENTER WHEEL RPM` or `EXIT OPEN`.
- `P3DWinch` can start another launch when the release is let go after a ground-run abort. The DLL guards against this.
- The Python test `test_rolling_right_positive_yaw` fails (32 of 33 pass). It was failing before this work.
- The launch settings are fixed: 1,200 m to the winch, 10,000 N weak link and 80% power.

## Testing

Build commands are in `CLAUDE.md`. Close P3D before rebuilding the DLL, as it locks the file.

The harness drives the real `WinchableGlider` through a fake P3D object. It is **not in the repo**: it's in a temporary folder that can be cleared at any time, `C:\Users\bruce\AppData\Local\Temp\claude\s\963631155418\scratchpad\slew`. `test.cpp` covers slew, timing, controls and animation, `launch.cpp` covers launches, sounds and properties, `inst.cpp` the instrument readings, and `crash.cpp` limits and crashes. It would need tidying up before being added to the repo.

A second one, in `rig` beside it, runs the real P3DControl, DLL code and Winch panel against a fake SimConnect: `build.py`, then `test.py`. `st/go.py` runs a debug build of the whole station off-screen, with a dummy program in place of P3D. Never do that with a release build, as it shuts the PC down when it closes.
