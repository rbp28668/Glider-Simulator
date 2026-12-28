#pragma once

#include "../P3DCommon/Folder.h"
#include "../FlightModel/LaunchAnnouncer.h"
#include "SimplePlayer.h"

class Prepar3D;

// Announces launch progress using on-screen text in P3D and sound files from the resource folder.
class SimConnectAnnouncer : public LaunchAnnouncer
{
	Prepar3D* pSim;
	unsigned long textEventId; // SIMCONNECT_CLIENT_EVENT_ID
	Directory resourceFolder;
	SimplePlayer player;  // of sound effects

public:
	SimConnectAnnouncer(Prepar3D* pSim);

	void setResourceFolder(const Directory& folder) { resourceFolder = folder; }

	void showText(const char* text) override;
	void playSound(const char* name) override;
};
