#pragma once
#include <string>
#include <fstream>
#include <Windows.h>
#include "../P3DCommon/CriticalSection.h"
class Prepar3D;

// Writes a log file for each day. Can be used from any thread.
class Logger
{
	std::string logPath;
	std::ofstream* output;
	CriticalSection guard;	// for output

	std::string getOutputPath(Prepar3D* p3d);
	void openOutput(Prepar3D* p3d);
	void write(Prepar3D* p3d, const std::string& text);

public:
	Logger(const char* logPath = nullptr);
	~Logger();

	void logCommand(Prepar3D* p3d,const std::string& cmd, const std::string& params);
	void logSession(Prepar3D* p3d, const std::string& event);
	void info(Prepar3D* p3d, const std::string& msg);
	void warn(Prepar3D* p3d, const std::string& msg);
	void error(Prepar3D* p3d, const std::string& msg);
};

