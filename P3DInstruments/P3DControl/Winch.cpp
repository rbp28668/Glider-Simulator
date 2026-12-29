#include "stdafx.h"
#include <assert.h>
#include <string.h>
#include "Winch.h"
#include "P3DEventCommand.h"

using WinchProtocol::Command;
using WinchProtocol::Status;

// The commands' event IDs carry on from the ones for P3D's own events.
static const DWORD FIRST_EVENT = P3DEventCommand::LAST_COMMAND_EVENT;

// The only client data that P3DControl uses.
static const SIMCONNECT_CLIENT_DATA_ID STATUS_DATA = 0;
static const SIMCONNECT_CLIENT_DATA_DEFINITION_ID STATUS_DEFINITION = 0;

// The DLL sends its status about 6 times a second, so it's stopped if there's been nothing for this long.
static const ULONGLONG STATUS_MAX_AGE = 2000; // ms

static const int MAX_FADE = 60; // seconds

Winch::Winch(Prepar3D* pSim)
	: pSim(pSim)
	, requestId(pSim->nextRequestId())
	, status()
	, receivedTime(0)
{
	assert(pSim);

	for (DWORD i = 0; i < (DWORD)Command::COUNT; ++i) {
		::SimConnect_MapClientEventToSimEvent(pSim->getHandle(), FIRST_EVENT + i, WinchProtocol::EVENT_NAMES[i]);
	}

	::SimConnect_MapClientDataNameToID(pSim->getHandle(), WinchProtocol::STATUS_AREA, STATUS_DATA);
	::SimConnect_AddToClientDataDefinition(pSim->getHandle(), STATUS_DEFINITION, 0, sizeof(Status));
	requestStatus();

	pSim->registerSystemEventHandler(this);
}

Winch::~Winch()
{
	pSim->unRegisterSystemEventHandler(this);
}

// Sent each time that the DLL updates it, whether or not it has changed, which shows the DLL is running.
void Winch::requestStatus()
{
	::SimConnect_RequestClientData(pSim->getHandle(), STATUS_DATA, requestId, STATUS_DEFINITION, SIMCONNECT_CLIENT_DATA_PERIOD_ON_SET);
}

// Ask again at the start of each scenario, in case P3DControl got going before the DLL did.
// It replaces the earlier request.
void Winch::handleEvent(SIMCONNECT_RECV_EVENT* evt)
{
	if (evt->uEventID == to_underlying(Prepar3D::EVENT_ID::EVENT_SIM_START)) {
		requestStatus();
	}
}

void Winch::clientDataReceived(SIMCONNECT_RECV_CLIENT_DATA* pData)
{
	if (pData->dwRequestID != requestId) return;

	CriticalSection::Lock lock(guard);
	memcpy(&status, &pData->dwData, sizeof(status));
	receivedTime = ::GetTickCount64();
}

Status Winch::current()
{
	CriticalSection::Lock lock(guard);
	if (receivedTime == 0 || ::GetTickCount64() - receivedTime > STATUS_MAX_AGE
		|| status.version != WinchProtocol::VERSION || !status.available) {
		return Status{};
	}
	return status;
}

const char* Winch::stageName(int stage)
{
	switch (stage) {
	case IDLE: return "Not launching";
	case SETTLE: return "Settling";
	case CABLE_ON: return "Cable on";
	case WINGS_LEVEL: return "Wings level";
	case UP_SLACK: return "Take up slack";
	case GROUND_RUN: return "All out";
	case LAUNCHING: return "Climbing";
	}
	return "Unknown";
}

bool Winch::send(Command command, DWORD data, std::string& reason)
{
	HRESULT hr = ::SimConnect_TransmitClientEvent(pSim->getHandle(), SIMCONNECT_OBJECT_ID_USER, FIRST_EVENT + (DWORD)command, data,
		SIMCONNECT_GROUP_PRIORITY_HIGHEST, SIMCONNECT_EVENT_FLAG_GROUPID_IS_PRIORITY);
	if (FAILED(hr)) {
		reason = "Unable to send the command to P3D";
		return false;
	}
	return true;
}

static bool checkAvailable(const Status& s, std::string& reason)
{
	if (!s.available) {
		reason = "The winch glider isn't running";
		return false;
	}
	return true;
}

bool Winch::checkLaunching(const Status& s, std::string& reason)
{
	if (!checkAvailable(s, reason)) return false;
	if (s.stage == IDLE) {
		reason = "There's no launch in progress";
		return false;
	}
	return true;
}

bool Winch::launch(std::string& reason)
{
	Status s = current();
	if (!checkAvailable(s, reason)) return false;
	if (s.stage != IDLE) {
		reason = "A launch is already in progress";
		return false;
	}
	if (!s.ready) {
		reason = "The glider must be stationary on the ground";
		return false;
	}
	return send(Command::LAUNCH, 0, reason);
}

bool Winch::release(std::string& reason)
{
	return checkLaunching(current(), reason) && send(Command::RELEASE, 0, reason);
}

bool Winch::setPower(int percent, std::string& reason)
{
	if (percent < 0 || percent > 100) {
		reason = "Power must be from 0 to 100 percent";
		return false;
	}
	return checkAvailable(current(), reason) && send(Command::SET_POWER, percent, reason);
}

bool Winch::fade(int seconds, std::string& reason)
{
	if (seconds < 0 || seconds > MAX_FADE) {
		reason = "Time to fade must be from 1 to 60 seconds";
		return false;
	}
	Status s = current();
	if (!checkLaunching(s, reason)) return false;
	if (s.stage < GROUND_RUN) {
		reason = "There's no power to fade until all out";
		return false;
	}
	return send(Command::FADE, seconds, reason);
}

bool Winch::dropWing(const std::string& side, std::string& reason)
{
	if (side != "left" && side != "right") {
		reason = "Side must be left or right";
		return false;
	}
	return checkLaunching(current(), reason)
		&& send(side == "left" ? Command::WING_DROP_LEFT : Command::WING_DROP_RIGHT, 0, reason);
}
