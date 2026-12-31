#include "stdafx.h"
#include <string>
#include <system_error>
#include "APIThread.h"
#include "CommandInterpreter.h"
#include "HTTPException.h"
#include "RESTAPI.h"

APIThread::APIThread(CommandInterpreter* pInterpreter) 
	: Thread(false)
	, pInterpreter(pInterpreter)
	, pApi(0)
{
}

APIThread::~APIThread()
{
}

void APIThread::setApi(RESTAPI* pApi)
{
	CriticalSection::Lock lock(guard);
	this->pApi = pApi;
}

// Nothing may escape from here, as it would end the program. If the web address can't be used,
// perhaps because another P3DControl has it, then keep trying.
unsigned APIThread::run()
{
	static const int RETRY_TIME = 5000; // ms
	std::string problem;
	while (running()) {
		std::string latest;
		try {
			RESTAPI api(pInterpreter);
			if (!problem.empty()) {
				pInterpreter->logInfo("Web requests are being answered again");
				problem.clear();
			}

			// So that it can be stopped, but only while it exists.
			struct Current {
				APIThread* thread;
				Current(APIThread* thread, RESTAPI* api) : thread(thread) { thread->setApi(api); }
				~Current() { thread->setApi(0); }
			} current(this, &api);

			api.receiveRequests();
			return 0; // it's been stopped
		}
		catch (const HTTPException& ex) {
			latest = std::string(ex.what()) + ": " + std::system_category().message(ex.code());
			if (ex.code() == ERROR_ACCESS_DENIED) {
				latest += " (has the address been reserved? See HTTPURL.cpp)";
			}
		}
		catch (const std::exception& ex) {
			latest = ex.what();
		}
		if (latest != problem) { // only once, however long it lasts
			problem = latest;
			pInterpreter->logError("Can't answer web requests, so the instructor station won't work. " + problem);
		}
		for (int waited = 0; waited < RETRY_TIME && running(); waited += 100) {
			::Sleep(100);
		}
	}
	return 0;
}

bool APIThread::stopAndWait(DWORD mS)
{
	const ULONGLONG end = ::GetTickCount64() + mS;
	stop();
	do {
		{
			CriticalSection::Lock lock(guard);
			if (pApi) {
				pApi->stop();
			}
		}
		if (waitToFinish(20)) return true;
	} while (::GetTickCount64() < end);
	return false;
}
