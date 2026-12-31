#include "pch.h"
#include <string>
#include <atlcomcli.h>
#include <InitGuid.h> // must come after atlcomcli.h
#include "FlightLog.h"
#include "PdkAnnouncer.h"

using namespace P3D;

extern HRESULT GetPdk(__in REFIID riid, __out __notnull void** ppPdk);

static const double FULL_VOLUME = 10000; // 1/100 dB, the top of P3D's range

// Folder holding this DLL's resources, with a trailing backslash. Empty if it can't be found.
static std::wstring GetResourceFolder()
{
    HMODULE hModule = NULL;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        reinterpret_cast<LPCWSTR>(&GetResourceFolder), &hModule))
    {
        return std::wstring();
    }

    wchar_t path[MAX_PATH];
    const DWORD length = GetModuleFileNameW(hModule, path, MAX_PATH);
    if (length == 0 || length >= MAX_PATH) // failed or truncated
    {
        return std::wstring();
    }

    const std::wstring dll(path, length);
    return dll.substr(0, dll.find_last_of(L'\\') + 1) + L"resources\\";
}

// Nothing to do: progress is available from the launch properties instead.
void PdkAnnouncer::showText(const char* text)
{
}

// A missing sound mustn't affect the launch, so failures are only reported to the debugger and the log.
void PdkAnnouncer::playSound(const char* name)
{
    if (m_spSound)
    {
        m_spSound->Stop();
        m_spSound.Release();
    }

    const std::string file(name);
    const std::wstring path = GetResourceFolder() + std::wstring(file.begin(), file.end()) + L".wav";

    CComPtr<IPdkV01> spPdk;
    CComPtr<ISoundServiceV440> spSoundService;
    CComPtr<IUnknown> spUnknown;
    if (FAILED(GetPdk(IID_IPdkV01, (void**)&spPdk))
        || FAILED(spPdk->QueryService(SID_SoundService, IID_ISoundServiceV440, (void**)&spSoundService))
        || FAILED(spSoundService->CreateSoundInstance(path.c_str(), SOUND_GROUP_VOICE, VIEW_POINT_ALL,
            false /*looping*/, false /*3D*/, false /*pitch control*/, (void**)&spUnknown))
        || !spUnknown
        || FAILED(spUnknown->QueryInterface(IID_ISoundInstanceV440, (void**)&m_spSound)))
    {
        OutputDebugStringW((L"ASK21_Winch: unable to load sound " + path + L"\n").c_str());
        FlightLog::instance().write("Unable to load sound %s.wav", name);
        return;
    }

    m_spSound->SetVolume(FULL_VOLUME);
    if (FAILED(m_spSound->Play()))
    {
        OutputDebugStringW((L"ASK21_Winch: unable to play sound " + path + L"\n").c_str());
        FlightLog::instance().write("Unable to play sound %s.wav", name);
    }
}
