#pragma once
#include "../P3DCommon/SimObjectData.h"
#include "../P3DCommon/CriticalSection.h"
#include "SimState.h"
#include "Failures.h"

class Simulator;

// The state of P3D and the user's aircraft in one report, for programs that ask for it regularly.
// Also counts resets, so that one can't be missed between reports.
class SimStatus : public SimObjectData, public Prepar3D::SystemEventHandler
{
public:
	struct Report {
		bool running;	// false while loading a scenario, or in P3D's menus
		bool paused;
		bool crashed;
		bool slewing;
		int engines;
		int resets;		// goes up each time that the scenario is reset or a crash is cleared
		SimState::Data position;
		Failures::Data failures;
	};

	SimStatus(Simulator* pSim);
	virtual ~SimStatus();

	Report current();

	// Call when sending SITUATION_RESET, as P3D might not send our own event back to us.
	// Two calls in quick succession are the same reset.
	void countReset();

	virtual DataItem* items();
	virtual int itemCount();
	virtual void onData(void* pData, SimObject* pObject);
	virtual void handleEvent(SIMCONNECT_RECV_EVENT* evt);

private:
	// Must match dataItems. Kept apart from SimState, as its one second period sets how far back
	// the position can be rewound.
	struct Aircraft {
		int32_t engines;
		int32_t slewing;
	};

	Simulator* pSim;
	static DataItem dataItems[];

	CriticalSection guard; // for the ones below, as set by the SimConnect thread and read by others.
	Aircraft aircraft;
	int resets;
	ULONGLONG lastReset; // from GetTickCount64, 0 if never.
};
