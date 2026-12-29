#include "stdafx.h"
#include "SimMessageHandler.h"
#include "JSONWriter.h"
#include "Simulator.h"
#include "SimStatus.h"

SimMessageHandler::SimMessageHandler(Prepar3D* p3d)
	: MessageHandler(p3d, "sim")
	, pSim(static_cast<Simulator*>(p3d))
{
}

SimMessageHandler::~SimMessageHandler()
{
}

void SimMessageHandler::run(const std::string& cmd, const APIParameters& params, std::string& output)
{
	if (cmd == "status") {
		reportStatus(output);
	}
	else {
		reportFailure("Unknown sim command", 0, output);
	}
}

void SimMessageHandler::reportStatus(std::string& output)
{
	SimStatus::Report r = pSim->status()->current();
	JSONWriter json(output);
	json.add("status", "OK");
	json.add("running", r.running);
	json.add("paused", r.paused);
	json.add("crashed", r.crashed);
	json.add("slewing", r.slewing);
	json.add("engines", r.engines);
	json.add("on_ground", r.position.OnGround != 0);
	json.add("on_tow", r.position.onTow != 0);
	json.add("airspeed", r.position.Airspeed);
	json.add("altitude", r.position.Altitude);
	json.add("latitude", r.position.Latitude);
	json.add("longitude", r.position.Longitude);
	json.object("failures");
	json.add("airspeed", r.failures.airspeed);
	json.add("altimeter", r.failures.altimeter);
	json.add("electrical", r.failures.electrical);
	json.add("pitot", r.failures.pitot);
	json.add("turn_coordinator", r.failures.turn_coordinator);
	json.end();
	json.add("resets", r.resets);
}
