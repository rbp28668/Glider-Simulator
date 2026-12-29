#pragma once
#include <windows.h>
#include <deque>
#include <mutex>
#include <string>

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
	// Show a message on P3D's screen.
	void showText(const std::string& text, float seconds);
	// Reset the scenario after this many seconds of real time. It's timed here because P3D might
	// not update the glider after a crash.
	void scheduleReset(float seconds);
	void cancelReset();
	// Call when the user's glider goes away.
	void clear();

private:
	HANDLE m_hSimConnect = NULL;

	std::mutex m_guard; // for the members below
	std::deque<Request> m_requests;
	WinchProtocol::Status m_status{};
	std::string m_text; // waiting to be shown
	float m_textSeconds = 0;
	ULONGLONG m_resetTime = 0; // GetTickCount64() value to reset the scenario at, or 0

	static void CALLBACK dispatch(SIMCONNECT_RECV* pData, DWORD cbData, void* pContext);
	void handleEvent(DWORD eventId, DWORD data);
	void sendStatus();
	void sendText();
	void sendReset();
};
