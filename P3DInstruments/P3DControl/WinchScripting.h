#pragma once
#include "Lua.h"

class WinchScripting
{
public:
	static void registerMethods(Lua& lua);

private:
	static int status(lua_State* L);
	static int launch(lua_State* L);
	static int release(lua_State* L);
	static int setPower(lua_State* L);
	static int fade(lua_State* L);
	static int dropWing(lua_State* L);
};
