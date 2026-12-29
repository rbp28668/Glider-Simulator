#pragma once
#include <windows.h>
#include <deque>
#include <mutex>

#include "../P3DCommon/WinchProtocol.h"

struct SIMCONNECT_RECV;

// Lets P3DControl work the winch, through SimConnect. See WinchProtocol.h.
// P3D may call back on a different thread from the one that updates the glider, so commands are
// queued for the glider to collect, and its status is copied for SimConnect to send.
class WinchRemote
{
public:
	struct Request {
		WinchProtocol::Command command;
		DWORD data;
	};

	static WinchRemote& instance();

	// Call from DLLStart and DLLStop.
	void start();
	void stop();

	// For the user's glider to call on each update.
	bool take(Request& request); // false if there are none left
	void publish(const WinchProtocol::Status& status);
	// Call when the user's glider goes away.
	void clear();

private:
	HANDLE m_hSimConnect = NULL;

	std::mutex m_guard; // for the members below
	std::deque<Request> m_requests;
	WinchProtocol::Status m_status{};

	static void CALLBACK dispatch(SIMCONNECT_RECV* pData, DWORD cbData, void* pContext);
	void handleEvent(DWORD eventId, DWORD data);
	void sendStatus();
};
