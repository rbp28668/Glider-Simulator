#pragma once
#include "MessageHandler.h"

class Simulator;

// Winch launch commands: status, launch, release, power, fade and wing_drop.
class WinchMessageHandler : public MessageHandler
{
	Simulator* pSim;

	void reportStatus(std::string& output);

public:
	WinchMessageHandler(Prepar3D* p3d);
	virtual ~WinchMessageHandler();

	virtual void run(const std::string& cmd, const APIParameters& params, std::string& output);
};
