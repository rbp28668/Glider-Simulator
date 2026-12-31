#pragma once
#include "Thread.h"
#include "../P3DCommon/CriticalSection.h"

class CommandInterpreter;
class RESTAPI;

// Class to run the REST API request receiver in its own thread.
class APIThread :
	public Thread
{
	CommandInterpreter* pInterpreter;
	RESTAPI* pApi;			// while it's answering requests
	CriticalSection guard;	// for pApi

	void setApi(RESTAPI* pApi);
public:
	APIThread(CommandInterpreter* pInterpreter);
	virtual ~APIThread();
	virtual unsigned run();
	bool stopAndWait(DWORD mS);	// false if it's still running after that
};

