#include "stdafx.h"
#include <iostream>

#include "CommandInterpreter.h"
#include "EventMessageHandler.h"
#include "ScenarioMessageHandler.h"
#include "RecordMessageHandler.h"
#include "ThermalMessageHandler.h"
#include "PositionMessageHandler.h"
#include "FailuresMessageHandler.h"
#include "TrafficMessageHandler.h"
#include "WeatherMessageHandler.h"
#include "IgcMessageHandler.h"
#include "LogMessageHandler.h"
#include "PanelMessageHandler.h"
#include "ScriptMessageHandler.h"
#include "TugMessageHandler.h"
#include "WinchMessageHandler.h"
#include "SimMessageHandler.h"
#include "QuitHandler.h"
#include "JSONWriter.h"
#include "APIParameters.h"
#include "Simulator.h"
#include "Logger.h"

CommandInterpreter::CommandInterpreter(Prepar3D* pSim)
	: pSim(pSim)
{
	add(new EventMessageHandler(pSim));
	add(new ScenarioMessageHandler(pSim));
	add(new RecordMessageHandler(pSim));
	add(new ThermalMessageHandler(pSim));
	add(new PositionMessageHandler(pSim));
	add(new FailuresMessageHandler(pSim));
	add(new TrafficMessageHandler(pSim));
	add(new WeatherMessageHandler(pSim));
	add(new IgcMessageHandler(pSim));
	add(new LogMessageHandler(pSim));
	add(new PanelMessageHandler(pSim));
	add(new ScriptMessageHandler(pSim));
	add(new TugMessageHandler(pSim));
	add(new WinchMessageHandler(pSim));
	add(new SimMessageHandler(pSim));
}

CommandInterpreter::~CommandInterpreter()
{
	for (Handlers::iterator iter = handlers.begin();
		iter != handlers.end();
		++iter) {
		delete iter->second;
		iter->second = 0;
	}

	handlers.clear();
}

void CommandInterpreter::add(MessageHandler* pHandler)
{
	handlers[pHandler->getName()] = pHandler;
}

void CommandInterpreter::remove(MessageHandler* pHandler)
{
	handlers.erase(pHandler->getName());
}

void CommandInterpreter::logError(const std::string& message)
{
	std::cerr << message << std::endl;
	static_cast<Simulator*>(pSim)->getLogger()->error(pSim, message);
}

void CommandInterpreter::logInfo(const std::string& message)
{
	std::cout << message << std::endl;
	static_cast<Simulator*>(pSim)->getLogger()->info(pSim, message);
}

// Runs a command. Nothing it throws gets any further: an exception escaping from here would
// end the program, and P3D only starts it once.
void CommandInterpreter::process(const std::string& cmd, const std::string& params, std::string& output)
{
	std::string reason;
	try {
		dispatch(cmd, params, output);
		return;
	}
	catch (const std::exception& ex) {
		reason = ex.what();
	}
	catch (...) {
		reason = "Unexpected error";
	}

	logError("Problem processing " + cmd + ": " + reason);
	output.clear();	// may hold part of a reply
	JSONWriter json(output);
	json.add("status", "FAILED")
		.add("reason", reason);
}

void CommandInterpreter::dispatch(const std::string& cmd, const std::string& params, std::string& output)
{
	std::cout << "Processing " << cmd << ":" << params << std::endl;
	Simulator* sim = static_cast<Simulator*>(pSim);
	sim->getLogger()->logCommand(pSim, cmd, params);


	std::string handlerName;
	std::string handlerCmd;
	size_t pos = cmd.find('/');
	if (pos == std::string::npos) {
		handlerName = cmd;
		handlerCmd = "";
	}
	else {
		handlerName = cmd.substr(0, pos);
		handlerCmd = cmd.substr(pos + 1);
	}

	APIParameters apiParams(params);

	Handlers::iterator hi = handlers.find(handlerName);
	if (hi != handlers.end()) {
		MessageHandler* handler = hi->second;
		handler->run(handlerCmd, apiParams, output);
	}
	else {
		JSONWriter json(output);
		json.add("status", "FAILED")
			.add("reason", "No command handler for " + handlerName);
		sim->getLogger()->error(pSim, "No command handler for " + handlerName);
	}

}
