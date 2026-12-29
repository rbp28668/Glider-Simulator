# Moving the instructor station onto the web API

Which parts of the instructor station (`CGC_Sim_IOS`) talk straight to P3D, which go through P3DControl's web API, and what would have to change for everything to use the API.

**Progress:** all five steps are done, but not yet tried in P3D. The summary, tables and line numbers below describe the station before them.

Written on 29 December 2026 from reading the code on `winch-pdk` (commit `47224fa`) and the P3D v5.4 SDK documentation. Nothing was run against P3D. The weather text problem below was reproduced by running the station's and P3DControl's own weather code.

## Summary

- **Already on the API:** the winch, failures, rewind, engine and throttle, traffic, recorded traffic, tug wave-off, aerotow scripts, and the airspeed and altitude display.
- **Straight to P3D (SimConnect):** pause, slew, cable release, plain aerotow request, reset, snapshots, loading scenarios, freeze position, wind, and all the notifications (paused, reset, crashed, P3D closing).
- **Neither:** starting and closing P3D, shutting down the PC, and listing scenarios and scripts, which the station does by reading files.
- **Most of the move is easy.** Every button that sends an event already has an API equivalent, and so do scenarios and snapshots.
- **Three things need new API commands:** a status report, reading the wind, and setting the wind.
- **One thing can't move:** starting P3D. P3D starts P3DControl, so there is no API until P3D is running.
- **Main cost:** P3DControl becomes essential. Today pause, slew and cable release still work if it has stopped. It needs to be made more robust first.

## What uses which method now

Line numbers are in `CGC_Sim_IOS/CGC_Sim_IOS/`. "Main" is `MainWindow.xaml.cs` and "Sim" is `Simulator.cs`.

### Flight tab and the display at the bottom

| Function | Method | How |
|---|---|---|
| Toggle Pause | **Both** | `PAUSE_TOGGLE` direct. If rewound, also `position/set` by API (Main:1135) |
| Request Aerotow, script chosen | API | `script/run` (Main:880) |
| Request Aerotow, no script chosen | **Direct** | `TOW_PLANE_REQUEST` (Main:876) |
| Waggle tug's wings (same button, on tow) | API | `tug/wave` (Main:888) |
| Yellow Knob (cable) | **Direct** | `TOW_PLANE_RELEASE` (Main:1236) |
| Reset Flight | **Both** | `position/clear` by API, then `SITUATION_RESET` direct (Main:1239) |
| Save Snapshot | **Direct** | `FlightSave("Temp")` (Main:1248) |
| Recall Snapshot | **Both** | `position/clear` by API, then `FlightLoad("Temp")` direct (Main:1251) |
| Rewind buttons and slider | API | `position/available`, `position/back` |
| Toggle Freeze Position | **Direct** | `FREEZE_LATITUDE_LONGITUDE_TOGGLE` (Main:1346) |
| Fail ASI, altimeter, pitot, electrics | API | `failures/...`, and `failures/current` for the button text |
| Engine start, stop and throttle | API | `cmd/ENGINE_AUTO_START`, `cmd/ENGINE_AUTO_SHUTDOWN`, `cmd/THROTTLE_SET` |
| Showing or hiding the engine controls | **Direct** | Reads `Number Of Engines` (Main:457, 672) |
| Airspeed, altitude, on ground, on tow | API | `position/current` |

### Other tabs

| Function | Method | How |
|---|---|---|
| Winch tab | API | `winch/...` |
| Scenarios: list | **Files** | Reads `IOS_*.fxml` in P3D's documents folder (Main:802) |
| Scenarios: load | **Both** | `position/clear` and `failures/clear` by API, `FlightLoad` direct (Main:786) |
| Weather: read the wind | **Direct** | `WeatherRequestInterpolatedObservation` at the glider (Sim:259) |
| Weather: set the wind | **Direct** | `WeatherSetObservation` on the global station (Sim:271) |
| Traffic | API | `traffic/aircraft`, `traffic/launch` |
| Recorded traffic | API | `igc/list`, `igc/traffic`, `igc/clear` |
| Slew: all buttons | **Direct** | `SLEW_...` events, plus `PAUSE_TOGGLE` (Main:1144-1223) |
| Tools: Launch P3D | **Local** | Starts the program named in `App.config` (Sim:225) |
| Tools: Kill P3D | **Local** | Closes P3D's window (Sim:247) |
| Aerotow script list | **Files** | Reads the script folder (`LuaScriptManager.cs:37`) |

### Behind the scenes

| Function | Method | How |
|---|---|---|
| The timer for all regular updates | **Direct** | P3D's 6 Hz event (Main:439, 594). Even the API polling depends on it. |
| Paused or running | **Direct** | `Pause` notification (Main:633). Sets the button text and enables rewind. |
| Reset, crash reset | **Direct** | Notifications (Main:610-620). Clear the failures, rewind text and field height. |
| P3D is ready, P3D has closed | **Direct** | Opening the connection, and its quit message (Main:336, 538) |
| Whether tabs load and some buttons work | **Direct** | Check `SimConnection != null`, even on tabs that only use the API |
| Minimising windows, closing WinchX's dialog, PC shutdown | **Local** | Windows calls. Nothing to do with P3D's interface. |

**Unused code**, which can be deleted instead of moved: `Button_Click_1` (changes aircraft), `Button_Request_Winch_Click`, `Button_Slew_Click`, `Button_Slew_Rotate_Leftt_PreviewMouseUp`, `Button_Weather_Test_Click`, `BuildWeatherThemesList`, `CMD_Pause` and `CMD_Freeze_Lat_Long`.

## What the API already covers

| Station function | API call | Notes |
|---|---|---|
| Pause | `cmd/PAUSE_ON`, `cmd/PAUSE_OFF` | Better than toggling: a lost or repeated press can't leave it the wrong way round |
| Slew | `cmd/SLEW_ON`, `cmd/SLEW_OFF`, `cmd/SLEW_LEFT` and so on | Every slew event the buttons send is in P3DControl's list |
| Yellow Knob | `cmd/TOW_PLANE_RELEASE` | Also drops the winch cable |
| Aerotow | `cmd/TOW_PLANE_REQUEST` | |
| Reset | `cmd/SITUATION_RESET` | |
| Freeze position | `cmd/FREEZE_LATITUDE_LONGITUDE_SET?value=1` or `0` | Or keep the toggle |
| Load a scenario | `scenario/load?file=IOS_x.fxml` | Takes a file name in P3D's documents folder, so no path is needed |
| Save, recall snapshot | `scenario/save?file=Temp&title=Snapshot`, `scenario/load?file=Temp` | The same SimConnect calls as now |
| List scenarios | `scenario/list?filter=IOS_` | Gives file name, title and description |
| List scripts | `script/list?filter=IOS_` | The station still takes the description from the file name |
| Close P3D | `cmd/ABORT` | "Quit without a message", according to the SDK |

## What P3DControl needs

### 1. Make it robust (done)

Testing this found more faults, also fixed: P3DControl stopped answering if a client gave up on a request, after a POST with a body, or after a script with a syntax error or `threaded=false`.

| Change | Why |
|---|---|
| Catch exceptions in `CommandInterpreter::process` and reply `FAILED` | A bad number such as `value=abc` throws an exception that nothing catches, which should end P3DControl (`APIParameters.cpp`). P3D only starts it once, so it wouldn't come back. |
| Remember the aircraft list | `traffic/aircraft` opens every aircraft's config file each time it's called. One thread answers all requests, so a press of Pause would wait behind it. |

### 2. New: `sim/status` (done)

One call that replaces the notifications, the engine count and two of the existing polls (`position/current` and `failures/current`):

```json
{
  "status": "OK",
  "running": true, "paused": false, "crashed": false, "slewing": false,
  "engines": 0, "on_ground": true, "on_tow": false,
  "airspeed": 0, "altitude": 254, "latitude": 52.18, "longitude": -0.11,
  "failures": { "airspeed": 0, "altimeter": 0, "electrical": 0, "pitot": 0 },
  "resets": 3
}
```

- **Already known to P3DControl:** running, paused, crashed, position, on tow and failures.
- **To add:** a data request for `NUMBER OF ENGINES` and for whether slew is active. Use a separate request from `SimState`, whose one-second period sets how far back rewind can go (600 records).
- **`resets`** is a count that goes up at each `SITUATION_RESET` and `CrashReset`. The station clears its failures and rewind text when it changes, so it can't miss one between polls. P3DControl doesn't listen for `SITUATION_RESET` yet, so it would need a SimConnect notification group, as the winch DLL has.

As built: `SimStatus` collects the report, `SimMessageHandler` replies to HTTP, and Lua has `sim.status()`. Engines and slew are read every sixth frame. `failures` also has `turn_coordinator`.

### 3. New: `weather/here` (done)

Returns the wind at the glider: `direction`, `speed`, `gust` and `turbulence`.

The existing `weather/request_global` isn't the same. It returns the global weather as last seen when the sim started or was unpaused, not the weather at the glider.

P3D answers this request later, on another thread. The handler should send the request, wait up to about a second for the matching reply, and otherwise return `FAILED`. The reply must be matched by request ID, because `WeatherStations::update` ignores any station it doesn't know.

### 4. New: `weather/set_wind` (done)

`weather/set_wind?direction=270&speed=10&gust=15&turbulence=L`

P3DControl builds the weather text and sends it to the global station. The existing commands don't fit:

- **`weather/set_global_metar` refuses the station's text.** The station makes a mistake when it builds it: `MetarWind.Extension` (Sim:528) reads the wrong character for wind shear, so `&D985NG` becomes `&D3000N5`. P3DControl's parser rejects that. The station sends this same faulty text straight to P3D today, and I don't know what P3D makes of it.
- **`weather/update_global` keeps the winds aloft.** The station removes them, so the result would differ.

**Decided:** setting the surface wind still removes the winds aloft, as before.

This also lets about 540 lines of weather parsing go from `Simulator.cs`.

Add Lua versions of all three new commands, and describe them in `EVENTS.md`.

## What the station needs

| # | Change | Detail |
|---|---|---|
| 1 | Fix how requests are built and sent (done) | `RunCmdAsync` (Sim:924) uses `HtmlEncode`, so `&`, `%`, `+` and `#` in a value arrive wrong. Use `Uri.EscapeDataString`. Add a timeout of a few seconds (the default is 100) and return failure reasons, as `CMD_Winch` does. |
| 2 | Send commands one at a time, in order (done) | See below. This is the change most likely to cause trouble if missed. |
| 3 | Use its own timer (done) | A `DispatcherTimer` replaces the 6 Hz event, polling `sim/status` and skipping a poll if the last one hasn't been answered. |
| 4 | Work out changes from the status (done) | Compare each status with the last one, and run the code now in `SimCon_OnRecvEvent` when `paused` or `resets` changes. |
| 5 | Replace `SimConnection != null` (done) | With "P3DControl answered recently and P3D is running". Show clearly when it isn't answering. |
| 6 | Get the scenario and script lists from the API (done) | They then arrive after P3D starts, so fill them in when it connects. |
| 7 | Default scenario (done) | See below. |
| 8 | Close P3D with `cmd/ABORT` (done) | Wait for the reply before the program exits, or the request may never be sent. Keep closing the window as a fallback. |
| 9 | Remove SimConnect (done) | `IsAcceptingConnections`, the handlers, `Struct1`, the `EVENTS` list, the window message hook and the DLL reference. The station then no longer needs the P3D SDK to build. |

### Order matters

SimConnect keeps the order that calls are made in, but separate web requests may not arrive in order. `RunCmdAsync` now queues commands, so these are safe as long as everything goes through it:

- **Slew:** the first press sends up to three events (`PAUSE_TOGGLE`, `SLEW_TOGGLE`, then the direction). If they arrive out of order the glider won't move as expected.
- **Loading and resetting:** the rewind history should be cleared before the new scenario loads.
- **Resuming after a rewind:** `position/set` already unpauses the sim, so when rewound the station sends only that. A `PAUSE_TOGGLE` after it would **pause it again**.

The queue waits for each reply before sending the next command. Status polls use `QueryAsync`, which doesn't wait.

### Starting P3D

P3D starts P3DControl from `exe.xml`, and P3DControl closes when P3D does, so the station must go on starting P3D itself.

The station also picks a default scenario (a file with `_DEFAULT_` in its name) to start P3D with, before the API exists. Either put the default's name in `App.config`, or keep reading the folder for that one purpose. The setting is simpler.

If the station is ever to run on **another PC**, starting P3D and the PC shutdown on closing would both act on the wrong computer. That would need a small separate program on the simulator PC, and is best left until it's wanted.

## Suggested order

Each step leaves a working station.

| Step | Work | Size |
|---|---|---|
| 1 | Make P3DControl robust. Fix encoding, timeouts and ordering in the station. | Done |
| 2 | Move what the API already covers: pause, slew, cable, aerotow, reset, freeze, scenarios and snapshots | Done |
| 3 | Add `sim/status`, then the station's own timer and change detection | Done |
| 4 | Add `weather/here` and `weather/set_wind`, and remove the weather parsing | Done |
| 5 | Lists from the API, default scenario setting, closing P3D, and removing SimConnect | Done |

### What step 2 changed

- **Pause** sends `PAUSE_ON` or `PAUSE_OFF`, and **slew** sends `SLEW_ON` or `SLEW_OFF`, instead of toggles. If P3DControl doesn't accept `SLEW_ON`, the next press tries again.
- **Scenarios** are loaded by file name from P3D's documents folder. If P3DControl refuses, the failures and airfield are left as they were.
- **Freeze position** is still a toggle, because the station doesn't know whether it's on.
- **If P3DControl stops answering**, these buttons do nothing. Step 3 made the station say so.
- **Removed as unused:** `Button_Slew_Click`, `Button_Slew_Rotate_Leftt_PreviewMouseUp`, `Button_Request_Winch_Click`, `CMD_Pause` and `CMD_Freeze_Lat_Long`.

### What step 3 changed

- **Status:** the station asks for `sim/status` 6 times a second on its own timer (`PollP3DControl` in `MainWindow.xaml.cs`), one request at a time. It replaces P3D's 6 Hz event, the engine count, `position/current` and `failures/current`.
- **Changes:** `ShowStatus` compares each status with the last one. A change in `paused` updates the Pause button and rewind, and a change in `resets` clears the failures.
- **Connection message:** shown above the airspeed on every tab. It says if the station is waiting for P3D, or if P3DControl is slow (2 seconds), isn't answering, or is too old to have `sim/status`. The airspeed and altitude show `-` when there's no answer.
- **Reconnecting:** the station picks up by itself when P3DControl starts or restarts.
- **Slew:** if slew is turned off in P3D, the next press on the Slew tab turns it on again.
- **SimConnect** was then only used for wind, and to know that P3D has started or closed.

### What step 4 changed

- **Reading the wind:** the Weather tab uses `weather/here`. If P3D doesn't answer, it tries again every 2 seconds while the tab is showing. A reply that arrives after the instructor has moved a slider is ignored.
- **Setting the wind:** Set Wind uses `weather/set_wind`. If it's refused, the button can be pressed again.
- **Same as before:** the change takes 10 seconds, the winds aloft are removed, and the surface wind applies up to 3000 m, so it's the wind for the whole flight.
- **Different from before:**
  - The wind shear letter is now correct.
  - The rest of the weather is read when the wind is set, not when the tab was opened.
  - A variable direction range (`240V300`) is removed, as it was around the old direction.
- **Removed:** all the weather parsing in `Simulator.cs`.
- **SimConnect** was then only used to know that P3D has started or closed.

### What step 5 changed

- **Lists:** the station gets its scenarios and scripts from P3DControl each time it connects, so they appear once P3D is running. It keeps the instructor's choices if nothing has changed.
- **Default scenario:** `DefaultScenario` in `App.config` replaces looking for `_DEFAULT_` in the file names. `P3DDocuments` has gone, as P3DControl knows the folder. If the name has spaces, it's quoted as the SDK describes.
- **Closing P3D:** Kill P3D, and closing a release build, send `cmd/ABORT`. If that's refused, or P3D is still running after 10 seconds, the station closes P3D's window as before.
- **P3D running or not:** the station looks for the `Prepar3D` process. The connection message can now also say that it's waiting for P3DControl to start.
- **SimConnect** has gone from the station, so it builds without the P3D SDK.
- **Fixed in P3DControl:** a damaged scenario file could crash it when listing scenarios, and a list with nothing in it was reported as a failure.

**Testing:** the fake SimConnect rig used for the winch can cover most of steps 1 to 5 without P3D. These need the real simulator: slew, wind (including winds aloft), snapshots, reset, `cmd/ABORT`, and starting and closing.

## What you gain and lose

| Gain | Lose |
|---|---|
| One way of talking to P3D, which scripts can use too | Pause, slew and cable release stop working if P3DControl does |
| No SimConnect or P3D SDK in the station | P3D's instant notifications. Changes show at the next poll, about 0.2 s. |
| The station could run on another PC, except for starting P3D and shutting down | A short extra delay on each press (not measured) |
| Less code, and testable without P3D | |

The first loss matters most, as Pause is what an instructor reaches for when something goes wrong. Step 1 reduces the risk, P3D's own pause key still works, and the station should make it obvious when P3DControl isn't answering.

If that isn't acceptable, stop after step 4 and keep a direct connection only for pause and cable release.

## Other problem found

The two **rotate** buttons on the Slew tab don't rotate. They're connected to the same code as the left and right buttons (`MainWindow.xaml:153-154`), so they move the glider sideways. The events needed are `SLEW_HEADING_PLUS` (right) and `SLEW_HEADING_MINUS` (left). It's worth fixing whether or not the rest goes ahead.
