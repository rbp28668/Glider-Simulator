# Glider-Simulator
Software for virtual instruments, add-ons to Prepar3D (P3D), winch launch simulation and joystick interfacing for the Cambridge Gliding Centre (CGC) simulator.  There are a number of sub-projects here, each built separately.

| Folder | Purpose | Technology |
|---|---|---|
| [CondorInstrumentsJFX](#condorinstrumentsjfx) | Virtual glider instrument panels | Java 17, JavaFX |
| [CondorInstrumentsController](#condorinstrumentscontroller) | Switches instrument panels remotely | Java |
| [P3DInstruments](#p3dinstruments) | P3D add-ons, including the winch launch | C++, Visual Studio |
| [CGC_Sim_IOS](#cgc_sim_ios) | Instructor station | C#, WPF |
| [python_model](#python_model) | ASK21 flight and winch model | Python |
| [joystick](#joystick) | USB joystick firmware | Teensy / Arduino |

## How it fits together
These are the default ports:

| From | To | Connection |
|---|---|---|
| Condor, `P3DInstruments` or `python_model` | `CondorInstrumentsJFX` | UDP port 55278 |
| `CondorInstrumentsController` or `P3DControl` | `CondorInstrumentsJFX` | UDP port 55278 (panel changes) |
| `CGC_Sim_IOS` | `P3DControl` | HTTP, `http://localhost/p3dapi/` |
| `P3DToPDA` | PDA or other navigation device | Serial, or UDP/TCP port 4353 |

## CondorInstrumentsJFX
This uses JavaFX to draw virtual glider instruments on a screen.  The instruments are photographs of real K21 instruments (KFY and HTV at Cambridge Gliding Centre) with the needles cut out with the GIMP and re-inserted afterwards according to what the instrument should be reading.  This uses an extended Condor data format so can work with the Condor simulator or a P3D plugin that generates the same format.  This uses JavaFX as it's possible to get this running on a Raspberry Pi with hardware acceleration.

To build it with Maven, then run it on Windows (PowerShell, from the top-level folder):

```powershell
mvn -f CondorInstrumentsJFX/pom.xml clean package
$env:FX_LIB = 'C:\Program Files\Java\javafx-sdk-17.0.17\lib'   # your JavaFX SDK lib folder
Set-Location CondorInstrumentsJFX
.\run.cmd
```

See [its own README](CondorInstrumentsJFX/README.md) for more detail.

## CondorInstrumentsController
This allows control messages to be sent to CondorInstrumentsJFX to change panel.  Typically used to switch between VFR and cloud flying panels.  For example, to select panel 1 (from the `CondorInstrumentsController` folder):

```
java -jar CIJFXSend.jar --host 192.168.2.2 Panel 1
```

## P3DInstruments
A Visual Studio solution containing the P3D add-ons:

* **P3DInstruments** generates Condor style instrument data packets from P3D.
* **P3DToPDA** sends NMEA (GPS) data from P3D over serial, UDP or TCP.
* **P3DControl** allows P3D to be controlled remotely by HTTP, by UDP messages (port 3000) or by Lua scripts.
* **P3DWinch** simulates a winch launch.  It is a separate program that connects to P3D using SimConnect.  Run it with P3D already running; it lists its command line options when it starts.
* **ASK21_Winch** is a newer version of the winch launch that runs inside P3D as a PDK plugin.  This is work in progress and has not yet been fully tested.
* **FlightModel** is the ASK21 flight model and winch physics library shared by P3DWinch and ASK21_Winch.  See [WinchSimulation.md](P3DInstruments/FlightModel/WinchSimulation.md) for how it works.
* **P3DCommon** contains shared SimConnect and networking code.
* **P3DWebApiDriverDemo** is a small C# example of calling the P3DControl web API.

P3D starts P3DControl, P3DInstruments and P3DToPDA from its `exe.xml`.  Add `-minimised` to their `<CommandLine>` there to start them with their windows minimised.

To build, you need Visual Studio with the v142 (VS 2019) C++ toolset and the Prepar3D v5 SDK.  Set the `P3DSDK` environment variable to the SDK folder, then open `P3DInstruments/P3DInstruments.sln` and build the x64 configuration.

## CGC_Sim_IOS
The instructor operating station: a Windows application for controlling the simulator.  It has tabs for flight, winch, scenarios, weather, traffic, recorded traffic, slew and tools.

To build, open `CGC_Sim_IOS/CGC_Sim_IOS.sln` in Visual Studio.  It needs .NET Framework 4.8, but not the Prepar3D SDK.  It controls P3D through `P3DControl`, so build both from the same version.

Settings for each machine are in `App.config`, which becomes `CGC_Sim_IOS.exe.config` beside the built program: `P3DProgram` (the P3D program to start), `DefaultScenario` (the scenario to start P3D with) and `P3DControlUrl`.

A release build shuts down the PC when it's closed.  A debug build doesn't.

## python_model
A Python version of the ASK21 flight and winch model, with its own simple display.  It can be flown with a joystick or the mouse, and it sends instrument data to CondorInstrumentsJFX.  The model is described in [SIMULATION_DOCUMENTATION.md](python_model/docs/SIMULATION_DOCUMENTATION.md).

To run it, and its unit tests (PowerShell, from the `python_model` folder):

```powershell
py -3 -m pip install pyglet
py -3 main.py

$env:PYTHONPATH = "."
py -3 -m unittest discover -s tests -t .
```

`glider_winch_model.py` is a separate winch calculation that also needs `numpy` and `scipy`.

## joystick
An Arduino sketch that makes a Teensy board appear as a USB joystick, connecting the simulator's controls and switches to the PC.  Build it with the Arduino IDE, with Joystick selected in the "Tools > USB Type" menu.

## Licence
GNU General Public License v3, see [LICENSE](LICENSE).
