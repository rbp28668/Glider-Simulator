#include "pch.h"

#include <SimConnect.h>
#include "FlightLog.h"
#include "WinchRemote.h"

using WinchProtocol::Command;

// Client event IDs: the commands come first, numbered as in Command.
enum : DWORD {
	EVENT_TOW_RELEASE = (DWORD)Command::COUNT, // P3D's own release event, as sent by the instructor station's Yellow Knob
	EVENT_6HZ,
	EVENT_RESET, // P3D's own scenario reset
	EVENT_TEXT // P3D reports what happened to a message with this. Not used.
};

static const SIMCONNECT_NOTIFICATION_GROUP_ID GROUP = 0;
static const SIMCONNECT_CLIENT_DATA_ID STATUS_DATA = 0;
static const SIMCONNECT_CLIENT_DATA_DEFINITION_ID STATUS_DEFINITION = 0;

// Plenty for anyone pressing buttons while the sim is paused.
static const size_t MAX_REQUESTS = 50;

WinchRemote& WinchRemote::instance()
{
	static WinchRemote remote;
	return remote;
}

void WinchRemote::start()
{
	if (m_hSimConnect) return;

	const HRESULT opened = ::SimConnect_Open(&m_hSimConnect, "ASK21_Winch", NULL, 0, 0, SIMCONNECT_OPEN_CONFIGINDEX_LOCAL);
	if (FAILED(opened))
	{
		m_hSimConnect = NULL;
		OutputDebugStringW(L"ASK21_Winch: can't open SimConnect, so no remote control of the winch\n");
		FlightLog::instance().write("Can't open SimConnect (0x%08lx), so no remote control, messages or reset after a crash", (unsigned long)opened);
		return;
	}

	for (DWORD id = 0; id < (DWORD)Command::COUNT; ++id)
	{
		::SimConnect_MapClientEventToSimEvent(m_hSimConnect, id, WinchProtocol::EVENT_NAMES[id]);
		::SimConnect_AddClientEventToNotificationGroup(m_hSimConnect, GROUP, id);
	}
	::SimConnect_MapClientEventToSimEvent(m_hSimConnect, EVENT_TOW_RELEASE, "TOW_PLANE_RELEASE");
	::SimConnect_AddClientEventToNotificationGroup(m_hSimConnect, GROUP, EVENT_TOW_RELEASE);
	::SimConnect_MapClientEventToSimEvent(m_hSimConnect, EVENT_RESET, "SITUATION_RESET");
	::SimConnect_SetNotificationGroupPriority(m_hSimConnect, GROUP, SIMCONNECT_GROUP_PRIORITY_HIGHEST_MASKABLE);

	::SimConnect_MapClientDataNameToID(m_hSimConnect, WinchProtocol::STATUS_AREA, STATUS_DATA);
	::SimConnect_CreateClientData(m_hSimConnect, STATUS_DATA, sizeof(WinchProtocol::Status), SIMCONNECT_CREATE_CLIENT_DATA_FLAG_READ_ONLY);
	::SimConnect_AddToClientDataDefinition(m_hSimConnect, STATUS_DEFINITION, 0, sizeof(WinchProtocol::Status));

	::SimConnect_SubscribeToSystemEvent(m_hSimConnect, EVENT_6HZ, "6Hz");

	// In a DLL this is only called once: P3D then calls back whenever there's a message.
	::SimConnect_CallDispatch(m_hSimConnect, &WinchRemote::dispatch, this);
}

void WinchRemote::stop()
{
	if (m_hSimConnect)
	{
		::SimConnect_Close(m_hSimConnect);
		m_hSimConnect = NULL;
	}
}

bool WinchRemote::take(Request& request)
{
	std::lock_guard<std::mutex> lock(m_guard);
	if (m_requests.empty()) return false;
	request = m_requests.front();
	m_requests.pop_front();
	return true;
}

void WinchRemote::publish(const WinchProtocol::Status& status)
{
	std::lock_guard<std::mutex> lock(m_guard);
	m_status = status;
}

void WinchRemote::clear()
{
	std::lock_guard<std::mutex> lock(m_guard);
	m_status = WinchProtocol::Status{};
	m_requests.clear();
	m_text.clear();
	m_resetTime = 0;
}

void WinchRemote::scheduleReset(float seconds)
{
	std::lock_guard<std::mutex> lock(m_guard);
	m_resetTime = GetTickCount64() + (ULONGLONG)(seconds * 1000);
}

void WinchRemote::cancelReset()
{
	std::lock_guard<std::mutex> lock(m_guard);
	m_resetTime = 0;
}

void WinchRemote::showText(const std::string& text, float seconds)
{
	std::lock_guard<std::mutex> lock(m_guard);
	m_text = text;
	m_textSeconds = seconds;
}

void CALLBACK WinchRemote::dispatch(SIMCONNECT_RECV* pData, DWORD cbData, void* pContext)
{
	WinchRemote* pThis = static_cast<WinchRemote*>(pContext);
	switch (pData->dwID)
	{
	case SIMCONNECT_RECV_ID_EVENT:
	{
		const SIMCONNECT_RECV_EVENT* pEvent = static_cast<const SIMCONNECT_RECV_EVENT*>(pData);
		if (pEvent->uEventID == EVENT_6HZ)
		{
			pThis->sendStatus();
			pThis->sendText();
			pThis->sendReset();
		}
		else
		{
			pThis->handleEvent(pEvent->uEventID, pEvent->dwData);
		}
		break;
	}

	case SIMCONNECT_RECV_ID_EXCEPTION:
	{
		const SIMCONNECT_RECV_EXCEPTION* pException = static_cast<const SIMCONNECT_RECV_EXCEPTION*>(pData);
		wchar_t text[120];
		swprintf_s(text, L"ASK21_Winch: SimConnect exception %lu, packet %lu, parameter %lu\n",
			pException->dwException, pException->dwSendID, pException->dwIndex);
		OutputDebugStringW(text);

		static int logged = 0;
		if (logged < 100) // so that one that repeats can't fill the disk
		{
			++logged;
			FlightLog::instance().write("SimConnect exception %lu, packet %lu, parameter %lu",
				pException->dwException, pException->dwSendID, pException->dwIndex);
		}
		break;
	}
	}
}

void WinchRemote::handleEvent(DWORD eventId, DWORD data)
{
	Request request{ Command::RELEASE, data };
	if (eventId < (DWORD)Command::COUNT)
	{
		request.command = static_cast<Command>(eventId);
	}
	else if (eventId != EVENT_TOW_RELEASE)
	{
		return;
	}

	std::lock_guard<std::mutex> lock(m_guard);
	// Without a glider to collect them they'd be saved up for the next one.
	if (m_status.available && m_requests.size() < MAX_REQUESTS)
	{
		m_requests.push_back(request);
	}
}

void WinchRemote::sendStatus()
{
	WinchProtocol::Status status;
	{
		std::lock_guard<std::mutex> lock(m_guard);
		status = m_status;
	}
	status.version = WinchProtocol::VERSION;
	::SimConnect_SetClientData(m_hSimConnect, STATUS_DATA, STATUS_DEFINITION, SIMCONNECT_CLIENT_DATA_SET_FLAG_DEFAULT, 0, sizeof(status), &status);
}

void WinchRemote::sendText()
{
	std::string text;
	float seconds;
	{
		std::lock_guard<std::mutex> lock(m_guard);
		if (m_text.empty()) return;
		text.swap(m_text);
		seconds = m_textSeconds;
	}
	::SimConnect_Text(m_hSimConnect, SIMCONNECT_TEXT_TYPE_PRINT_RED, seconds, EVENT_TEXT, (DWORD)text.size() + 1, const_cast<char*>(text.c_str()));
}

void WinchRemote::sendReset()
{
	{
		std::lock_guard<std::mutex> lock(m_guard);
		if (m_resetTime == 0 || GetTickCount64() < m_resetTime) return;
		m_resetTime = 0;
	}
	::SimConnect_TransmitClientEvent(m_hSimConnect, SIMCONNECT_OBJECT_ID_USER, EVENT_RESET, 0, SIMCONNECT_GROUP_PRIORITY_HIGHEST, SIMCONNECT_EVENT_FLAG_GROUPID_IS_PRIORITY);
}
