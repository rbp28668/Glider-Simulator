// dllmain.cpp : Defines the entry point for the DLL application.
#include "pch.h"
#include <atlcomcli.h>

//From Prepar3D SDK
#include <Pdk.h>   
#include <InitGuid.h>
#include <ISimObject.h>

#include "FlightLog.h"
#include "WinchRemote.h"

using namespace P3D;

extern REFGUID GetClassId();
extern HRESULT New(__in __notnull IBaseObjectV400* pBaseObject, __out __notnull ISimObject** ppThisSim);
extern HRESULT RegisterProperties(__in __notnull ISimObjectManagerV400* pSimObjectMgr);

// Pointer to base Pdk, saved when DLLStart is called.
static CComPtr<IPdk> s_pPdk;

// Accessor function to get a given interface on the PDK
HRESULT GetPdk(__in REFIID riid, __out __notnull void** ppPdk)
{
	if (!s_pPdk)
	{
		return E_POINTER;
	}

	return s_pPdk->QueryInterface(riid, (void**)ppPdk);
}


BOOL APIENTRY DllMain(HMODULE hModule,
	DWORD  ul_reason_for_call,
	LPVOID lpReserved
)
{
	OutputDebugString(L"DLLMain");
	switch (ul_reason_for_call)
	{
	case DLL_PROCESS_ATTACH:
	case DLL_THREAD_ATTACH:
	case DLL_THREAD_DETACH:
	case DLL_PROCESS_DETACH:
		break;
	}
	return TRUE;
}

void __stdcall DLLStart(IPdk* pPdk)
{
	OutputDebugString(L"DLLStart");

	FlightLog::instance().start();

	CComPtr<ISimObjectManagerV400> spSimObjectMgr;  //Smart pointer reference to SimObject Manager

	HRESULT hr = E_FAIL;

	if (!pPdk)
	{
		goto Error;
	}

	s_pPdk = pPdk;

	//Get the SimObject manager to register a simobject class and its create factory callback
	if (FAILED(pPdk->QueryService(SID_SimObjectManager, IID_ISimObjectManagerV400, (void**)&spSimObjectMgr)))
	{
		goto Error;
	}

	//Register class and factory callback function
	if (FAILED(spSimObjectMgr->RegisterSimulationCategory(GetClassId(),    //Unique class Guid
		TEXT("Airplane"),      //Friendly classification
		New)))           //Factory function
	{
		goto Error;
	}

	if (FAILED(RegisterProperties(spSimObjectMgr)))
	{
		goto Error;
	}

	WinchRemote::instance().start();
	FlightLog::instance().write("Started");
	return;

Error:

	FlightLog::instance().write("Failed to start");
	return;
}


void __stdcall DLLStop()
{
	WinchRemote::instance().stop();
	FlightLog::instance().stop();
}