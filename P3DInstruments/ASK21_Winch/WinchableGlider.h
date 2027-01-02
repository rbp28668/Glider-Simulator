#pragma once
#include <atlcomcli.h>
#include <math.h>
#include <float.h>
#include <InitGuid.h>
#include <vector>

#include <Pdk.h>
#include <ISimObject.h>
#include <ISimObjectAI.h>
#include <ISimObjectAttachments.h>
#include <IDataLoader.h>
#include <IGlobalData.h>


#include <algorithm>

#include "../FlightModel/simulation.h"
#include "../FlightModel/LaunchController.h"
#include "../FlightModel/LimitMonitor.h"
#include "PdkAnnouncer.h"

#define SIM_RATE 60 // Nominal simulation rate (Hz)

using namespace std;
using namespace P3D;

extern HRESULT GetPdk(__in REFIID riid, __out __notnull void** ppPdk);


// GUID for ASK21 {22E0950B-ABD1-4E5C-AF6C-E070FD0A8EBD}
class __declspec(uuid("{22E0950B-ABD1-4E5C-AF6C-E070FD0A8EBD}")) WinchableGlider : public ISimObjectV440, IAirplaneServiceV01, IAvatarAttachServiceV01
{
    const float METRES_TO_FEET = 3.280839895f;
    const float FEET_TO_METRES = 1.0f / METRES_TO_FEET;

    // Private class to provide the main simulation callback from P3D.  Delegates behavious to WinchableGlider
    class MainSimulation : public ISimulationV310
    {
        volatile long m_refCount = 0;  // COM reference count
        WinchableGlider* m_pGlider = 0;

    public:

        MainSimulation(WinchableGlider* pGlider);
        ~MainSimulation();

        // Basic COM IUnknown methods
        STDMETHOD_(ULONG, AddRef)()   override;
        STDMETHOD_(ULONG, Release)()  override;
        STDMETHOD(QueryInterface)(__in REFIID riid, void** ppv)  override;

        // ISimulationV310
        STDMETHOD(SaveLoadState)(__in __notnull PSaveLoadCallback pfnCallback, __in const BOOL bSave) override;
        STDMETHOD(Update)(double dDeltaT)   override;
        STDMETHOD(Serialize)(__in NetOutPublic& netOut) override;
        STDMETHOD(Deserialize)(__in NetInPublic& netIn) override;

    };



    IBaseObjectV400* m_pBaseObject;
    SurfaceInfoV400 m_SurfaceInfo{};
    WeatherInfoV400 m_WeatherInfo{};
    static WorldConstants  ms_WorldConstants;

    Simulation m_flightModel; // the actual flight model.
    ControlInputs m_controls; // pilot's inputs, set by P3D events and passed to the flight model on each update.
    bool m_wheelBrakeButton = false; // true while the wheel brake button is held.
    PdkAnnouncer m_announcer;     // must be before m_launcher, which uses it.
    LaunchController m_launcher{ &m_announcer, &m_flightModel, 0.0f }; // runs the winch launch sequence. No settling: the glider is already parked.
    double m_launchTime = 0;      // simulated seconds since the launch started.
    V3d<NumberT> m_feltForce{ 0, 0, -9.81 }; // smoothed specific force (m/s^2, body axes) for the ball, G and vario.
    LimitMonitor m_limits;        // overspeed, G and crash detection.
    bool m_remoteControlled = false; // P3DControl has been told about this glider.
    bool m_launchArmed = false;   // cable release was pulled ready for a launch: letting go starts it.
    MainSimulation* m_pSimulation = nullptr; // ISimulation main callback.

    double m_startLat = 0;
    double m_startLon = 0;

    // Set while P3D is moving the glider itself (e.g. slew), so that the flight model
    // picks up the new position before it next runs.
    bool m_bResyncNeeded = false;

    // Crashed, and P3D hasn't moved the glider since. It stays where it is until the scenario is reset.
    bool m_bBroken = false;

    // For the log. See FlightLog.
    int m_loggedMode = 0;
    int m_loggedStage = 0;
    ULONGLONG m_nextLogTime = 0;  // GetTickCount64() values
    ULONGLONG m_stopLogTime = 0;

    void LogProgress(int mode, double dDeltaT);

    // For telling the flight model's faults from P3D's: what P3D was last asked to do, and whether it did.
    DXYZ m_sentPosition = {};    // lon, alt, lat
    DXYZ m_sentOrientation = {}; // pitch, heading, bank
    DXYZ m_sentVelocity = {};    // feet/sec, world axes
    int m_updateCount = 0;       // calls to Update since the last line of the log
    HRESULT m_surfaceResult = S_OK;
    HRESULT m_weatherResult = S_OK;
    HRESULT m_positionResult = S_OK;
    int m_resultsLogged = 0;
    unsigned long m_loggedBadValues = 0;
    ULONGLONG m_nextBadValuesTime = 0;
    void LogResult(const char* action, HRESULT result, HRESULT& last);
    void LogBadValues();
    void ReportInterruptedLaunch(const char* reason);

    void SyncStateFromBase();
    void FollowAltitude();
    void CancelLaunch();
    void ResetWinchPower();
    bool StartLaunch();
    void HandleRemoteCommands();
    void PublishRemoteStatus();
    void UpdateFeltForce(double dDeltaT);
    void CheckLimits(double dDeltaT);
    void Break(LimitMonitor::Crash cause, double dDeltaT);
    double GetClosingSpeed() const;
    static bool IsCrashDetectionOn();
    bool IsReadyToLaunch() const;
    bool CanLaunch() const;
    static bool IsExternallyPositioned(int bfMode);



    bool m_bSupportsLabel = false;

public:

    WinchableGlider(IBaseObjectV400* pBaseObject);
    ~WinchableGlider();

    // Property Accessors

    void   SetElevator(float fElevator) { m_controls.elevator = (float)max(min(fElevator, 1.0f), -1.0f); }
    void   SetAilerons(float fAilerons) { m_controls.aileron = (float)max(min(fAilerons, 1.0f), -1.0f); }
    void   SetRudder(float fRudder)     { m_controls.rudder = (float)max(min(fRudder, 1.0f), -1.0f); }
    void   SetSpoilers(float fSpoilers) { m_controls.spoiler = (float)max(min(fSpoilers, 1.0f), 0.0f); UpdateWheelBrake(); }
    void   SetWheelBrakeButton(bool bPressed) { m_wheelBrakeButton = bPressed; UpdateWheelBrake(); }
    void   UpdateWheelBrake();
    void   SetCableRelease(bool bPulled);

    // Instructor controls
    void   AdjustWinchPower(double dChange) { m_launcher.adjustPower(dChange); }
    void   FadeWinchPower() { m_launcher.startPowerFade(m_launchTime); }
    void   DropWing(bool bRight) { if (m_launcher.isLaunching()) m_launcher.dropWing(m_launchTime, bRight); }

    float  GetPctElevator()     const { return m_controls.elevator; }
    float  GetPctAilerons()     const { return m_controls.aileron; }
    float  GetPctRudder()       const { return m_controls.rudder; }
    float  GetPctSpoilers()     const { return m_controls.spoiler; }
    float  GetPctWheelBrake()   const { return m_controls.brake; }

    int    GetLaunchStage()     const { return static_cast<int>(m_launcher.getStage()); }
    double GetCableTension()    const { return m_flightModel.get_winch_tension(); } // N
    // Winch throttle, 0 to 1. The winch keeps its last setting after release, so only report it while the cable is on.
    double GetWinchPower()      const { return m_flightModel.is_winch_engaged() ? m_flightModel.get_winch_throttle() : 0.0; }

    float  GetAlpha()           const { return (float) m_flightModel.get_state().AngleOfAttack(); }
    float  GetBeta()            const { return (float) m_flightModel.get_state().SideslipAngle(); }
    // Instruments. Signs are P3D's: nose up is negative pitch and right bank is negative bank.
    double GetTrueAirspeed()    const; // ft/s
    double GetKohlsman()        const; // mb
    double GetAttitudePitch()   const { return -m_flightModel.get_state().orientation().to_euler()[1]; }
    double GetAttitudeBank()    const { return -m_flightModel.get_state().orientation().to_euler()[0]; }
    double GetHeadingRate()     const; // rad/s, positive right
    double GetTurnRate()        const { return m_flightModel.get_state().angular_velocity()[2]; } // rad/s, positive right
    double GetSlipBall()        const; // -1 to 1, positive right
    double GetGForce()          const;
    double GetVarioRate()       const; // ft/s, total energy
    double GetYawString()       const; // rad, positive when the string's free end is to the right

    // Limits. The record starts again with each launch.
    const LimitMonitor& GetLimits() const { return m_limits; }

    float  GetTotalVelocity()   const { return (float) m_flightModel.getTotalVelocity(); }
    bool   IsOnGround()         const { return m_flightModel.is_on_ground(); }

    static WorldConstants& getWorldConstants() { return ms_WorldConstants; }


    volatile LONG   m_refCount;

    // IUnknown

    STDMETHOD_(ULONG, AddRef)()   override;
    STDMETHOD_(ULONG, Release)()  override;
    STDMETHOD(QueryInterface)(__in REFIID riid, void** ppv)  override;

    // IServiceProvider Implementation
    STDMETHOD(QueryService)(__in REFGUID guidService, __in REFIID riid, void** ppv) override;

    // ISimObjectV440 Implementation
    STDMETHOD(LoadConstantData)(__out void** ppConstantData)          override;
    STDMETHOD(UnloadConstantData)(__inout void** ppConstantData)      override;
    STDMETHOD(LoadDynamicData)()                                     override;
    STDMETHOD(Init)()                                                override;
    STDMETHOD(DeInit)()                                              override;

    STDMETHOD_(BOOL, SupportsLabels)()                      const   override;
    STDMETHOD(SetSupportsLabels)(BOOL bOn)                         override;
     
    STDMETHOD_(void, OnModeChange)(int bfMode)                     override;
    STDMETHOD_(void, OnPositionInit)()                             override;
    STDMETHOD_(void, OnSpeedInit)(float fSpeed)                    override;

    STDMETHOD(QueryBaseObject)(__in REFIID riid, void** ppv) override;

    STDMETHOD(GetMainSimRate)(__out float& fSimRate)         const override;
    STDMETHOD(GetMainMinMaxSimRates)(__out float& fMinSimRate, __out float& fMaxSimRate) const override;
    STDMETHOD(SetMainMinMaxSimRates)(__in  float  fMinSimRate, __in  float  fMaxSimRate)       override;

 
    // IAircraftServiceV01
    STDMETHOD_(float, GetIndicatedAirspeed)()                const override;  //Feet per second

    // IAvatarAttachServiceV01
    STDMETHOD_(BOOL, CanAvatarAttach()) const override;
    STDMETHOD_(BOOL, CanAvatarDetach()) const override;

    // Property accessors
    static STDMETHODIMP SetElevator(__in ISimObject& Sim, __in double dProperty, __in int iIndex);
    static STDMETHODIMP SetAilerons(__in ISimObject& Sim, __in double dProperty, __in int iIndex);
    static STDMETHODIMP SetRudder(__in ISimObject& Sim, __in double dProperty, __in int iIndex);
    static STDMETHODIMP SetSpoilers(__in ISimObject& Sim, __in double dProperty, __in int iIndex);
    static STDMETHODIMP WheelBrakeOn(__in ISimObject& Sim, __in double dProperty, __in int iIndex);
    static STDMETHODIMP WheelBrakeOff(__in ISimObject& Sim, __in double dProperty, __in int iIndex);
    static STDMETHODIMP CableReleasePull(__in ISimObject& Sim, __in double dProperty, __in int iIndex);
    static STDMETHODIMP CableReleaseClose(__in ISimObject& Sim, __in double dProperty, __in int iIndex);

    // Instructor controls for the winch launch.
    static STDMETHODIMP WinchPowerUp(__in ISimObject& Sim, __in double dProperty, __in int iIndex);
    static STDMETHODIMP WinchPowerDown(__in ISimObject& Sim, __in double dProperty, __in int iIndex);
    static STDMETHODIMP WinchPowerFade(__in ISimObject& Sim, __in double dProperty, __in int iIndex);
    static STDMETHODIMP WingDropLeft(__in ISimObject& Sim, __in double dProperty, __in int iIndex);
    static STDMETHODIMP WingDropRight(__in ISimObject& Sim, __in double dProperty, __in int iIndex);

    static STDMETHODIMP GetPctElevator(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex);
    static STDMETHODIMP GetPctAilerons(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex);
    static STDMETHODIMP GetPctRudder(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex);
    static STDMETHODIMP GetPctSpoilers(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex);
    static STDMETHODIMP GetPctWheelBrake(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex);
    static STDMETHODIMP GetLaunchStage(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex);
    static STDMETHODIMP GetCableTension(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex);
    static STDMETHODIMP GetWinchPower(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex);

    // Control surface deflections for animating the visual model.
    static STDMETHODIMP GetElevatorDeflection(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex);
    static STDMETHODIMP GetAileronDeflection(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex);
    static STDMETHODIMP GetRudderDeflection(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex);

    // Instrument readings, for the cockpit gauges and P3DInstruments.
    static STDMETHODIMP GetAirspeedIndicated(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex);
    static STDMETHODIMP GetAirspeedTrue(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex);
    static STDMETHODIMP GetKohlsman(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex);
    static STDMETHODIMP GetAttitudePitch(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex);
    static STDMETHODIMP GetAttitudeBank(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex);
    static STDMETHODIMP GetHeadingRate(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex);
    static STDMETHODIMP GetTurnRate(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex);
    static STDMETHODIMP GetSlipBall(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex);
    static STDMETHODIMP GetGForce(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex);
    static STDMETHODIMP GetVarioRate(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex);
    static STDMETHODIMP GetYawString(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex);
    static STDMETHODIMP GetInstrumentOn(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex);

    // Overspeed, G and crash detection.
    static STDMETHODIMP GetOverspeed(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex);
    static STDMETHODIMP GetMaxGForce(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex);
    static STDMETHODIMP GetMinGForce(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex);
    static STDMETHODIMP GetLimitsExceeded(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex);
    static STDMETHODIMP GetCrashCause(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex);
    static STDMETHODIMP GetTouchdownRate(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex);

    static STDMETHODIMP GetAlpha(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex);
    static STDMETHODIMP GetBeta(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex);
    static STDMETHODIMP GetTotalVelocity(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex);
    static STDMETHODIMP IsOnGround(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex);




    // Method for the main simulation to call into to do the actual update.
    HRESULT Update(double dDeltaT);

    // Normal mode - when none of the flags are set. Not SIMOBJECT_MODE_FREEZE_ALTITUDE: see FollowAltitude.
    BOOL IsNormalMode() const
    {
        return (0 == (m_pBaseObject->GetMode() & (SIMOBJECT_MODE_PAUSE | SIMOBJECT_MODE_DISABLED | SIMOBJECT_MODE_SLEW | SIMOBJECT_MODE_CRASH | SIMOBJECT_MODE_FREEZE_POSITION
            | SIMOBJECT_MODE_FREEZE_ATTITUDE | SIMOBJECT_MODE_FREEZE_LATLON)));
    }

    void GetGlobalData();

    BOOL ShouldSetPosition() const
    {
        // Allow P3D to control position for remote objects.
        if (m_pBaseObject->GetNetworkMode() == NET_MODE_TYPE_REMOTE ||
            m_pBaseObject->GetNetworkMode() == NET_MODE_TYPE_SLAVE)
        {
            return FALSE;
        }

        return TRUE;
    }

};




