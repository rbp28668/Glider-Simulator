#include "stdafx.h"
#include <assert.h>
#include "SimStatus.h"
#include "Simulator.h"
#include "P3DEventCommand.h"

// The only notification group that P3DControl uses.
static const SIMCONNECT_NOTIFICATION_GROUP_ID GROUP = 0;

// Resets closer together than this are the same one.
static const ULONGLONG SAME_RESET = 1000; // ms

SimObjectData::DataItem SimStatus::dataItems[] = {
	{"NUMBER OF ENGINES","number",SIMCONNECT_DATATYPE_INT32},
	{"IS SLEW ACTIVE","bool",SIMCONNECT_DATATYPE_INT32},
};

SimObjectData::DataItem* SimStatus::items()
{
	return dataItems;
}

int SimStatus::itemCount()
{
	return sizeof(dataItems) / sizeof(dataItems[0]);
}

// P3DEventCommand must already have been created, as it maps SITUATION_RESET.
SimStatus::SimStatus(Simulator* pSim)
	: SimObjectData(pSim)
	, pSim(pSim)
	, aircraft()
	, resets(0)
	, lastReset(0)
{
	assert(pSim->getCommands());
	createDefinition();

	// Resets can come from P3D's menu or a key, as well as from us.
	::SimConnect_AddClientEventToNotificationGroup(pSim->getHandle(), GROUP, P3DEventCommand::SITUATION_RESET);
	::SimConnect_SetNotificationGroupPriority(pSim->getHandle(), GROUP, SIMCONNECT_GROUP_PRIORITY_HIGHEST);

	pSim->registerSystemEventHandler(this);
}

SimStatus::~SimStatus()
{
	pSim->unRegisterSystemEventHandler(this);
}

void SimStatus::onData(void* pData, SimObject* pObject)
{
	CriticalSection::Lock lock(guard);
	aircraft = *reinterpret_cast<Aircraft*>(pData);
}

void SimStatus::handleEvent(SIMCONNECT_RECV_EVENT* evt)
{
	if (evt->uEventID == P3DEventCommand::SITUATION_RESET
		|| evt->uEventID == to_underlying(Prepar3D::EVENT_ID::EVENT_CRASH_RESET)) {
		countReset();
	}
}

void SimStatus::countReset()
{
	CriticalSection::Lock lock(guard);
	ULONGLONG now = ::GetTickCount64();
	if (lastReset == 0 || now - lastReset > SAME_RESET) {
		++resets;
	}
	lastReset = now;
}

SimStatus::Report SimStatus::current()
{
	Report r;
	r.running = pSim->isScenarioRunning();
	r.paused = pSim->isPaused();
	r.crashed = pSim->isCrashed();
	r.position = pSim->getState()->current();
	r.failures = pSim->getFailures()->current();

	CriticalSection::Lock lock(guard);
	r.engines = aircraft.engines;
	r.slewing = aircraft.slewing != 0;
	r.resets = resets;
	return r;
}
