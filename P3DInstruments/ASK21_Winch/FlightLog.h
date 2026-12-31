#pragma once
#include <cstdio>
#include <mutex>
#include <string>

// Keeps a record of what happened to the user's glider, for finding faults on a simulator that has
// no debugger. It's ASK21_Winch.log beside the DLL. The one from P3D's previous run is kept as
// ASK21_Winch.old.log. If the file can't be written then nothing is logged.
class FlightLog
{
public:
	static FlightLog& instance();

	void start(); // call from DLLStart
	void stop();  // call from DLLStop

	void write(const char* format, ...); // as printf, without the newline

private:
	std::mutex m_guard;
	FILE* m_file = nullptr;
};
