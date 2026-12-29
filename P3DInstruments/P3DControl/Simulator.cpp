#include "stdafx.h"
#include <iostream>
#include "Simulator.h"
#include "SimState.h"
#include "Failures.h"
#include "Logger.h"
#include "P3DEventCommand.h"
#include "IGCFlightRecorder.h"
#include "Tug.h"
#include "Winch.h"
#include "SimStatus.h"

#include "../P3DCommon/SimObjectDataRequest.h"

Simulator::Simulator(const char* appName, const char* logPath, bool verbose)
	:Prepar3D(appName, verbose)
	, state(0)
	, stateRequest(0)
	, failures(0)
	, failuresRequest(0)
	, logger(0)
	, commands(0)
	, fr(0)
	, pTug(0)
	, pWinch(0)
	, pStatus(0)
	, statusRequest(0)
{
	logger = new Logger(logPath);
	logger->info(this,"Startup");
	state = new SimState(this);
	stateRequest = new SimObjectDataRequest(this, state, &userAircraft(), SIMCONNECT_PERIOD_SECOND);
	failures = new Failures(this);
	failuresRequest = new SimObjectDataRequest(this, failures, &userAircraft(), SIMCONNECT_PERIOD_SECOND);
	commands = new P3DEventCommand(this);
	fr = new IGCFlightRecorder(this);
	pWinch = new Winch(this);
	pStatus = new SimStatus(this); // after commands
	statusRequest = new SimObjectDataRequest(this, pStatus, &userAircraft(), SIMCONNECT_PERIOD_VISUAL_FRAME, 0, 5); // every sixth frame
}

Simulator::~Simulator()
{
	logger->info(this,"Shutdown");
	delete statusRequest;
	delete pStatus;
	delete pWinch;
	delete fr;
	delete commands;
	delete failuresRequest;
	delete failures;
	delete stateRequest;
	delete state;
	delete logger;

	SimObject* toDelete = pTug;
	pTug = 0;
	delete toDelete;

}

void Simulator::aircraftAdded(DWORD objectId)
{
	SimObject* existing = lookupSimObject(objectId);
	if (existing == 0) {
		std::cout << "Create simobject aircraft: " << objectId << std::endl; // 31
		std::cout << "maybe towplane" << std::endl;
		if (pTug) {
			delete pTug;
		}

		pTug = new Tug(this, objectId);

		// Try sending flaps up
		//::SimConnect_MapClientEventToSimEvent(getHandle(), 1000, "RUDDER_SET");
		//HRESULT hr = ::SimConnect_TransmitClientEvent(getHandle(), objectId, 1000, 16383, SIMCONNECT_GROUP_PRIORITY_HIGHEST, SIMCONNECT_EVENT_FLAG_GROUPID_IS_PRIORITY);

	}

}

void Simulator::aircraftRemoved(DWORD objectId)
{
	if (pTug && objectId == pTug->id()) {
		SimObject* toDelete = pTug;
		pTug = 0;
		delete toDelete;
	}

}

void Simulator::clientDataReceived(SIMCONNECT_RECV_CLIENT_DATA* pData)
{
	if (pWinch) {
		pWinch->clientDataReceived(pData);
	}
}

void Simulator::tugReleased()
{
	if (pTug) {
		pTug->released();
	}
}
