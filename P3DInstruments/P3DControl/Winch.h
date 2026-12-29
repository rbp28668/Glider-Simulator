#pragma once
#include <string>
#include "../P3DCommon/Prepar3D.h"
#include "../P3DCommon/CriticalSection.h"
#include "../P3DCommon/WinchProtocol.h"

// Controls the winch in ASK21_Winch.dll. See WinchProtocol.h.
// Commands return true if they were sent. Otherwise reason says why not, in words
// that can be shown to the instructor.
class Winch : public Prepar3D::SystemEventHandler
{
public:
	// Copies of LaunchController::Stage.
	enum Stage {
		IDLE = 0,
		SETTLE = 1,
		CABLE_ON = 2,
		WINGS_LEVEL = 3,
		UP_SLACK = 4,
		GROUND_RUN = 5,
		LAUNCHING = 6
	};

	Winch(Prepar3D* pSim);
	virtual ~Winch();

	bool launch(std::string& reason);
	bool release(std::string& reason);
	bool setPower(int percent, std::string& reason);
	bool fade(int seconds, std::string& reason); // 0 for the usual time.
	bool dropWing(const std::string& side, std::string& reason); // side is left or right.

	// Latest state of the winch. All zero if the winch glider isn't running.
	WinchProtocol::Status current();
	static const char* stageName(int stage);

	void clientDataReceived(SIMCONNECT_RECV_CLIENT_DATA* pData);
	virtual void handleEvent(SIMCONNECT_RECV_EVENT* evt);

private:
	Prepar3D* pSim;
	SIMCONNECT_DATA_REQUEST_ID requestId;

	CriticalSection guard; // for the two below, as set by the SimConnect thread and read by others.
	WinchProtocol::Status status;
	ULONGLONG receivedTime; // from GetTickCount64, 0 if never.

	void requestStatus();
	bool send(WinchProtocol::Command command, DWORD data, std::string& reason);
	bool checkLaunching(const WinchProtocol::Status& s, std::string& reason);
};
