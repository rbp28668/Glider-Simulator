#pragma once
#include "MessageHandler.h"

class Simulator;

// The state of P3D and the user's aircraft. The only command is status.
class SimMessageHandler : public MessageHandler
{
	Simulator* pSim;

	void reportStatus(std::string& output);

public:
	SimMessageHandler(Prepar3D* p3d);
	virtual ~SimMessageHandler();

	virtual void run(const std::string& cmd, const APIParameters& params, std::string& output);
};
