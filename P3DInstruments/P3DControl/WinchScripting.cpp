#include "stdafx.h"
#include <string>
#include "WinchScripting.h"
#include "Simulator.h"
#include "Winch.h"
#include "Logger.h"

void WinchScripting::registerMethods(Lua& lua)
{
	Lua::Module module = lua.startModule("winch");
	module.add("status", WinchScripting::status);
	module.add("launch", WinchScripting::launch);
	module.add("release", WinchScripting::release);
	module.add("setPower", WinchScripting::setPower);
	module.add("fade", WinchScripting::fade);
	module.add("dropWing", WinchScripting::dropWing);

	// Values of status().stage
	module.add("IDLE", Winch::IDLE);
	module.add("SETTLE", Winch::SETTLE);
	module.add("CABLE_ON", Winch::CABLE_ON);
	module.add("WINGS_LEVEL", Winch::WINGS_LEVEL);
	module.add("UP_SLACK", Winch::UP_SLACK);
	module.add("GROUND_RUN", Winch::GROUND_RUN);
	module.add("LAUNCHING", Winch::LAUNCHING);
}

static Simulator* getSim(lua_State* L)
{
	return *(Simulator**)lua_getextraspace(L);
}

// Returns true, or false and the reason. Failures are logged too, for scripts that don't check.
static int result(lua_State* L, bool ok, const std::string& reason)
{
	lua_pushboolean(L, ok);
	if (ok) return 1;

	getSim(L)->getLogger()->error(getSim(L), "Winch: " + reason);
	lua_pushstring(L, reason.c_str());
	return 2;
}

int WinchScripting::status(lua_State* L)
{
	WinchProtocol::Status s = getSim(L)->winch()->current();

	lua_createtable(L, 0, 7);
	lua_pushboolean(L, s.available);
	lua_setfield(L, -2, "available");
	lua_pushinteger(L, s.stage);
	lua_setfield(L, -2, "stage");
	lua_pushstring(L, Winch::stageName(s.stage));
	lua_setfield(L, -2, "stageName");
	lua_pushboolean(L, s.ready);
	lua_setfield(L, -2, "ready");
	lua_pushnumber(L, s.power * 100);
	lua_setfield(L, -2, "power");
	lua_pushnumber(L, s.throttle * 100);
	lua_setfield(L, -2, "throttle");
	lua_pushnumber(L, s.tension);
	lua_setfield(L, -2, "tension");
	return 1;
}

int WinchScripting::launch(lua_State* L)
{
	std::string reason;
	bool ok = getSim(L)->winch()->launch(reason);
	return result(L, ok, reason);
}

int WinchScripting::release(lua_State* L)
{
	std::string reason;
	bool ok = getSim(L)->winch()->release(reason);
	return result(L, ok, reason);
}

int WinchScripting::setPower(lua_State* L)
{
	int percent = (int)luaL_checkinteger(L, 1);
	std::string reason;
	bool ok = getSim(L)->winch()->setPower(percent, reason);
	return result(L, ok, reason);
}

int WinchScripting::fade(lua_State* L)
{
	int seconds = (int)luaL_optinteger(L, 1, 0);
	std::string reason;
	bool ok = getSim(L)->winch()->fade(seconds, reason);
	return result(L, ok, reason);
}

int WinchScripting::dropWing(lua_State* L)
{
	const char* side = luaL_checkstring(L, 1);
	std::string reason;
	bool ok = getSim(L)->winch()->dropWing(side, reason);
	return result(L, ok, reason);
}
