# How P3DControl sends events

Notes for work on the instructor station (`CGC_Sim_IOS`) and Lua scripts. Written on 28 December 2026 from reading the code and the P3D v5.4 SDK documentation. Nothing here was run against P3D.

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

- Also `sim.hasMessage()`, `sim.sleep(ms)` and `sim.now()` (ms).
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
| `thermal` | `drop` | the same |
| `traffic` | `launch`, `aircraft` | the same |
| `tug` | `steer` (`speed`, `heading`), `wave`, `waggle`, any listed event | `setDesiredSpeed`, `setDesiredHeading`, `waveOff`, `waggle`, `sendCommand`, `hasReleased` and getters |
| `weather` | `themes`, `theme`, `set`, `update`, `stations` and others | similar, in camelCase |

The Lua names are registered at the top of each `*Scripting.cpp`; the HTTP commands are in `run()` in each `*MessageHandler.cpp`.

## What the instructor station does now

It uses both routes:

- **Directly through SimConnect:** pause, slew, `TOW_PLANE_REQUEST`, `TOW_PLANE_RELEASE`, `SITUATION_RESET`. Mapped in `MainWindow.xaml.cs:417-449`.
- **Through P3DControl:** `SimRestConnection.RunCmdAsync(string[])` in `Simulator.cs:910`. It takes `{ handler, command, "name=value", ... }`. Used for position, failures, weather, traffic, the tug and scripts.

It lists scripts by reading the folder itself (`LuaScriptManager.cs`), taking only names like `IOS_<type>_<description>.lua`. Only `IOS_Aerotow_...` scripts appear in the aerotow list (`MainWindow.xaml.cs:845`).

`RunCmdAsync` uses `HtmlEncode`, not URL encoding, so a value containing `&`, `%`, `+` or `#` arrives wrong.

## Sending the winch DLL's events

The DLL's own events (`WinchPowerUp`, `WinchPowerDown`, `WinchPowerFade`, `WingDropLeft`, `WingDropRight`, `CableReleasePull`, `CableReleaseClose`) **can't be sent through P3DControl today**, because they aren't in the list. `TOW_PLANE_RELEASE` is in the list, but the DLL doesn't handle it.

**Not known: whether SimConnect passes these names to a PDK aircraft.** The SDK says a PDK aircraft's events can be used like the stock ones in gauges, animations and scenario scripts, but doesn't mention SimConnect. Test this before building buttons:

1. Add `WinchPowerDown` to the `EVENT_ID` enum in `P3DEventCommand.h` and `mapEvent(...)` in `setupEvents()`. `cmd` turns names into upper case before the lookup, so the lookup key must be `WINCHPOWERDOWN`. `mapEvent` uses one name for both P3D and the lookup, so it needs a small change if P3D's names turn out to be case sensitive.
2. Load the winch glider, open `http://localhost/p3dapi/cmd/WinchPowerDown`, and see whether the `WinchPower` property drops by 0.1.
3. Watch the P3DControl console. An unknown name shows up there as `Exception ...`, not in the HTTP reply.

If it doesn't work, there are two fallbacks:

- **Use stock names:** have the DLL also register stock events such as `TOW_PLANE_RELEASE`. The SDK's `MyEngine` sample does this with throttle events, but as an add-on to a native P3D aircraft, so this needs testing too.
- **Use a SimConnect client event:** names with a full stop, such as `CGC.WinchPowerUp`, pass between SimConnect clients. The DLL would have to connect as a client. This is the documented way for two programs to talk.

If it works, the instructor station can either map the events itself, as it does for `TOW_PLANE_RELEASE`, or go through P3DControl. P3DControl also lets Lua scripts use them, for example to fade the power at a set time.

## Problems found while reading (not fixed)

| Problem | Where |
|---|---|
| A `value` that isn't a number, such as `value=abc`, throws an exception nothing catches, which should end P3DControl. Other numeric parameters do the same. | `APIParameters.cpp:115` |
| `script/run` replies "OK" even if a threaded script has a syntax error. The message only goes to the console. | `LuaThread.cpp:27` |
| After such an error the thread object is deleted while the cleanup thread still lists it, which could crash. | `LuaThread.cpp:10`, `:33` |
| Two scheduled events for the same millisecond: the second is lost. | `Lua.cpp:307` |
| With no scripts running, the cleanup thread appears to loop without pausing, using a processor core. | `Lua.cpp:391` |
