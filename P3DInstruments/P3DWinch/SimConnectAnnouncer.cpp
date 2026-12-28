#include "SimConnectAnnouncer.h"
#include "../P3DCommon/Prepar3D.h"

SimConnectAnnouncer::SimConnectAnnouncer(Prepar3D* pSim)
	: pSim(pSim)
{
	textEventId = pSim->nextRequestId();
}

void SimConnectAnnouncer::showText(const char* text)
{
	::SimConnect_Text(pSim->getHandle(), SIMCONNECT_TEXT_TYPE_PRINT_RED, 5, textEventId, DWORD(1 + strlen(text)), const_cast<char*>(text));
}

void SimConnectAnnouncer::playSound(const char* name)
{
	File file = resourceFolder.file(std::string(name) + ".m4a");
	player.Play(file);
}
