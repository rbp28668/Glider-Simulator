#include "stdafx.h"
#include <stdlib.h>
#include "WinchMessageHandler.h"
#include "APIParameters.h"
#include "JSONWriter.h"
#include "Simulator.h"
#include "Winch.h"

// Reads a whole number, returning false if it's missing or isn't one.
// APIParameters::getInt throws an exception for that.
static bool getNumber(const APIParameters& params, const char* name, int& value)
{
	std::string text = params.getString(name);
	char* end = 0;
	value = (int)strtol(text.c_str(), &end, 10);
	return !text.empty() && *end == 0;
}

WinchMessageHandler::WinchMessageHandler(Prepar3D* p3d)
	: MessageHandler(p3d, "winch")
	, pSim(static_cast<Simulator*>(p3d))
{
}

WinchMessageHandler::~WinchMessageHandler()
{
}

void WinchMessageHandler::run(const std::string& cmd, const APIParameters& params, std::string& output)
{
	Winch* pWinch = pSim->winch();
	std::string reason;
	bool ok = false;

	if (cmd == "status") {
		reportStatus(output);
		return;
	}
	else if (cmd == "launch") {
		ok = pWinch->launch(reason);
	}
	else if (cmd == "release") {
		ok = pWinch->release(reason);
	}
	else if (cmd == "power") {
		int percent;
		if (getNumber(params, "value", percent)) {
			ok = pWinch->setPower(percent, reason);
		}
		else {
			reason = "Needs value, the power in percent";
		}
	}
	else if (cmd == "fade") {
		int seconds = 0; // use the default if not given
		if (params.getString("seconds").empty() || getNumber(params, "seconds", seconds)) {
			ok = pWinch->fade(seconds, reason);
		}
		else {
			reason = "seconds must be a whole number";
		}
	}
	else if (cmd == "wing_drop") {
		ok = pWinch->dropWing(params.getString("side"), reason);
	}
	else {
		reason = "Unknown winch command";
	}

	if (ok) {
		reportSuccess(output);
	}
	else {
		reportFailure(reason.c_str(), 0, output);
	}
}

void WinchMessageHandler::reportStatus(std::string& output)
{
	WinchProtocol::Status s = pSim->winch()->current();
	JSONWriter json(output);
	json.add("status", "OK");
	json.add("available", s.available != 0);
	json.add("stage", (int)s.stage);
	json.add("stage_name", Winch::stageName(s.stage));
	json.add("ready", s.ready != 0);
	json.add("power", (int)(s.power * 100 + 0.5));
	json.add("throttle", (int)(s.throttle * 100 + 0.5));
	json.add("tension", (int)(s.tension + 0.5));
}
