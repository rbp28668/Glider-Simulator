#pragma once
#include <atomic>

// Class to abstract a win32 thread.
class Thread
{
private:
	HANDLE threadHandle;
	DWORD threadId;
	std::atomic<bool> shouldTerminate;

	static DWORD WINAPI threadFunction(void * obj);

public:
	Thread(bool autostart = true);
	virtual ~Thread();
	void start();
	virtual unsigned run() = 0;
	bool waitToFinish(DWORD mS = INFINITE);	// false if it's still running after that
	void stop();
	HANDLE handle() { return threadHandle; }
	bool running() { return !shouldTerminate; }

};

