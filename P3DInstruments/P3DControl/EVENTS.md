# How P3DControl sends events

Notes for work on the instructor station (`CGC_Sim_IOS`) and Lua scripts. Written on 28 December 2026 from reading the code and the P3D v5.4 SDK documentation. Nothing here was run against P3D. The winch section was added the next day.

## The short version

HTTP, UDP and Lua all end up in the same place, `P3DEventCommand::dispatchEvent` (`P3DEventCommand.cpp:159`), which looks the name up in a **fixed list** and calls `SimConnect_TransmitClientEvent`.

```
HTTP GET  -> RESTAPI::onGet ------+
UDP 3000  -> MessageThread::run --+-> CommandInterpreter::process -> EventMessageHandler ("cmd") --+
Lua script -> cmd("NAME", value) -----------------------------------> EventMessageHandler::dispatchEvent
                                                                          -> P3DEventCommand -> P3D
```

- A name that isn't in the list is refused, even if P3D knows it. The list is `setupEvents()` in `P3DEventCommand.cpp:20`.
- Events go to the user's aircraft. The `tug` commands send the same list of events to the tug instead.
- "OK" means SimConnect accepted the call. It doesn't mean the aircraft did anything.

## HTTP

```
GET http://localhost/p3dapi/<handler>/<command>?name=value&name=value
```

| To do this | URL (after `/p3dapi/`) |
|---|---|
| Send an event | `cmd/PAUSE_TOGGLE` |
| Send an event with a value | `cmd/THROTTLE_SET?value=8000` |
| Send an event to the tug | `tug/RUDDER_SET?value=0` |
| List the scripts | `script/list` or `script/list?filter=IOS_` |
| Run a script | `script/run?script=IOS_Aerotow_Name.lua` |
| Run a script and wait for it to finish | `script/run?script=Name.lua&threaded=false` |

- **Replies** are JSON: `{"status":"OK"}`, or `"FAILED"` with a `reason`. The HTTP status is 200 either way, so check `status`.
- **Event names** aren't case sensitive. Handler names and their other commands are.
- **`value`** is an unsigned whole number, 0 if left out. Negative numbers such as `-5000` are accepted, for events that take -16383 to +16383.
- **Encoding:** only values are decoded, and only `%XX`. A `+` stays a `+`, so send spaces as `%20`.
- **GET only.** POST doesn't run commands.
- **One at a time:** a single thread answers all requests, so `threaded=false` blocks every other request until the script ends.
- **Setup:** Windows needs a URL reservation once per machine (see `HTTPURL.cpp:12`).
- **Access:** it listens on port 80 on every network address, with no login and `Access-Control-Allow-Origin: *`. That's fine here because the simulator is on an isolated network, and it lets the instructor station run on another PC.

UDP takes the same thing as text, on port 3000 unless `-port` is given: `cmd/THROTTLE_SET?value=8000`. `|` or `:` can replace `/`. There is no reply.

## Lua

Lua 5.4 with the standard libraries. Scripts live in the `script` folder of P3D's documents folder, for example `Documents\Prepar3D v5 Files\script`. Each run gets its own Lua state, and normally its own thread.

### Sending

```lua
cmd("PAUSE_ON")                    -- to the user's aircraft
cmd("THROTTLE_SET", 8000)          -- optional whole number value
tug.sendCommand("RUDDER_SET", 0)   -- to the tug: value required, name in upper case
```

`cmd` returns nothing. A failure only goes to the P3DControl log, so a script can't tell.

### Waiting

```lua
sim.registerForEvent("Paused")     -- a P3D system event, not a key event
sim.schedule("start", 5000)        -- ms after the script started
sim.scheduleFromNow("later", 2000) -- ms from now

while true do
  local msg = sim.nextMessage()    -- waits; returns the name
  if msg == "Quit" then break end  -- sent once registerForEvent has been used
  if msg == "later" then cmd("PAUSE_OFF") end
end
```

- Also `sim.hasMessage()`, `sim.sleep(ms)`, `sim.now()` (ms) and `sim.status()` (see [Sim status](#sim-status)).
- Only the event's name arrives, not its data. `Pause` arrives for both pausing and unpausing; use `Paused` and `Unpaused`.
- Scheduled events can be about 100 ms late.
- Scripts can't listen for key events such as `TOW_PLANE_RELEASE`.

### Starting a script

- By HTTP or UDP: `script/run`, as above.
- At startup: `P3DControl -script <path>`, a normal path rather than the `script` folder. It runs before P3DControl starts handling P3D messages, so a startup script that waits for a P3D event never gets it.

## Everything available

| HTTP handler | HTTP commands | Lua |
|---|---|---|
| `cmd` | any listed event | `cmd()` |
| `failures` | `airspeed`, `altimeter`, `electrical`, `pitot`, `turn_coordinator` (`mode=ok`, `fail` or `blank`), `clear`, `current` | `failures` functions; `clear` is `clear_all` |
| `igc` | `list`, `traffic`, `replay`, `clear`, `start`, `stop` | the same |
| `log` | `logon`, `logoff`, `info`, `warn`, `error` | `info`, `warn`, `error` |
| `panel` | `send` (`host`, `port`, `cmd`) | `panel.send(host, port, cmd)` |
| `position` | `current`, `available`, `start`, `stop`, `clear`, `set`, `back`, `load`, `save`, `list`, `up`, `down` | the same |
| `record` | `record`, `play`, `stop`, `analyse`, `list` | the same |
| `scenario` | `load`, `save`, `list` | the same |
| `script` | `list`, `run` | none |
| `sim` | `status` | `status`, and the functions under [Waiting](#waiting) |
| `thermal` | `drop` | the same |
| `traffic` | `launch`, `aircraft` | the same |
| `tug` | `steer` (`speed`, `heading`), `wave`, `waggle`, any listed event | `setDesiredSpeed`, `setDesiredHeading`, `waveOff`, `waggle`, `sendCommand`, `hasReleased` and getters |
| `winch` | `status`, `launch`, `release`, `power`, `fade`, `wing_drop` | `status`, `launch`, `release`, `setPower`, `fade`, `dropWing` |
| `weather` | `here`, `set_wind` (see [Wind](#wind)), `themes`, `theme`, `set`, `update`, `stations` and others | similar, in camelCase |

The Lua names are registered at the top of each `*Scripting.cpp`; the HTTP commands are in `run()` in each `*MessageHandler.cpp`.

## What the instructor station does now

Everything goes through P3DControl. The station only starts P3D itself, as P3DControl isn't running until then.

- **Sending:** `SendEvent("PAUSE_ON")` in `MainWindow.xaml.cs` sends an event. Everything goes through `SimRestConnection.RunCmdAsync(string[])` in `Simulator.cs`, which takes `{ handler, command, "name=value", ... }`.
- **Closing P3D:** `cmd/ABORT`. If that is refused, or P3D is still running after 10 seconds, it closes P3D's window.

It asks for `sim/status` 6 times a second, and works out what has changed from that.

It gets `scenario/list` and `script/list` each time it connects (`LoadLists`), taking only scripts with names like `IOS_<type>_<description>.lua`. Only `IOS_Aerotow_...` scripts appear in the aerotow list (`Button_Request_Aerotow_Click` in `MainWindow.xaml.cs`).

`RunCmdAsync` sends commands one at a time in order, and drops any that have waited more than 2 seconds for earlier ones. `QueryAsync` is for reading information, and doesn't wait for commands. Both encode the values, give up after 5 seconds, and return null if there was no reply.

## Sim status

`sim/status`, or `sim.status()` in Lua, reports the state of P3D and the user's aircraft. Added on 29 December 2026 and tested against a fake SimConnect, but not yet in P3D.

```json
{"status":"OK","running":true,"paused":false,"crashed":false,"slewing":false,
 "engines":0,"on_ground":true,"on_tow":false,
 "airspeed":0,"altitude":254,"latitude":52.18,"longitude":-0.11,
 "failures":{"airspeed":0,"altimeter":0,"electrical":0,"pitot":0,"turn_coordinator":0},
 "resets":0}
```

- **Units:** knots, feet and degrees. These update once a second; `slewing` and `engines` update several times a second.
- **`running`** is false while P3D is loading a scenario or showing its menus.
- **`resets`** goes up when the scenario is reset, from P3D or by `SITUATION_RESET`, and when P3D finishes resetting after a crash. Compare it with the last value to notice a reset. It starts again from 0 with P3DControl.
- **`failures`** are 0 for working, 1 for failed and 2 for blank. They only show what was set through P3DControl (see the last section).
- **In Lua** the names are `onGround`, `onTow` and `turnCoordinator`, and there's no `status` field.

## Wind

Added on 29 December 2026 and tested against a fake SimConnect, but not yet in P3D.

| HTTP (after `/p3dapi/`) | Lua | What it does |
|---|---|---|
| `weather/here` | `weather.here()` | Surface wind at the user's aircraft: `direction`, `speed`, `gust` and `turbulence` |
| `weather/set_wind?direction=270&speed=10&gust=15&turbulence=L` | `weather.setWind(270, 10, 15, "L")` | Sets the surface wind everywhere |

- **Units:** knots, and degrees that the wind blows from. `direction` is 0 if it's variable, and `gust` is 0 if there are no gusts.
- **Turbulence** is `N` (none), `L` (light), `M` (moderate), `H` (heavy) or `S` (severe).
- **Optional when setting:** `gust` (none if left out), `turbulence` (unchanged if left out) and `seconds`, the time the change takes (10 if left out, and the fifth argument in Lua).
- **Setting the wind removes the winds aloft.** The surface wind then applies up to 3000 m. The rest of the weather is copied from the aircraft's position to the global weather.
- **Failures:** HTTP gives `FAILED` and a `reason`. In Lua, `here` returns `nil, reason` and `setWind` returns `false, reason`.
- **Waiting:** both ask P3D for the weather and wait up to a second. Other web requests wait behind them. They always fail in the `-script` startup script, as P3D's replies aren't read until it has finished.

## Winch control

For the winch glider (`ASK21_Winch.dll`). Added on 29 December 2026 and tested against a fake SimConnect, but not yet in P3D.

| HTTP (after `/p3dapi/`) | Lua | What it does |
|---|---|---|
| `winch/status` | `winch.status()` | See below |
| `winch/launch` | `winch.launch()` | Starts a launch. The glider must be stationary on the ground. |
| `winch/release` | `winch.release()` | Drops the cable |
| `winch/power?value=70` | `winch.setPower(70)` | Winch power, 0 to 100%. Goes back to 80% when a launch ends. |
| `winch/fade` or `winch/fade?seconds=5` | `winch.fade()` or `winch.fade(5)` | Fades the power to nothing, over 10 seconds unless given (up to 60). Only from "all out". |
| `winch/wing_drop?side=left` | `winch.dropWing("left")` | Pushes that wing down (`left` or `right`) until the cable comes off. Only during a launch. |

- **Refusals:** a command that can't be done now is refused. HTTP gives `FAILED` and a `reason`; Lua returns `false, reason` (and `true` if it worked).
- **While paused**, commands are kept and carried out when the sim resumes.
- **`status`** has `available` (the winch glider is running), `stage`, `stage_name`, `ready` (can launch now), `power` (asked for, %), `throttle` (being given now, %) and `tension` (N). In Lua, `stage_name` is `stageName`.
- **Stages** are 0 to 6. In Lua: `winch.IDLE`, `SETTLE`, `CABLE_ON`, `WINGS_LEVEL`, `UP_SLACK`, `GROUND_RUN`, `LAUNCHING`.

A script that launches, then fades the power 8 seconds into the climb:

```lua
local ok, reason = winch.launch()
if not ok then
  log.error(reason)
  return
end

local stop = sim.now() + 60000
while winch.status().stage ~= winch.LAUNCHING do
  if sim.now() > stop then return end
  sim.sleep(200)
end
sim.sleep(8000)       -- real time, so it carries on if the sim is paused
winch.fade(5)
```

### How it reaches the DLL

The DLL opens its own SimConnect connection. The names and layout are shared in `P3DCommon/WinchProtocol.h`, so P3DControl and the DLL must be built from the same version of it.

- **Commands** are SimConnect client events: `CGC.WinchLaunch`, `CGC.WinchRelease`, `CGC.WinchSetPower`, `CGC.WinchFade`, `CGC.WingDropLeft` and `CGC.WingDropRight`.
- **Status** is a client data area, `CGC.WinchStatus`, sent 6 times a second. P3DControl reports `available: false` if there's nothing for 2 seconds.
- **`TOW_PLANE_RELEASE`** also drops the cable, so the instructor station's Yellow Knob button should work. P3D seems to refuse the DLL's request for this event, though: see the open questions in `handover.md`.

The DLL's own property events (`WinchPowerUp`, `CableReleasePull` and so on) are for keys and buttons, and still can't be sent with `cmd`.

## Problems found while reading (not fixed)

| Problem | Where |
|---|---|
| If a threaded script fails while running, the message only goes to the console. A syntax error is reported in the reply. | `LuaThread.cpp`, `run()` |
| Failures set in P3D itself don't show in `failures/current` or `sim/status`. `onData` has different parameters from the one in `SimObjectData`, so it's never called. | `Failures.cpp:22` |
| Two scheduled events for the same millisecond: the second is lost. | `Lua.cpp:307` |
