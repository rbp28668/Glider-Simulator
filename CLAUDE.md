# Glider-Simulator

Virtual instruments, Prepar3D (P3D) add-ons, an instructor station and joystick firmware for the Cambridge Gliding Centre (CGC) glider simulator. The parts are separate programs, built separately; most talk over UDP, HTTP or SimConnect.

## Components

| Path | What it is |
|---|---|
| `P3DInstruments/` | Visual Studio C++ solution, see below |
| `CondorInstrumentsJFX/` | JavaFX K21 instrument panels, driven by Condor-format UDP packets (port 55278) |
| `CondorInstrumentsController/` | Small Java CLI that sends panel-change messages to the above |
| `CGC_Sim_IOS/` | C# WPF instructor station (.NET Framework 4.8); controls P3D only through P3DControl's web API |
| `python_model/` | Python ASK21 flight and winch model with a pyglet UI; Python counterpart of the C++ `FlightModel` |
| `joystick/` | Teensy USB joystick sketch (Arduino IDE, USB Type = Joystick) |

Projects in `P3DInstruments/P3DInstruments.sln`:

- `FlightModel` (static lib): core ASK21 flight model and winch physics. See `FlightModel/WinchSimulation.md`.
- `P3DWinch` (exe): runs `FlightModel` out of process, connected through SimConnect.
- `ASK21_Winch` (DLL): runs `FlightModel` inside P3D as a PDK SimObject (`WinchableGlider`).
- `P3DCommon` (static lib): shared SimConnect wrappers and networking.
- `P3DInstruments` (exe): sends Condor-format instrument packets from P3D.
- `P3DControl` (exe): remote control of P3D by UDP (port 3000), HTTP (`http://localhost/p3dapi/`) and Lua scripts. See `P3DControl/EVENTS.md`.
- `P3DToPDA` (exe): sends NMEA GPS data over serial, UDP or TCP.

## Build and test

Use x64 for C++. It needs the v142 toolset and the `P3DSDK` environment variable pointing at the P3D v5 SDK. If `MSBuild` is not on PATH, find it with `vswhere`.

```powershell
# C++ (from the repo root)
MSBuild P3DInstruments\P3DInstruments.sln /p:Configuration=Debug /p:Platform=x64 /m

# Java instruments; run.cmd also needs FX_LIB set to the JavaFX SDK lib folder
mvn -f CondorInstrumentsJFX/pom.xml clean package

# Python tests (from python_model/)
$env:PYTHONPATH = "."; py -3 -m unittest discover -s tests -t .
```

- Some files in `python_model/tests` are standalone scripts or plain functions that `unittest` does not run.
- The C++ `Test*Effect` classes in `FlightModel` are compiled but nothing calls them, and `P3DWinch -test` only prints a message.
- Code that talks to P3D can only be fully tested with the simulator running. Say so rather than claiming it works.

## Conventions and pitfalls

- The flight model uses SI units and quaternions. Earth frame is North-East-Down, so altitude = -Z. Body frame is X forward, Y right, Z down. See `python_model/docs/SIMULATION_DOCUMENTATION.md`.
- P3D often works in feet: convert at the boundary, not inside `FlightModel`.
- `FlightModel` is shared by `P3DWinch` and `ASK21_Winch`, so build both after changing it. Consider whether `python_model` needs the same change.
- `SimplePlayer`, `state_input` and `state_output` exist in both `P3DWinch/` and `FlightModel/`. Only the `P3DWinch/` copies are compiled.
- Do not edit vendored code: `lua-5.4.4`, `jsoncpp`, `rapidxml-1.13`, `packages`.

## Delegating to cheaper models

Use subagents on lower-capability models when it makes sense; this is standing permission to spawn them.

- **Haiku**: read-only scanning, such as finding usages, surveying a component or summarising files and logs. Prefer the `Explore` agent.
- **Sonnet**: well-specified code generation, such as boilerplate, repetitive edits, tests that follow an existing pattern, or porting a settled change between Python and C++.
- **Keep in the main session**: flight and winch physics, sign and frame conventions, COM/PDK lifetime, threading, design decisions and final review.
- Do small jobs directly: a few greps or a single-file edit cost less than briefing an agent.
- Give each agent exact paths, constraints and the expected output, and ask for `file:line` references. Run independent scans in parallel, but never let two agents edit the same files.
- Check the results before relying on them: verify key claims, review diffs, and build or run the tests.
