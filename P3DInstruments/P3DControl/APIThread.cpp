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
{
}

APIThread::~APIThread()
{
}

// Nothing may escape from here, as it would end the program. If the web address can't be used,
// perhaps because another P3DControl has it, then keep trying.
unsigned APIThread::run()
{
	static const DWORD RETRY_TIME = 5000; // ms
	std::string problem;
	for (;;) {
		std::string latest;
		try {
			RESTAPI api(pInterpreter);
			if (!problem.empty()) {
				pInterpreter->logInfo("Web requests are being answered again");
				problem.clear();
			}
			api.receiveRequests();
			return 0; // the queue has been closed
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
		::Sleep(RETRY_TIME);
	}
}

void APIThread::stop() {
	// TODO, figure out how to cleanly terminate the thread.
}
