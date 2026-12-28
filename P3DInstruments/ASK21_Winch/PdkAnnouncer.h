#pragma once

#include <atlcomcli.h>
#include <Pdk.h>
#include <ISoundService.h>

#include "../FlightModel/LaunchAnnouncer.h"

// Plays the launch calls through P3D's sound service. The .wav files are in a "resources" folder
// next to this DLL (P3D's sound service doesn't take the .m4a files that P3DWinch uses).
class PdkAnnouncer : public LaunchAnnouncer
{
    // Kept while the sound plays, as releasing it could cut the sound short.
    CComPtr<P3D::ISoundInstanceV440> m_spSound;

public:
    void showText(const char* text) override;
    void playSound(const char* name) override;
};
