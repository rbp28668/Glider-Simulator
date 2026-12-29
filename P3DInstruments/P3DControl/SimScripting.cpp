#include "stdafx.h"
#include <timeapi.h>
#include "SimScripting.h"
#include "Simulator.h"
#include "SimStatus.h"

void SimScripting::registerMethods(Lua& lua)
{
    Lua::Module module = lua.startModule("sim");
    module.add("nextMessage", SimScripting::nextMessage);
    module.add("hasMessage", SimScripting::hasMessage);
    module.add("registerForEvent", SimScripting::registerForEvent);
    module.add("sleep", SimScripting::sleep);
    module.add("now", SimScripting::now);
    module.add("schedule", SimScripting::schedule);
    module.add("scheduleFromNow", SimScripting::scheduleFromNow);
    module.add("status", SimScripting::status);

 }

int SimScripting::nextMessage(lua_State* L)
{
    Lua* lua = Lua::get(L);
    std::string msg = lua->nextEvent();
    lua_pushstring(L, msg.c_str());
    return 1;
}

int SimScripting::hasMessage(lua_State* L)
{
    Lua* lua = Lua::get(L);
    bool has = lua->hasEvent();
    lua_pushboolean(L, (has) ? 1 : 0);
    return 1;
}

int SimScripting::registerForEvent(lua_State* L)
{
    std::string eventName(luaL_checkstring(L, 1));
    Lua* lua = Lua::get(L);
    lua->subscribeToEvent(eventName);
    return 0;
}

// sleep(ms) - sleeps for ms milliseconds
int SimScripting::sleep(lua_State* L) {
    DWORD ms = (DWORD)luaL_checkinteger(L, -1);
    ::Sleep(ms);
    return 0;
}

int SimScripting::now(lua_State* L)
{
    lua_pushinteger(L, (lua_Integer) ::timeGetTime());
    return 1;
}

int SimScripting::schedule(lua_State* L)
{
    long mS = (long)luaL_checkinteger(L, -1);
    std::string event(luaL_checkstring(L, -2));
    Lua* lua = Lua::get(L);
    lua->scheduleEvent(mS, event);
    return 0;
}

int SimScripting::scheduleFromNow(lua_State* L)
{
    long mS = (long)luaL_checkinteger(L, -1);
    std::string event(luaL_checkstring(L, -2));
    Lua* lua = Lua::get(L);
    lua->scheduleFromNow(mS, event);
    return 0;
}

static void setBoolean(lua_State* L, const char* name, bool value)
{
    lua_pushboolean(L, value);
    lua_setfield(L, -2, name);
}

static void setInteger(lua_State* L, const char* name, int value)
{
    lua_pushinteger(L, value);
    lua_setfield(L, -2, name);
}

static void setNumber(lua_State* L, const char* name, double value)
{
    lua_pushnumber(L, value);
    lua_setfield(L, -2, name);
}

// status() - returns a table with the state of P3D and the user's aircraft.
int SimScripting::status(lua_State* L)
{
    SimStatus::Report r = Lua::get(L)->getSim()->status()->current();

    lua_createtable(L, 0, 13);
    setBoolean(L, "running", r.running);
    setBoolean(L, "paused", r.paused);
    setBoolean(L, "crashed", r.crashed);
    setBoolean(L, "slewing", r.slewing);
    setInteger(L, "engines", r.engines);
    setBoolean(L, "onGround", r.position.OnGround != 0);
    setBoolean(L, "onTow", r.position.onTow != 0);
    setInteger(L, "airspeed", (int)r.position.Airspeed);
    setNumber(L, "altitude", r.position.Altitude);
    setNumber(L, "latitude", r.position.Latitude);
    setNumber(L, "longitude", r.position.Longitude);
    setInteger(L, "resets", r.resets);

    lua_createtable(L, 0, 5);
    setInteger(L, "airspeed", r.failures.airspeed);
    setInteger(L, "altimeter", r.failures.altimeter);
    setInteger(L, "electrical", r.failures.electrical);
    setInteger(L, "pitot", r.failures.pitot);
    setInteger(L, "turnCoordinator", r.failures.turn_coordinator);
    lua_setfield(L, -2, "failures");
    return 1;
}
