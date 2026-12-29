#include "stdafx.h"
#include <iostream>
#include "LuaThread.h"

LuaThread::LuaThread(Simulator* pSim)
	: Thread(false)  // no autostart
	, lua(pSim)
	, pSim(pSim)
{
}

LuaThread::~LuaThread()
{
	if (pSim->isVerbose()) {
		std::cout << "Lua thread deleted" << std::endl;
	}
}

/// <summary>
///  runs a Lua file by loading it in this thread then starting the thread to 
/// actually run the code.
/// </summary>
/// <param name="fileName"></param>
/// <param name="errorMessage"></param>
/// <returns>0 if the script was started, 1 if it couldn't be loaded</returns>
int LuaThread::runFile(const std::string& fileName, std::string& errorMessage)
{
	if (lua.loadFile(fileName, errorMessage)) {
		delete this;  // as start not called so won't autodelete.
		return 1;
	}

	// Only register once started: the cleanup thread needs a thread handle to wait for.
	start();
	Lua::cleanup.registerForCleanup(this);
	return 0;
}

// Main thread function- run the script.
unsigned LuaThread::run()
{
	std::string errorMessage;
	if (lua.run(errorMessage)) {
		// NOP - should probably log
	}

	if (pSim->isVerbose()) {
		std::cout << "Lua thread complete" << std::endl;
	}

	return 0;
}
