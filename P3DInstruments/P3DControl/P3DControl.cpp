// ConsoleApplication1.cpp : Defines the entry point for the console application.
//

#include "stdafx.h"
#include <string>
#include <iostream>
#include <windows.h> 

#include <SimConnect.h>
#include "../P3DCommon/ConsoleWindow.h"
#include "../P3DCommon/Prepar3D.h"
#include "../P3DCommon/SimObjectData.h"
#include "../P3DCommon/SimObjectDataRequest.h"
#include "Simulator.h"
#include "MessageThread.h"
#include "EventMessageHandler.h"
#include "HTTPService.h"
#include "APIThread.h"
#include "Lua.h"
#include "Logger.h"
#include "IGCFlightRecorder.h"

int main(int argc, char* argv[])
{

	bool verbose = false;
	unsigned short port = 3000;
	std::string script;
	std::string logpath;

	for (int i = 1; i<argc; ) {
		std::string arg = argv[i++];
        if (arg == "-port") {
			if (i < argc) {
				port = ::atoi(argv[i++]);
			}
			else {
				std::cerr << "Missing port parameter for -port option, defaulting to " << port << std::endl;
			}
		}
		else if (arg == "-script") {
			if (i < argc) {
				script = argv[i++];
			}
			else {
				std::cerr << "Missing script parameter for -script option, ignoring this" << std::endl;
			}
		}

		else if (arg == "-log") {
			if (i < argc) {
				logpath = argv[i++];
			}
			else {
				std::cerr << "Missing path parameter for -log option, ignoring this" << std::endl;
			}
		}


		else if (arg == "-verbose") {
			verbose = true;
		}
		else if (arg == "-minimised") {
			minimiseConsole();
		}
		else if (arg == "-help" || arg == "?") {
			std::cout << "Usage:" << std::endl;
			std::cout << "P3DControl [ -port <port> ] [-verbose] [-minimised]" << std::endl;
			return 1;
		}
		else {
			std::cerr << "Unrecognised option " << arg << std::endl;
			return 2;
		}
	}


	static const DWORD STOP_TIME = 3000; // ms

	HTTPService httpService;


	Simulator sim("P3DControl",logpath.c_str(), verbose);

	CommandInterpreter interpreter(&sim);

	// Start receiver for UDP messages
	MessageThread messageReceiver(&interpreter, port); // listen on port for UDP messages
	messageReceiver.start();

	// Start receiver for REST API
	APIThread api(&interpreter);
	api.start();

	Lua::cleanup.start();

	// Setup LUA interpreter and run any startup script.
	if(!script.empty()) {
		Lua lua(&sim);
		std::string error;
		if (lua.runFile(script, error)) {
			sim.getLogger()->error(&sim,error);
		}
		
	}

	sim.DispatchLoop();

	// Everything below here uses sim, so must finish before it's destroyed. Stop the ones that can start
	// scripts first.
	messageReceiver.stop();
	bool finished = api.stopAndWait(STOP_TIME);
	finished = messageReceiver.waitToFinish(STOP_TIME) && finished;
	Lua::cleanup.stop();
	finished = Lua::cleanup.waitToFinish(STOP_TIME) && Lua::cleanup.allFinished() && finished;

	if (!finished) {
		// Perhaps a script that's waiting for something. End now, without destroying what it's using.
		IGCFlightRecorder* recorder = sim.getFlightRecorder();
		if (recorder->running()) {
			recorder->stop(); // or the end of the flight would be lost
		}
		sim.getLogger()->info(&sim, "Shutdown, with a script or request still running");
		::TerminateProcess(::GetCurrentProcess(), 0);
	}

	return 0;
}

