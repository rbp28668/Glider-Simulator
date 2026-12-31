#pragma once
#include "Thread.h"
#include "Lua.h"

class LuaThread :
    public Thread
{
    Lua lua;
    Simulator* pSim;
    std::string script;
public:
    LuaThread(Simulator* pSim);
    virtual ~LuaThread();

    int runFile(const std::string& fileName, std::string& errorMessage);

    virtual unsigned run();

};

