#pragma once
#include "../P3DCommon/Prepar3D.h"

class SimState;
class Failures;
class SimObjectDataRequest;
class Logger;
class P3DEventCommand;
class IGCFlightRecorder;
class Tug;
class Winch;
class SimStatus;


class Simulator : public Prepar3D
{
	SimState* state;
	SimObjectDataRequest* stateRequest;
	Failures* failures;
	SimObjectDataRequest* failuresRequest;
	Logger* logger;
	P3DEventCommand* commands;
	IGCFlightRecorder* fr;
	Tug* pTug; // may be null.
	Winch* pWinch;
	SimStatus* pStatus;
	SimObjectDataRequest* statusRequest;


public:
	Simulator(const char* appName, const char* logPath, bool verbose = false);
	~Simulator();

	SimState* getState() { return state; }
	Failures* getFailures() { return failures; }
	Logger* getLogger() { return logger; }
	P3DEventCommand* getCommands() { return commands; }
	IGCFlightRecorder* getFlightRecorder() { return fr; }
	Tug* tug() { return pTug; }
	Winch* winch() { return pWinch; }
	SimStatus* status() { return pStatus; }

	virtual void aircraftAdded(DWORD objectId);
	virtual void aircraftRemoved(DWORD objectId);
	virtual void clientDataReceived(SIMCONNECT_RECV_CLIENT_DATA* pData);
	void tugReleased();
};

