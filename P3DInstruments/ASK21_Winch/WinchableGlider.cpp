#include "pch.h"


#include "WinchableGlider.h"
#include "FlightLog.h"
#include "../FlightModel/bad_values.h"
#include "WinchRemote.h"

static const double GRAVITY = 9.81; // m/s^2, as in the flight model

// Static declaration
WorldConstants  WinchableGlider::ms_WorldConstants;

/*
* Internal ISimulation object
*/

WinchableGlider::MainSimulation::MainSimulation(WinchableGlider* pGlider)
: m_pGlider(pGlider){

}

WinchableGlider::MainSimulation::~MainSimulation() {
    m_pGlider = 0;
}

ULONG WinchableGlider::MainSimulation::AddRef() { return InterlockedIncrement(&m_refCount); }

ULONG WinchableGlider::MainSimulation::Release(){
    ULONG   RetVal = InterlockedDecrement(&m_refCount);
    if (RetVal == 0) { delete this; }
    else if (RetVal & 0x80000000) { __debugbreak(); }
    return RetVal;
}

HRESULT WinchableGlider::MainSimulation::QueryInterface(__in REFIID riid, void** ppv) {
    HRESULT hr = E_NOINTERFACE;

    if (!ppv)
    {
        goto Error;
    }

    *ppv = NULL;

    if (IsEqualIID(riid, IID_IUnknown))
    {
        *ppv = static_cast<IUnknown*>(this);
    }
    else if (IsEqualIID(riid, IID_ISimulationV310))
    {
        *ppv = static_cast<ISimulationV310*>(this);
    }
    else if (IsEqualIID(riid, IID_ISimulationV01))
    {
        *ppv = static_cast<ISimulationV01*>(this);
    }
    else if (IsEqualIID(riid, IID_ISimulation))
    {
        *ppv = static_cast<ISimulation*>(this);
    }

    if (*ppv)
    {
        hr = S_OK;
        AddRef();
    }

Error:

    return hr;
}


// Saves / loads nothing
HRESULT WinchableGlider::MainSimulation::SaveLoadState(__in __notnull PSaveLoadCallback pfnCallback, __in const BOOL bSave){
    if (!pfnCallback)
    {
        return E_FAIL;
    }

    return S_OK;
}

// Delegate updates to parent object.
HRESULT WinchableGlider::MainSimulation::Update(double dDeltaT){
    if (m_pGlider != 0) {
        try {
            return m_pGlider->Update(dDeltaT);
        }
        catch (const std::exception& e) { // only to record it: P3D deals with it as before
            FlightLog::instance().write("Exception in update: %s", e.what());
            throw;
        }
    }
    else {
        return E_FAIL;
    }
}

// Multiplayer serialization
 /** Only called when in an active multiplayer session. This function can be implemented to create network packets that are then broadcast
 * to other clients for this ISimulation instance. The NetOutPublic interface is defined in NetInOutPublic.h */
HRESULT WinchableGlider::MainSimulation::Serialize(__in NetOutPublic& netOut) {
    return E_FAIL;
}

/** Only called when in an active multiplayer session. This function can be implemented to deserialize network packets that have been sent
* by other clients for this ISimulation instance. The NetInPublic interface is defined in NetInOutPublic.h. */
HRESULT WinchableGlider::MainSimulation::Deserialize(__in NetInPublic& netIn) {
    return E_FAIL;
}


/*
* WinchableGlider
*/

WinchableGlider::WinchableGlider(IBaseObjectV400* pBaseObject) :
    m_pBaseObject(pBaseObject)
    , m_refCount(1) // New() hands this first reference to P3D
{
    // TODO
}

WinchableGlider::~WinchableGlider()
{
    // TODO
}


// IUnknown::AddRef
// Increments object reference count
ULONG WinchableGlider::AddRef(){ 
    return InterlockedIncrement(&m_refCount); 
}

// IUnknown::Release
// Decrements object reference count and deletes itself if 0
ULONG WinchableGlider::Release(){
    ULONG   RetVal = InterlockedDecrement(&m_refCount);
    if (RetVal == 0) { delete this; }
    else if (RetVal & 0x80000000) { __debugbreak(); }
    return RetVal;
}

// IUnknown::QueryInterface
// Sees if this object supports the given interface and if so
// returns a pointer to that interface.
HRESULT WinchableGlider::QueryInterface(__in REFIID riid, void** ppv){
    HRESULT hr = E_NOINTERFACE;

    if (!ppv)
    {
        goto Error;
    }

    *ppv = NULL;

    if (IsEqualIID(riid, IID_ISimObject))
    {
        *ppv = static_cast<ISimObject*>(this);
    }
    else if (IsEqualIID(riid, IID_ISimObjectV01))
    {
        *ppv = static_cast<ISimObjectV01*>(this);
    }
    else if (IsEqualIID(riid, IID_ISimObjectV02))
    {
        *ppv = static_cast<ISimObjectV02*>(this);
    }
    else if (IsEqualIID(riid, IID_ISimObjectV03))
    {
        *ppv = static_cast<ISimObjectV03*>(this);
    }
    else if (IsEqualIID(riid, IID_ISimObjectV400))
    {
        *ppv = static_cast<ISimObjectV400*>(this);
    }
    else if (IsEqualIID(riid, IID_ISimObjectV440))
    {
        *ppv = static_cast<ISimObjectV440*>(this);
    }
    else if (IsEqualIID(riid, IID_IAircraftService))
    {
        *ppv = static_cast<IAircraftService*>(this);
    }
    else if (IsEqualIID(riid, IID_IAircraftServiceV01))
    {
        *ppv = static_cast<IAircraftServiceV01*>(this);
    }
    else if (IsEqualIID(riid, IID_IAirplaneServiceV01))
    {
        *ppv = static_cast<IAirplaneServiceV01*>(this);
    }
    else if (IsEqualIID(riid, IID_IAvatarAttachServiceV01))
    {
        *ppv = static_cast<IAvatarAttachServiceV01*>(this);
    }
    else if (IsEqualIID(riid, IID_IServiceProvider))
    {
        *ppv = static_cast<IServiceProvider*>(this);
    }
    else if (IsEqualIID(riid, IID_IUnknown))
    {
        *ppv = static_cast<WinchableGlider*>(this);
    }


    if (*ppv)
    {
        hr = S_OK;
        AddRef();
    }

Error:

    return hr;
}

// IServiceProvider::QueryService
// Sees if the object supports a given service and interface.
HRESULT WinchableGlider::QueryService(__in REFGUID guidService, __in REFIID riid, void** ppv){
    HRESULT hr = E_NOINTERFACE;

    if (!ppv)
    {
        goto Error;
    }

    *ppv = NULL;

    if (IsEqualIID(guidService, SID_SimObject))
    {
        hr = QueryInterface(riid, ppv);
    }
    else if (IsEqualIID(guidService, SID_AirplaneService))
    {
        hr = QueryInterface(riid, ppv);
    }
    else if (IsEqualIID(guidService, SID_AircraftService))
    {
        hr = QueryInterface(riid, ppv);
    }
    else if (IsEqualIID(guidService, SID_AvatarAttachService))
    {
        hr = QueryInterface(riid, ppv);
    }

Error:

    return hr;

}

// ISimObjectV440::LoadConstantData
// Where your object class should load data from the disk. The return data is cached for subsequent instances of this same object.
HRESULT  WinchableGlider::LoadConstantData(__out void** ppConstantData) {
    return S_OK; // Nothing to load: any failure here stops P3D creating the aircraft
}

// ISimObjectV440::UnloadConstantData
// Where your object class should unload data from the disk. The return data is cached for subsequent instances of this same object.
HRESULT  WinchableGlider::UnloadConstantData(__inout void** ppConstantData) {
    return S_OK;
}

// ISimObjectV440::LoadDynamicData
// Called on each object instance. This would be an appropriate place to create the object's runtime subsystems.
HRESULT  WinchableGlider::LoadDynamicData() {
    return S_OK; // No runtime subsystems to create
}

// ISimObjectV440::Init
// An appropriate place to initialize data and establish references between subsystems.
HRESULT  WinchableGlider::Init() {

    HRESULT hr = E_FAIL;
    if (m_pSimulation) { // Shouldn't already exist
        return hr;
    }

    m_pSimulation = new WinchableGlider::MainSimulation(this);
    if (m_pSimulation == 0) {
        return hr;
    }
    m_pSimulation->AddRef();

    hr = m_pBaseObject->RegisterSimulation(static_cast<WinchableGlider::MainSimulation*>(m_pSimulation), SIM_RATE /*Hz*/);

    return hr;
}

// ISimObjectV440::DeInit
// Can be used to release inter-system references prior to the object being destroyed.
HRESULT  WinchableGlider::DeInit() {
    if (m_remoteControlled)
    {
        WinchRemote::instance().clear();
        m_remoteControlled = false;
    }
    if (m_pSimulation) { // May not exist if Init failed
        m_pSimulation->Release();
        m_pSimulation = 0;
    }
    return S_OK;
}

// ISimObjectV440::SupportsLabels
//Does this simobject support label display?
BOOL WinchableGlider::SupportsLabels() const{ 
    return m_bSupportsLabel; 
}

// ISimObjectV440::SetSupportsLabels
//Should this simobject support label display?
HRESULT WinchableGlider::SetSupportsLabels(BOOL bOn){ 
    m_bSupportsLabel = (bOn != FALSE); 
    return S_OK; 
}    

// What P3D's mode flags mean, for people.
static std::string DescribeMode(int mode)
{
    static const struct { int flag; const char* name; } names[] = {
        { SIMOBJECT_MODE_PAUSE, "paused" },
        { SIMOBJECT_MODE_SLEW, "slew is on" },
        { SIMOBJECT_MODE_DISABLED, "disabled" },
        { SIMOBJECT_MODE_CRASH, "crashed" },
        { SIMOBJECT_MODE_FREEZE_POSITION, "position frozen" },
        { SIMOBJECT_MODE_FREEZE_ATTITUDE, "attitude frozen" },
        { SIMOBJECT_MODE_FREEZE_ALTITUDE, "altitude frozen" },
        { SIMOBJECT_MODE_FREEZE_LATLON, "lat/lon frozen" },
    };
    std::string text;
    for (const auto& name : names)
    {
        if (mode & name.flag)
        {
            text += (text.empty() ? "" : ", ") + std::string(name.name);
            mode &= ~name.flag;
        }
    }
    if (mode != 0)
    {
        char other[20];
        sprintf_s(other, "0x%x", mode);
        text += (text.empty() ? "" : ", ") + std::string(other);
    }
    return text.empty() ? "normal" : text;
}

// Something other than the pilot, the instructor or the winch is about to end the launch. Without
// this the glider just stops flying, with nothing to say why.
void WinchableGlider::ReportInterruptedLaunch(const char* reason)
{
    if (m_launcher.isLaunching() && m_pBaseObject->IsUser())
    {
        const std::string text = std::string("Winch launch stopped: ") + reason;
        FlightLog::instance().write("%s", text.c_str());
        WinchRemote::instance().showText(text, 15.0f);
    }
}

// Log when P3D starts or stops refusing something it's asked for on every update.
void WinchableGlider::LogResult(const char* action, HRESULT result, HRESULT& last)
{
    static const int MAX_LOGGED = 100; // so that one that keeps changing can't fill the disk
    if (result == last) return;
    last = result;
    if (m_resultsLogged < MAX_LOGGED && m_pBaseObject->IsUser())
    {
        ++m_resultsLogged;
        FlightLog::instance().write("P3D %s %s (0x%08lx)", FAILED(result) ? "refused to" : "agreed to", action, (unsigned long)result);
    }
}

// Log that the flight model has had to replace invalid numbers, at most once a second.
void WinchableGlider::LogBadValues()
{
    const unsigned long count = bad_value_count();
    const ULONGLONG now = GetTickCount64();
    if (count == m_loggedBadValues || now < m_nextBadValuesTime || !m_pBaseObject->IsUser()) return;
    FlightLog::instance().write("Flight model has replaced %lu invalid numbers, %lu of them new", count, count - m_loggedBadValues);
    m_loggedBadValues = count;
    m_nextBadValuesTime = now + 1000;
}

// Log every change of mode or launch stage, and the flight each second from the start of a launch
// until a minute after the last change. The position is what P3D has, not the flight model, so
// that it shows what P3D does with the glider while the flight model isn't in control. "Sent" is
// what the flight model last asked for: the two should match unless P3D has taken over.
void WinchableGlider::LogProgress(int mode, double dDeltaT)
{
    static const ULONGLONG KEEP_LOGGING = 60000; // ms
    const ULONGLONG now = GetTickCount64();
    const int stage = GetLaunchStage();
    ++m_updateCount;

    // Whatever freezes the altitude may do it on and off all the time, so that alone can wait its turn.
    const int changes = mode ^ m_loggedMode;
    const bool changed = stage != m_loggedStage || (changes & ~SIMOBJECT_MODE_FREEZE_ALTITUDE) != 0
        || (changes != 0 && now >= m_nextLogTime);
    if (changed)
    {
        FlightLog::instance().write("Mode %s (0x%x), launch stage %d%s", DescribeMode(mode).c_str(), mode, stage,
            m_bBroken ? ", broken" : "");
        m_loggedMode = mode;
        m_loggedStage = stage;
        m_stopLogTime = now + KEEP_LOGGING;
    }
    if (stage != 0)
    {
        m_stopLogTime = now + KEEP_LOGGING;
    }
    if (now >= m_stopLogTime || (now < m_nextLogTime && !changed))
    {
        return;
    }
    m_nextLogTime = now + 1000;
    const int updates = m_updateCount;
    m_updateCount = 0;

    DXYZ position, orientation, velocity, rotation; // as in SyncStateFromBase
    if (FAILED(m_pBaseObject->GetPosition(position, orientation, velocity, rotation)))
    {
        return;
    }
    static const double DEGREES = 180 / 3.14159265358979;
    FlightLog::instance().write("lat %.6f lon %.6f alt %.0f ft, ground %.0f ft, pitch %.1f bank %.1f hdg %.1f, "
        "velocity N %.1f E %.1f up %.1f ft/s, IAS %.0f kt, G %.1f, stick %.2f %.2f rudder %.2f airbrake %.2f, tension %.0f N, dt %.4f, "
        "updates %d, sent lat %.6f lon %.6f alt %.0f ft, pitch %.1f bank %.1f, up %.1f ft/s",
        position.dZ * DEGREES, position.dX * DEGREES, position.dY, m_SurfaceInfo.m_fElevation,
        -orientation.dX * DEGREES, -orientation.dZ * DEGREES, orientation.dY * DEGREES,
        velocity.dZ, velocity.dX, velocity.dY, GetIndicatedAirspeed() * 0.592484, GetGForce(),
        m_controls.elevator, m_controls.aileron, m_controls.rudder, m_controls.spoiler, GetCableTension(), dDeltaT,
        updates, m_sentPosition.dZ * DEGREES, m_sentPosition.dX * DEGREES, m_sentPosition.dY,
        -m_sentOrientation.dX * DEGREES, -m_sentOrientation.dZ * DEGREES, m_sentVelocity.dY);
}

// ISimObjectV440::OnModeChange
//Called when a mode has changed, with the new mode bitfield
void WinchableGlider::OnModeChange(int bfMode){
    if (IsExternallyPositioned(bfMode)) {
        m_bResyncNeeded = true;
        ReportInterruptedLaunch(DescribeMode(bfMode).c_str());
        CancelLaunch();
    }
}

// ISimObjectV440::OnPositionInit
//Called upon change in non-real time object positions   (e.g. UI, slew)
void WinchableGlider::OnPositionInit() { 
    // Moved by something other than the crash itself, so the scenario doesn't need resetting.
    if (m_bBroken && !(m_pBaseObject->GetMode() & SIMOBJECT_MODE_CRASH)) {
        WinchRemote::instance().cancelReset();
    }
    if (m_pBaseObject->IsUser()) {
        FlightLog::instance().write("Moved by P3D or another program, mode %s", DescribeMode(m_pBaseObject->GetMode()).c_str());
    }
    ReportInterruptedLaunch("glider moved by P3D or another program");
    SyncStateFromBase();
}

// True if the mode flags mean that P3D, not the flight model, is in control of the position.
// That includes a crash, as the scenario reset puts the glider somewhere else afterwards.
// Pause is deliberately excluded: the glider doesn't move so the flight model's state is still good.
// So is freezing the altitude on its own: see FollowAltitude.
bool WinchableGlider::IsExternallyPositioned(int bfMode) {
    return (bfMode & (SIMOBJECT_MODE_SLEW | SIMOBJECT_MODE_CRASH | SIMOBJECT_MODE_FREEZE_POSITION | SIMOBJECT_MODE_FREEZE_ATTITUDE
        | SIMOBJECT_MODE_FREEZE_LATLON)) != 0;
}

// Another program can freeze just the altitude so that it can set the height itself, probably to add
// the lift from thermals. The flight model still flies the glider, but at the height P3D has.
// Needs m_SurfaceInfo to be up to date.
void WinchableGlider::FollowAltitude()
{
    DXYZ position, orientation, velocity, rotation;
    if (FAILED(m_pBaseObject->GetPosition(position, orientation, velocity, rotation)))
    {
        return;
    }

    // On the ground the undercarriage sets the height.
    const double resting = m_SurfaceInfo.m_fElevation + m_flightModel.zOffset() * METRES_TO_FEET;
    if (position.dY <= resting)
    {
        return;
    }

    StateVector<NumberT>& state = m_flightModel.get_state();
    const V3d<NumberT> current = state.position();
    state.set_position(current[0], current[1], (NumberT)(-position.dY * FEET_TO_METRES));
}

// Set the flight model's state from P3D's position, attitude and velocity.
void WinchableGlider::SyncStateFromBase() {

    // The winch's position is relative to the old starting point, so can't be used after this.
    CancelLaunch();

    DXYZ vdPos; // lon, alt, lat
    DXYZ vdOrient; // pitch, heading, bank
    DXYZ vdVel; // feet/sec, world axes
    DXYZ vdRotVel; // radians/sec

    if (FAILED(m_pBaseObject->GetPosition(vdPos, vdOrient, vdVel, vdRotVel))) {
        return;
    }

    m_startLat = vdPos.dZ;
    m_startLon = vdPos.dX;
    m_bResyncNeeded = false;
    m_bBroken = false; // it's been moved, so start again
    m_feltForce = V3d<NumberT>(0, 0, -GRAVITY);
    m_limits.restart();

    // Use P3D's altitude as is, but don't let the main wheel start below ground.
    NumberT posZ = -vdPos.dY * FEET_TO_METRES;
    if (SUCCEEDED(m_pBaseObject->GetSurfaceInformation(m_SurfaceInfo, NULL))) {
        NumberT restingZ = -m_SurfaceInfo.m_fElevation * FEET_TO_METRES - m_flightModel.zOffset();
        if (posZ > restingZ) { // NED so greater is lower
            posZ = restingZ;
        }
    }

    StateVector<NumberT>& state = m_flightModel.get_state();
    auto orientation = Quaternion<NumberT>::from_euler_angles(-vdOrient.dZ, -vdOrient.dX, vdOrient.dY); // negate bank & pitch: P3D LH→NED RH 
    state.set_orientation(orientation);
    state.set_position(0.0f, 0.0f, posZ);

    // P3D world (East,Up,North) to NED, then into body axes for the flight model.
    V3d<NumberT> velocityNED(vdVel.dZ * FEET_TO_METRES, vdVel.dX * FEET_TO_METRES, -vdVel.dY * FEET_TO_METRES);
    state.set_velocity(orientation.rotate_vector_inverse(velocityNED));
    state.set_angular_velocity(-vdRotVel.dZ, -vdRotVel.dX, vdRotVel.dY); // pseudovector: signs flip vs polar
}

// ISimObjectV440:::OnSpeedInit
//(Feet per Second) Called upon change in speed   (e.g. UI)
void WinchableGlider::OnSpeedInit(float fSpeed){

    StateVector<NumberT>& state = m_flightModel.get_state();
    auto velocity = state.velocity();
    velocity[0] = fSpeed * FEET_TO_METRES;
    state.set_velocity(velocity); 

}


// ISimObjectV440::QueryBaseObject
// Accessor to get the base object (or more specifically a given interface of the base object) from the ISimObject.
HRESULT WinchableGlider::QueryBaseObject(__in REFIID riid, void** ppv){
    HRESULT hr = E_NOINTERFACE;

    if (!ppv)
    {
        goto Error;
    }

    *ppv = NULL;

    hr = m_pBaseObject->QueryInterface(riid, (void**)ppv);

Error:

    return hr;
}

// ISimObjectV440::GetMainSimRate
// Provide the main rate (Hz).  Typically the world position update rate.
HRESULT WinchableGlider::GetMainSimRate(__out float& fSimRate) const {
    fSimRate = SIM_RATE;

    return S_OK;
}

/** Provide the minimum and maximum main simulation rate (Hz).  Typically the world position update rate. */
HRESULT WinchableGlider::GetMainMinMaxSimRates(__out float& fMinSimRate, __out float& fMaxSimRate) const {
    fMinSimRate = SIM_RATE * 0.5; // These are arbitrary
    fMaxSimRate = SIM_RATE * 2;
    return S_OK;
}

/** Sets minimum and maximum main simulation rate (Hz).  Typically the world position update rate.
* This is typically called if there is a desire to synchronize the rates of two or more objects.  For example an aircraft and an aircraft carrier, or to prevent perceived jitter
* when viewing an object from a camera attached to another object.
* Note: It is the responsibility of the ISimObject developer to determine if the rates are appropriate for the implementation, and subsequently call IBaseObject::RegisterSimulation() (again)
* with the new rates with the relevant ISimulations. */
HRESULT WinchableGlider::SetMainMinMaxSimRates(__in  float  fMinSimRate, __in  float  fMaxSimRate) {
    return S_OK;
}

// IAircraftServiceV01::GetIndicatedAirspeed
float WinchableGlider::GetIndicatedAirspeed() const  { 
    return float(m_flightModel.getIndicatedAirspeed() * METRES_TO_FEET);
};  


// IAvatarAttachServiceV01
BOOL WinchableGlider::CanAvatarAttach() const  { 
    return m_flightModel.is_on_ground() && m_flightModel.getTotalVelocity() < 1.0;
}

BOOL WinchableGlider::CanAvatarDetach() const {
    return m_flightModel.is_on_ground() && m_flightModel.getTotalVelocity() < 1.0;
}


// Property accessors for register properties
//Flight Controls
STDMETHODIMP WinchableGlider::SetElevator(__in ISimObject& Sim, __in double dProperty, __in int iIndex)
{
    static_cast<WinchableGlider&>(Sim).SetElevator((float)(dProperty));
    return S_OK;
}

STDMETHODIMP WinchableGlider::SetAilerons(__in ISimObject& Sim, __in double dProperty, __in int iIndex)
{
    static_cast<WinchableGlider&>(Sim).SetAilerons((float)(dProperty));
    return S_OK;
}

STDMETHODIMP WinchableGlider::SetRudder(__in ISimObject& Sim, __in double dProperty, __in int iIndex)
{
    static_cast<WinchableGlider&>(Sim).SetRudder((float)(dProperty));
    return S_OK;
}

STDMETHODIMP WinchableGlider::SetSpoilers(__in ISimObject& Sim, __in double dProperty, __in int iIndex)
{
    // The lever axis arrives as -1 (forward, closed) to +1 (back, fully open).
    static_cast<WinchableGlider&>(Sim).SetSpoilers((float)((dProperty + 1.0) * 0.5));
    return S_OK;
}

// The wheel brake comes on over the last part of the airbrake lever's travel, from nothing at
// this position to fully on with the lever fully back.
static const float WHEEL_BRAKE_START = 0.9f;

// The lever and the button both work the one brake, so use whichever asks for more.
void WinchableGlider::UpdateWheelBrake()
{
    const float lever = (m_controls.spoiler - WHEEL_BRAKE_START) / (1.0f - WHEEL_BRAKE_START);
    m_controls.brake = m_wheelBrakeButton ? 1.0f : max(min(lever, 1.0f), 0.0f);
}

// Button pressed. P3D sends press and release as separate events.
STDMETHODIMP WinchableGlider::WheelBrakeOn(__in ISimObject& Sim, __in double dProperty, __in int iIndex)
{
    static_cast<WinchableGlider&>(Sim).SetWheelBrakeButton(true);
    return S_OK;
}

// Button released.
STDMETHODIMP WinchableGlider::WheelBrakeOff(__in ISimObject& Sim, __in double dProperty, __in int iIndex)
{
    static_cast<WinchableGlider&>(Sim).SetWheelBrakeButton(false);
    return S_OK;
}

// Drop the cable and stop any launch, e.g. because P3D is moving the glider.
void WinchableGlider::CancelLaunch()
{
    m_launchArmed = false;
    if (m_launcher.isLaunching())
    {
        m_launcher.release();
        ResetWinchPower();
    }
}

// Undo any change the instructor made, ready for the next launch.
void WinchableGlider::ResetWinchPower()
{
    m_launcher.setPower(LaunchController::DEFAULT_POWER);
}

bool WinchableGlider::IsReadyToLaunch() const
{
    return !m_bBroken && m_flightModel.is_on_ground() && m_flightModel.getTotalVelocity() < 1.0; // m/s
}

// As above, and nothing else is going on.
bool WinchableGlider::CanLaunch() const
{
    return IsReadyToLaunch() && !m_launcher.isLaunching() && !IsExternallyPositioned(m_pBaseObject->GetMode())
        && !(m_pBaseObject->GetMode() & SIMOBJECT_MODE_FREEZE_ALTITUDE); // left on, it might never climb
}

// Put the cable on and start a launch, if parked.
bool WinchableGlider::StartLaunch()
{
    m_launchArmed = false;
    if (!CanLaunch())
    {
        return false;
    }
    m_launchTime = 0;
    m_launcher.launch(0);
    m_limits.clear_record(); // new flight
    return true;
}

// Commands from P3DControl. The other end checks most of them so that it can tell the instructor
// why one can't be done, but its information is slightly old so everything is checked here too.
void WinchableGlider::HandleRemoteCommands()
{
    WinchRemote::Request request;
    while (WinchRemote::instance().take(request))
    {
        switch (request.command)
        {
        case WinchProtocol::Command::LAUNCH:
            StartLaunch();
            break;
        case WinchProtocol::Command::RELEASE:
            CancelLaunch();
            break;
        case WinchProtocol::Command::SET_POWER:
            m_launcher.setPower(request.data / 100.0);
            break;
        case WinchProtocol::Command::FADE:
            if (request.data > 0)
            {
                m_launcher.startPowerFade(m_launchTime, request.data);
            }
            else
            {
                FadeWinchPower();
            }
            break;
        case WinchProtocol::Command::WING_DROP_LEFT:
            DropWing(false);
            break;
        case WinchProtocol::Command::WING_DROP_RIGHT:
            DropWing(true);
            break;
        }
    }
}

void WinchableGlider::PublishRemoteStatus()
{
    WinchProtocol::Status status{};
    status.available = 1;
    status.stage = static_cast<int32_t>(m_launcher.getStage());
    status.ready = CanLaunch() ? 1 : 0;
    status.power = m_launcher.getPower();
    status.throttle = GetWinchPower();
    status.tension = GetCableTension();
    WinchRemote::instance().publish(status);
    m_remoteControlled = true;
}

// The one cable release does two jobs, as on P3DWinch: pulling it during a launch drops the cable,
// and pulling it then letting go when parked puts the cable on and starts a launch.
// The glider must be parked when it's pulled, so letting go after abandoning a launch
// doesn't start another.
void WinchableGlider::SetCableRelease(bool bPulled)
{
    const bool wasPulled = m_controls.release > 0.5f;
    if (bPulled == wasPulled) // e.g. key repeat
    {
        return;
    }
    m_controls.release = bPulled ? 1.0f : 0.0f;

    if (bPulled)
    {
        if (m_launcher.isLaunching())
        {
            CancelLaunch();
        }
        else
        {
            m_launchArmed = IsReadyToLaunch();
        }
    }
    else
    {
        if (m_launchArmed)
        {
            StartLaunch();
        }
    }
}

// Cable release pulled. P3D sends press and release as separate events.
STDMETHODIMP WinchableGlider::CableReleasePull(__in ISimObject& Sim, __in double dProperty, __in int iIndex)
{
    static_cast<WinchableGlider&>(Sim).SetCableRelease(true);
    return S_OK;
}

// Cable release let go.
STDMETHODIMP WinchableGlider::CableReleaseClose(__in ISimObject& Sim, __in double dProperty, __in int iIndex)
{
    static_cast<WinchableGlider&>(Sim).SetCableRelease(false);
    return S_OK;
}

// Works before or during a launch. Power goes back to normal when the launch ends.
static const double WINCH_POWER_STEP = 0.1;

STDMETHODIMP WinchableGlider::WinchPowerUp(__in ISimObject& Sim, __in double dProperty, __in int iIndex)
{
    static_cast<WinchableGlider&>(Sim).AdjustWinchPower(WINCH_POWER_STEP);
    return S_OK;
}

STDMETHODIMP WinchableGlider::WinchPowerDown(__in ISimObject& Sim, __in double dProperty, __in int iIndex)
{
    static_cast<WinchableGlider&>(Sim).AdjustWinchPower(-WINCH_POWER_STEP);
    return S_OK;
}

// Fades the winch power to nothing, as if it had failed. Ignored unless the winch is pulling.
STDMETHODIMP WinchableGlider::WinchPowerFade(__in ISimObject& Sim, __in double dProperty, __in int iIndex)
{
    static_cast<WinchableGlider&>(Sim).FadeWinchPower();
    return S_OK;
}

// Pushes a wing down until the cable comes off. Ignored unless launching.
STDMETHODIMP WinchableGlider::WingDropLeft(__in ISimObject& Sim, __in double dProperty, __in int iIndex)
{
    static_cast<WinchableGlider&>(Sim).DropWing(false);
    return S_OK;
}

STDMETHODIMP WinchableGlider::WingDropRight(__in ISimObject& Sim, __in double dProperty, __in int iIndex)
{
    static_cast<WinchableGlider&>(Sim).DropWing(true);
    return S_OK;
}

STDMETHODIMP WinchableGlider::GetPctElevator(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex)
{
    dProperty = static_cast<const WinchableGlider&>(Sim).GetPctElevator();
    return S_OK;
}

STDMETHODIMP WinchableGlider::GetPctAilerons(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex)
{
    dProperty = static_cast<const WinchableGlider&>(Sim).GetPctAilerons();
    return S_OK;
}

STDMETHODIMP WinchableGlider::GetPctRudder(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex)
{
    dProperty = static_cast<const WinchableGlider&>(Sim).GetPctRudder();
    return S_OK;
}

STDMETHODIMP WinchableGlider::GetPctSpoilers(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex)
{
    dProperty = static_cast<const WinchableGlider&>(Sim).GetPctSpoilers();
    return S_OK;
}

STDMETHODIMP WinchableGlider::GetPctWheelBrake(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex)
{
    dProperty = static_cast<const WinchableGlider&>(Sim).GetPctWheelBrake();
    return S_OK;
}

// Number from LaunchController::Stage: 0 when not launching.
STDMETHODIMP WinchableGlider::GetLaunchStage(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex)
{
    dProperty = static_cast<const WinchableGlider&>(Sim).GetLaunchStage();
    return S_OK;
}

// Newtons.
STDMETHODIMP WinchableGlider::GetCableTension(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex)
{
    dProperty = static_cast<const WinchableGlider&>(Sim).GetCableTension();
    return S_OK;
}

STDMETHODIMP WinchableGlider::GetWinchPower(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex)
{
    dProperty = static_cast<const WinchableGlider&>(Sim).GetWinchPower();
    return S_OK;
}

// The ASK21 model's surface animations are centred at 50% and use their full travel over
// -50%..+50%, so full control input has to be reported as 0.5 for the surfaces to move in
// proportion to the stick.
static const double SURFACE_ANIMATION_SCALE = 0.5;

// Positive is trailing edge up (stick back).
STDMETHODIMP WinchableGlider::GetElevatorDeflection(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex)
{
    dProperty = static_cast<const WinchableGlider&>(Sim).GetPctElevator() * SURFACE_ANIMATION_SCALE;
    return S_OK;
}

// Used for both ailerons: positive is stick right, i.e. left aileron down and right aileron up.
STDMETHODIMP WinchableGlider::GetAileronDeflection(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex)
{
    dProperty = static_cast<const WinchableGlider&>(Sim).GetPctAilerons() * SURFACE_ANIMATION_SCALE;
    return S_OK;
}

// Positive is trailing edge right (right rudder).
STDMETHODIMP WinchableGlider::GetRudderDeflection(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex)
{
    dProperty = static_cast<const WinchableGlider&>(Sim).GetPctRudder() * SURFACE_ANIMATION_SCALE;
    return S_OK;
}

// Smooth the forces that the instruments feel, as the damping in real ones does. Otherwise
// they'd shake with every bump of the ground run.
static const double INSTRUMENT_LAG = 0.2; // s

void WinchableGlider::UpdateFeltForce(double dDeltaT)
{
    const double blend = 1.0 - exp(-dDeltaT / INSTRUMENT_LAG);
    const V3d<NumberT>& force = m_flightModel.get_specific_force();
    for (int i = 0; i < 3; ++i)
    {
        m_feltForce[i] += (force[i] - m_feltForce[i]) * blend;
    }
}

double WinchableGlider::GetTrueAirspeed() const
{
    const V3d<NumberT> air = m_flightModel.get_air_velocity();
    return sqrt(air[0] * air[0] + air[1] * air[1] + air[2] * air[2]) * METRES_TO_FEET;
}

// There's no altimeter knob, so it's always set to the actual sea level pressure (QNH). That
// matches P3D's INDICATED ALTITUDE for this aircraft, which is its true altitude.
double WinchableGlider::GetKohlsman() const
{
    static const double PSF_TO_MB = 0.4788026;
    return m_WeatherInfo.m_fSeaLevelPressure * PSF_TO_MB;
}

double WinchableGlider::GetHeadingRate() const
{
    const auto rpy = m_flightModel.get_state().orientation().to_euler();
    const auto rates = m_flightModel.get_state().angular_velocity();
    const double cosPitch = max(cos(rpy[1]), 0.1); // heading is meaningless when pointing straight up or down
    return (rates[1] * sin(rpy[0]) + rates[2] * cos(rpy[0])) / cosPitch;
}

// Ball angle that reads as full scale. The K21 panel then shows the ball at its true angle.
static const double SLIP_BALL_FULL_SCALE = 0.5; // rad

// The ball hangs in line with the force the pilot feels.
double WinchableGlider::GetSlipBall() const
{
    const double angle = atan2(-m_feltForce[1], max(-m_feltForce[2], 0.1 * GRAVITY)); // limited for when there's no weight on it
    return max(min(angle / SLIP_BALL_FULL_SCALE, 1.0), -1.0);
}

double WinchableGlider::GetGForce() const
{
    return -m_feltForce[2] / GRAVITY;
}

// Total energy vario: rate of gain of height plus speed energy, so it shows lift and sink but not the
// effect of pulling up or pushing over. That's the vertical wind plus the work done by the
// forces other than gravity.
double WinchableGlider::GetVarioRate() const
{
    const V3d<NumberT> air = m_flightModel.get_air_velocity();
    const double work = (m_feltForce[0] * air[0] + m_feltForce[1] * air[1] + m_feltForce[2] * air[2]) / GRAVITY;
    return (work - m_flightModel.get_wind()[2]) * METRES_TO_FEET;
}

// The string lies along the airflow, so it blows to the left when slipping to the right, or when
// there's a crosswind from the right on the ground. The slip ball shows neither directly: it only
// feels forces. The air speeds up sideways as it goes round the fuselage, so the string swings further
// than the sideslip angle: by CROSSFLOW times for small angles, but the same when side on. It stays
// straight when there's too little air, from any direction, to move it.
// It's well ahead of the CG, so yawing to the right swings it into air from the right.
double WinchableGlider::GetYawString() const
{
    static const double LIMP_SPEED = 1.0;   // m/s, about 2 knots
    static const double FLYING_SPEED = 2.0; // m/s, about 4 knots
    static const double CROSSFLOW = 3.0;    // an estimate, not measured
    static const double AHEAD_OF_CG = 1.7;  // m, estimated: on the canopy, just in front of the pilot's eye
    const V3d<NumberT> air = m_flightModel.get_air_velocity();
    const double sideways = air[1] + AHEAD_OF_CG * m_flightModel.get_state().angular_velocity()[2];
    const double speed = sqrt(air[0] * air[0] + sideways * sideways);
    const double lift = max(min((speed - LIMP_SPEED) / (FLYING_SPEED - LIMP_SPEED), 1.0), 0.0);
    return lift > 0 ? -atan2(CROSSFLOW * sideways, air[0]) * lift : 0.0;
}

STDMETHODIMP WinchableGlider::GetAirspeedIndicated(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex)
{
    dProperty = static_cast<const WinchableGlider&>(Sim).GetIndicatedAirspeed();
    return S_OK;
}

STDMETHODIMP WinchableGlider::GetAirspeedTrue(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex)
{
    dProperty = static_cast<const WinchableGlider&>(Sim).GetTrueAirspeed();
    return S_OK;
}

STDMETHODIMP WinchableGlider::GetKohlsman(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex)
{
    dProperty = static_cast<const WinchableGlider&>(Sim).GetKohlsman();
    return S_OK;
}

STDMETHODIMP WinchableGlider::GetAttitudePitch(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex)
{
    dProperty = static_cast<const WinchableGlider&>(Sim).GetAttitudePitch();
    return S_OK;
}

STDMETHODIMP WinchableGlider::GetAttitudeBank(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex)
{
    dProperty = static_cast<const WinchableGlider&>(Sim).GetAttitudeBank();
    return S_OK;
}

STDMETHODIMP WinchableGlider::GetHeadingRate(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex)
{
    dProperty = static_cast<const WinchableGlider&>(Sim).GetHeadingRate();
    return S_OK;
}

STDMETHODIMP WinchableGlider::GetTurnRate(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex)
{
    dProperty = static_cast<const WinchableGlider&>(Sim).GetTurnRate();
    return S_OK;
}

STDMETHODIMP WinchableGlider::GetSlipBall(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex)
{
    dProperty = static_cast<const WinchableGlider&>(Sim).GetSlipBall();
    return S_OK;
}

STDMETHODIMP WinchableGlider::GetGForce(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex)
{
    dProperty = static_cast<const WinchableGlider&>(Sim).GetGForce();
    return S_OK;
}

STDMETHODIMP WinchableGlider::GetVarioRate(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex)
{
    dProperty = static_cast<const WinchableGlider&>(Sim).GetVarioRate();
    return S_OK;
}

STDMETHODIMP WinchableGlider::GetYawString(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex)
{
    dProperty = static_cast<const WinchableGlider&>(Sim).GetYawString();
    return S_OK;
}

// For the switches of instruments that are always on.
STDMETHODIMP WinchableGlider::GetInstrumentOn(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex)
{
    dProperty = 1.0;
    return S_OK;
}

// P3D's "Detect crashes and damage" setting.
bool WinchableGlider::IsCrashDetectionOn()
{
    CComPtr<IPdkV01> spPdk;
    CComPtr<ISimObjectManagerV400> spManager;
    return SUCCEEDED(GetPdk(IID_IPdkV01, (void**)&spPdk))
        && SUCCEEDED(spPdk->QueryService(SID_SimObjectManager, IID_ISimObjectManagerV400, (void**)&spManager))
        && spManager->IsCrashDetectionOn();
}

// Speed towards the ground, m/s. On a hillside that's towards the slope, not just downwards.
double WinchableGlider::GetClosingSpeed() const
{
    static const double HILLSIDE = 0.985; // cosine of 10 degrees

    const auto& state = m_flightModel.get_state();
    const V3d<NumberT> velocity = state.orientation().rotate_vector(state.velocity()); // NED
    const FXYZ& normal = m_SurfaceInfo.m_vNormal; // East, Up, North
    if (normal.fY > 0.1 && normal.fY < HILLSIDE)
    {
        return -(velocity[0] * normal.fZ + velocity[1] * normal.fX - velocity[2] * normal.fY);
    }
    return velocity[2];
}

// How long to leave a crashed glider before resetting the scenario, in seconds.
static const float CRASH_WAIT = 5.0f;

static const char* DescribeCrash(LimitMonitor::Crash cause)
{
    switch (cause)
    {
    case LimitMonitor::Crash::OVERSPEED:    return "too fast";
    case LimitMonitor::Crash::OVERSTRESS:   return "too much G";
    case LimitMonitor::Crash::HARD_LANDING: return "landed too hard";
    case LimitMonitor::Crash::WINGTIP:      return "wingtip hit the ground";
    case LimitMonitor::Crash::FUSELAGE:     return "hit the ground";
    default:                                return "broken";
    }
}

// Stop the glider where it is and tell P3D that it has crashed. P3D then shows its crash message,
// but was found to stay like that, so the scenario is reset from here.
void WinchableGlider::Break(LimitMonitor::Crash cause, double dDeltaT)
{
    CancelLaunch();
    m_bBroken = true;
    if (m_pBaseObject->IsUser())
    {
        FlightLog::instance().write("Crashed: %s, airspeed %.0f km/h, %.1f G, touchdown %.1f m/s", DescribeCrash(cause),
            m_flightModel.getIndicatedAirspeed() * 3.6, GetGForce(), m_limits.touchdown_speed());
        WinchRemote::instance().showText(std::string("Crashed: ") + DescribeCrash(cause), CRASH_WAIT);
        WinchRemote::instance().scheduleReset(CRASH_WAIT);
    }
    m_pBaseObject->SetCrashMode(dDeltaT);
}

// See whether the glider has gone past its limits, and crash it if it would have broken.
void WinchableGlider::CheckLimits(double dDeltaT)
{
    const Simulation::GroundTouch touch = m_flightModel.get_ground_touch();
    const auto& state = m_flightModel.get_state();

    LimitMonitor::Sample sample;
    sample.airspeed = m_flightModel.getIndicatedAirspeed();
    sample.ground_speed = m_flightModel.getTotalVelocity();
    sample.altitude = state.Altitude();
    sample.g = GetGForce();
    sample.airbrakes = m_controls.spoiler;
    sample.on_winch = m_flightModel.is_winch_engaged();
    sample.closing_speed = GetClosingSpeed();
    sample.bank = state.orientation().to_euler()[0];
    sample.wheel_down = touch.wheel;
    sample.wingtip_down = touch.wingtip;
    sample.fuselage_down = touch.fuselage;

    const LimitMonitor::Crash cause = m_limits.update(dDeltaT, sample);
    if (cause == LimitMonitor::Crash::NONE)
    {
        return;
    }

    const bool detect = IsCrashDetectionOn();
    wchar_t text[160];
    swprintf_s(text, L"ASK21_Winch: broken, cause %d at %.0f km/h, %.1f G, touchdown %.1f m/s%s\n",
        static_cast<int>(cause), sample.airspeed * 3.6, sample.g, m_limits.touchdown_speed(),
        detect ? L"" : L". Ignored as crash detection is off");
    OutputDebugStringW(text);

    if (detect)
    {
        Break(cause, dDeltaT);
    }
}

// True only while over the speed limit.
STDMETHODIMP WinchableGlider::GetOverspeed(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex)
{
    dProperty = static_cast<const WinchableGlider&>(Sim).GetLimits().overspeed() ? 1.0 : 0.0;
    return S_OK;
}

STDMETHODIMP WinchableGlider::GetMaxGForce(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex)
{
    dProperty = static_cast<const WinchableGlider&>(Sim).GetLimits().highest_g();
    return S_OK;
}

STDMETHODIMP WinchableGlider::GetMinGForce(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex)
{
    dProperty = static_cast<const WinchableGlider&>(Sim).GetLimits().lowest_g();
    return S_OK;
}

// Bit flags from LimitMonitor::Exceeded.
STDMETHODIMP WinchableGlider::GetLimitsExceeded(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex)
{
    dProperty = static_cast<const WinchableGlider&>(Sim).GetLimits().exceeded();
    return S_OK;
}

// Number from LimitMonitor::Crash: 0 for none.
STDMETHODIMP WinchableGlider::GetCrashCause(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex)
{
    dProperty = static_cast<int>(static_cast<const WinchableGlider&>(Sim).GetLimits().crash());
    return S_OK;
}

// Sink rate at the last touchdown, m/s.
STDMETHODIMP WinchableGlider::GetTouchdownRate(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex)
{
    dProperty = static_cast<const WinchableGlider&>(Sim).GetLimits().touchdown_speed();
    return S_OK;
}

STDMETHODIMP WinchableGlider::GetAlpha(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex)
{
    dProperty = static_cast<const WinchableGlider&>(Sim).GetAlpha();
    return S_OK;
}

STDMETHODIMP WinchableGlider::GetBeta(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex)
{
    dProperty = static_cast<const WinchableGlider&>(Sim).GetBeta();
    return S_OK;
}

STDMETHODIMP WinchableGlider::GetTotalVelocity(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex)
{
    dProperty = static_cast<const WinchableGlider&>(Sim).GetTotalVelocity();
    return S_OK;
}

STDMETHODIMP WinchableGlider::IsOnGround(__in const ISimObject& Sim, __out double& dProperty, __in int iIndex)
{
    dProperty = static_cast<const WinchableGlider&>(Sim).IsOnGround();
    return S_OK;
}




// Service for requesting general data not associated with any specific object in the application.
void WinchableGlider::GetGlobalData()
{
    CComPtr<IPdkV01> spPdk;
    CComPtr<IGlobalDataV400> spGlobalData;
    if (SUCCEEDED(GetPdk(IID_IPdkV01, (void**)&spPdk)))
    {
        if (SUCCEEDED(spPdk->QueryService(SID_GlobalData, IID_IGlobalDataV400, (void**)&spGlobalData)))
        {
            double dTimeSec, dTimeMinutes, dTimeHours, dTimeDays;
            int eSeconds, eMinutes, eHours, eDays;

            if (SUCCEEDED(spGlobalData->GetUnitCode(TEXT("seconds"), eSeconds))) { spGlobalData->GetAbsoluteTime(dTimeSec, eSeconds); }
            if (SUCCEEDED(spGlobalData->GetUnitCode(TEXT("minutes"), eMinutes))) { spGlobalData->GetAbsoluteTime(dTimeMinutes, eMinutes); }
            if (SUCCEEDED(spGlobalData->GetUnitCode(TEXT("hours"), eHours))) { spGlobalData->GetAbsoluteTime(dTimeHours, eHours); }
            if (SUCCEEDED(spGlobalData->GetUnitCode(TEXT("days"), eDays))) { spGlobalData->GetAbsoluteTime(dTimeDays, eDays); }

            UINT uLocalYear, uLocalMonth, uLocalDayOfMonth, uLocalDayofYear;
            double dLocalHours;
            spGlobalData->GetTime(dLocalHours, eHours, TIMEREF_LOCAL);
            spGlobalData->GetYear(uLocalYear, TIMEREF_LOCAL);
            spGlobalData->GetMonthOfTheYear(uLocalMonth, TIMEREF_LOCAL);
            spGlobalData->GetDayOfTheMonth(uLocalDayOfMonth, TIMEREF_LOCAL);
            spGlobalData->GetDayOfTheYear(uLocalDayofYear, TIMEREF_LOCAL);

            UINT uZuluYear, uZuluMonth, uZuluDayOfMonth, uZuluDayofYear;
            double dZuluHours;
            spGlobalData->GetTime(dZuluHours, eHours, TIMEREF_ZULU);
            spGlobalData->GetYear(uZuluYear, TIMEREF_ZULU);
            spGlobalData->GetMonthOfTheYear(uZuluMonth, TIMEREF_ZULU);
            spGlobalData->GetDayOfTheMonth(uZuluDayOfMonth, TIMEREF_ZULU);
            spGlobalData->GetDayOfTheYear(uZuluDayofYear, TIMEREF_ZULU);

            double dTimeZoneOfs;
            spGlobalData->GetTimeZoneOffset(dTimeZoneOfs, eHours);

            TIMEOFDAY eTOD = spGlobalData->GetGeneralTimeOfDay();

            BOOL bPaused = spGlobalData->IsPaused();

            float fSimSpeed = spGlobalData->GetSimRate();
        }
    }
}

HRESULT WinchableGlider::Update(double dDeltaT) {
    const int mode = m_pBaseObject->GetMode();
    if (m_bBroken && (mode & SIMOBJECT_MODE_SLEW)) // the instructor is moving it somewhere better
    {
        WinchRemote::instance().cancelReset();
        m_bBroken = false;
    }
    if (IsExternallyPositioned(mode))
    {
        m_bResyncNeeded = true;
        ReportInterruptedLaunch(DescribeMode(mode).c_str());
        CancelLaunch();
    }

    const bool isUser = m_pBaseObject->IsUser() != FALSE;
    if (isUser)
    {
        LogProgress(mode, dDeltaT);
        HandleRemoteCommands();
    }

    if (IsNormalMode() && !m_bBroken)
    {
        static const float MAX_VELOCITY = 5000.0f; // ft/s
        static const float MAX_ROTATION_VELOCITY = 14.0f;   // Rad/s

        // Slew etc. has just ended: carry on from where P3D left the glider.
        if (m_bResyncNeeded)
        {
            SyncStateFromBase();
        }

        GetGlobalData();

        //Update surface and weather info
        LogResult("give the ground height", m_pBaseObject->GetSurfaceInformation(m_SurfaceInfo, NULL), m_surfaceResult);
        LogResult("give the weather", m_pBaseObject->GetWeatherInformation(m_WeatherInfo), m_weatherResult);

        const bool altitudeFrozen = (mode & SIMOBJECT_MODE_FREEZE_ALTITUDE) != 0;
        if (altitudeFrozen)
        {
            FollowAltitude();
        }

        FXYZ windVector = m_WeatherInfo.m_vWind; // in feet per second

        World world;  // update world from sim
        world.set_wind_vector(windVector.fZ * FEET_TO_METRES, windVector.fX * FEET_TO_METRES, -windVector.fY * FEET_TO_METRES); // convert from P3D world (East,Up,North) to NED (North,East,Down)
        world.set_ground_height(-m_SurfaceInfo.m_fElevation * FEET_TO_METRES); // convert altitude (positive up) to NED Z (positive down)


        //NumberT dt = data.time - lastSimTime;
        //lastSimTime = data.time;

        // Timed by simulated time so that the launch pauses with the sim.
        if (m_launcher.isLaunching())
        {
            m_launchTime += dDeltaT;
            m_launcher.tick((float)m_launchTime);
            if (!m_launcher.isLaunching()) // cable came off by itself
            {
                ResetWinchPower();
            }
        }

        // Advance the flight model by exactly the time P3D has asked for.
        m_flightModel.advance(dDeltaT, m_controls, world);
        if (altitudeFrozen) // take out this step's climb: whatever froze the altitude adds it
        {
            FollowAltitude();
        }
        UpdateFeltForce(dDeltaT);
        LogBadValues();

        const NumberT earthPolarRadius = ms_WorldConstants.m_dPolarRadius * FEET_TO_METRES;
        const NumberT earthEquatorialRadius = ms_WorldConstants.m_dEquatorialRadius * FEET_TO_METRES;
        const float pi = 3.14159265358979f;

        double metresPerRadianLat = earthPolarRadius;   // polar circumference / 360
        double metresPerRadianLon = earthEquatorialRadius * std::cos(m_startLat);

        //Update the low-level "per simulation frame" whenever the aircraft updates
        CComPtr<ISimObjectAIV01> spAI;
        if (SUCCEEDED(m_pBaseObject->QueryService(SID_SimObjectAI, IID_ISimObjectAIV01, (void**)&spAI)))
        {
            spAI->UpdateSimulationFrame(dDeltaT);
        }

        if (ShouldSetPosition()) { // For practical purposes on single system - always

            ////World-relative state
            DXYZ vdPos; // lon, alt, lat
            DXYZ vdOrient; // pitch, heading, bank
            DXYZ vdVel; // feet/sec
            DXYZ vdRotVel; // radians/sec

            //DXYZ m_vBodyRotationVelocity;
            //DXYZ m_vBodyVelocity;

            const double metresToFeet = METRES_TO_FEET;

            auto sv = m_flightModel.get_state();

            auto pos = sv.position(); // Position in meters NED
            vdPos.dZ = m_startLat + pos[0] / metresPerRadianLat;  // North
            vdPos.dX = m_startLon + pos[1] / metresPerRadianLon;  // East
            vdPos.dY = (-pos[2]) * metresToFeet; // +pFlightModel->zOffset(); // Down

            //auto posZ = -data.altitude - pFlightModel->zOffset();

            auto orientation = sv.orientation();
            auto rpy = orientation.to_euler();  // as roll, pitch and yaw

            vdOrient.dZ = -rpy[0];	// NED right-bank positive → P3D left-bank positive
            vdOrient.dX = -rpy[1];	// NED nose-up positive → P3D nose-down positive
            vdOrient.dY = rpy[2];   // Heading same in NED

            auto v = orientation.rotate_vector(sv.velocity()); // body to world (NED)
            vdVel.dZ = v[0] * metresToFeet;
            vdVel.dX = v[1] * metresToFeet;
            vdVel.dY = -v[2] * metresToFeet;

            //auto linear_acceleration = pFlightModel->get_linear_acceleration();
            //pData->acceleration_body_z = linear_acceleration[0] * metresToFeet;
            //pData->acceleration_body_x = linear_acceleration[1] * metresToFeet;
            //pData->acceleration_body_y = -linear_acceleration[2] * metresToFeet;


            // Angular velocity/acceleration are pseudovectors: signs flip vs polar vectors
            // because P3D↔NED transform has det=-1 (LH↔RH reflection)
            auto av = sv.angular_velocity();
            vdRotVel.dZ = -av[0];
            vdRotVel.dX = -av[1];
            vdRotVel.dY = av[2];

            //auto angular_acceleration = pFlightModel->get_angular_acceleration();
            //pData->rotation_acceleration_body_z = -angular_acceleration[0];
            //pData->rotation_acceleration_body_x = -angular_acceleration[1];
            //pData->rotation_acceleration_body_y = angular_acceleration[2];

            // Set world values - need to rotate
            // We've got orientation, velocity v, and linear_acceleration.
            //auto world_velocity = orientation.rotate_vector(v);
            //pData->velocity_world_z = world_velocity[0] * metresToFeet;
            //pData->velocity_world_x = world_velocity[1] * metresToFeet;
            //pData->velocity_world_y = -world_velocity[2] * metresToFeet;

            //auto world_acceleration = orientation.rotate_vector(linear_acceleration);
            //pData->acceleration_world_z = world_acceleration[0] * metresToFeet;
            //pData->acceleration_world_x = world_acceleration[1] * metresToFeet;
            //pData->acceleration_world_y = -world_acceleration[2] * metresToFeet;

            bool bOnGround = m_flightModel.is_on_ground();

            //Update Prepar3D object
            LogResult("move the glider", m_pBaseObject->SetPosition(vdPos, vdOrient, vdVel, vdRotVel, bOnGround, dDeltaT), m_positionResult);
            m_sentPosition = vdPos;
            m_sentOrientation = vdOrient;
            m_sentVelocity = vdVel;
        }

        CheckLimits(dDeltaT);
    }

    if (isUser)
    {
        PublishRemoteStatus();
    }
    return S_OK;
}

/*
* Entry points to be called from DLL.
*/


REFGUID GetClassId() {
   return __uuidof(WinchableGlider); 
}

// Factory function to create new winchable gliders
HRESULT New(__in __notnull IBaseObjectV400* pBaseObject, __out __notnull ISimObject** ppThisSim) {
    HRESULT hr = E_FAIL;

    if (!ppThisSim)
    {
        goto Error;
    }

    *ppThisSim = new WinchableGlider(pBaseObject);
    if (*ppThisSim)
    {
        hr = S_OK;
    }


Error:
    return hr;
}

HRESULT RegisterProperties(__in __notnull ISimObjectManagerV400* pSimObjectMgr) {

    HRESULT hr = E_FAIL;

    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("Elevator"), TEXT("percent over 100"), WinchableGlider::SetElevator, EVENTTYPE_AXIS);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("Ailerons"), TEXT("percent over 100"), WinchableGlider::SetAilerons, EVENTTYPE_AXIS);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("Rudder"), TEXT("percent over 100"), WinchableGlider::SetRudder, EVENTTYPE_AXIS);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("Spoiler"), TEXT("percent over 100"), WinchableGlider::SetSpoilers, EVENTTYPE_AXIS);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("WheelBrakeOn"), TEXT("bool"), WinchableGlider::WheelBrakeOn, EVENTTYPE_NORMAL);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("WheelBrakeOff"), TEXT("bool"), WinchableGlider::WheelBrakeOff, EVENTTYPE_NORMAL);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("CableReleasePull"), TEXT("bool"), WinchableGlider::CableReleasePull, EVENTTYPE_NORMAL);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("CableReleaseClose"), TEXT("bool"), WinchableGlider::CableReleaseClose, EVENTTYPE_NORMAL);

    // Instructor controls
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("WinchPowerUp"), TEXT("bool"), WinchableGlider::WinchPowerUp, EVENTTYPE_NORMAL);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("WinchPowerDown"), TEXT("bool"), WinchableGlider::WinchPowerDown, EVENTTYPE_NORMAL);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("WinchPowerFade"), TEXT("bool"), WinchableGlider::WinchPowerFade, EVENTTYPE_NORMAL);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("WingDropLeft"), TEXT("bool"), WinchableGlider::WingDropLeft, EVENTTYPE_NORMAL);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("WingDropRight"), TEXT("bool"), WinchableGlider::WingDropRight, EVENTTYPE_NORMAL);

    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("PctElevator"), TEXT("percent over 100"), WinchableGlider::GetPctElevator);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("PctAilerons"), TEXT("percent over 100"), WinchableGlider::GetPctAilerons);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("PctRudder"), TEXT("percent over 100"), WinchableGlider::GetPctRudder);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("PctSpoiler"), TEXT("percent over 100"), WinchableGlider::GetPctSpoilers);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("PctWheelBrake"), TEXT("percent over 100"), WinchableGlider::GetPctWheelBrake);

    // Winch launch. P3D has no force unit, so the tension's name gives its units.
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("LaunchStage"), TEXT("number"), WinchableGlider::GetLaunchStage);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("CableTensionNewtons"), TEXT("number"), WinchableGlider::GetCableTension);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("WinchPower"), TEXT("percent over 100"), WinchableGlider::GetWinchPower);

    // Standard simvar names that the visual model's animations read.
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("ELEVATOR DEFLECTION PCT"), TEXT("percent over 100"), WinchableGlider::GetElevatorDeflection);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("AILERON LEFT DEFLECTION PCT"), TEXT("percent over 100"), WinchableGlider::GetAileronDeflection);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("AILERON RIGHT DEFLECTION PCT"), TEXT("percent over 100"), WinchableGlider::GetAileronDeflection);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("RUDDER DEFLECTION PCT"), TEXT("percent over 100"), WinchableGlider::GetRudderDeflection);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("SPOILERS LEFT POSITION"), TEXT("percent over 100"), WinchableGlider::GetPctSpoilers);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("SPOILERS RIGHT POSITION"), TEXT("percent over 100"), WinchableGlider::GetPctSpoilers);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("SPOILERS HANDLE POSITION"), TEXT("percent over 100"), WinchableGlider::GetPctSpoilers);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("YOKE Y POSITION"), TEXT("percent over 100"), WinchableGlider::GetPctElevator);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("YOKE X POSITION"), TEXT("percent over 100"), WinchableGlider::GetPctAilerons);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("RUDDER PEDAL POSITION"), TEXT("percent over 100"), WinchableGlider::GetPctRudder);

    // Standard simvars for instruments. Ours replace P3D's, which mostly read 0 for this kind of aircraft.
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("AIRSPEED INDICATED"), TEXT("Feet per second"), WinchableGlider::GetAirspeedIndicated);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("AIRSPEED TRUE"), TEXT("Feet per second"), WinchableGlider::GetAirspeedTrue);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("KOHLSMAN SETTING MB"), TEXT("Millibars"), WinchableGlider::GetKohlsman);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("ATTITUDE INDICATOR PITCH DEGREES"), TEXT("Radians"), WinchableGlider::GetAttitudePitch);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("ATTITUDE INDICATOR BANK DEGREES"), TEXT("Radians"), WinchableGlider::GetAttitudeBank);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("DELTA HEADING RATE"), TEXT("Radians per second"), WinchableGlider::GetHeadingRate);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("TURN INDICATOR RATE"), TEXT("Radians per second"), WinchableGlider::GetTurnRate);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("TURN INDICATOR SWITCH"), TEXT("Bool"), WinchableGlider::GetInstrumentOn);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("TURN COORDINATOR BALL"), TEXT("Position"), WinchableGlider::GetSlipBall);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("G FORCE"), TEXT("GForce"), WinchableGlider::GetGForce);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("VARIOMETER RATE"), TEXT("Feet per second"), WinchableGlider::GetVarioRate);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("VARIOMETER SWITCH"), TEXT("Bool"), WinchableGlider::GetInstrumentOn);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("YAW STRING ANGLE"), TEXT("Radians"), WinchableGlider::GetYawString);

    // Overspeed, G and crash detection
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("OVERSPEED WARNING"), TEXT("Bool"), WinchableGlider::GetOverspeed);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("MAX G FORCE"), TEXT("GForce"), WinchableGlider::GetMaxGForce);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("MIN G FORCE"), TEXT("GForce"), WinchableGlider::GetMinGForce);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("LimitsExceeded"), TEXT("number"), WinchableGlider::GetLimitsExceeded);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("CrashCause"), TEXT("number"), WinchableGlider::GetCrashCause);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("TouchdownRate"), TEXT("Meters per second"), WinchableGlider::GetTouchdownRate);

    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("Alpha"), TEXT("Radians"), WinchableGlider::GetAlpha);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("Beta"), TEXT("Radians"), WinchableGlider::GetBeta);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("TotalVelocity"), TEXT("Feet Per Second"), WinchableGlider::GetTotalVelocity);
    pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("IsOnGround"), TEXT("Bool"), WinchableGlider::IsOnGround);
    //pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("IsOverPlatform"), TEXT("Bool"), WinchableGlider::IsOverPlatform);
    //pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("SurfaceElevation"), TEXT("Feet"), WinchableGlider::GetSurfaceElevation);

    //pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("ToggleGear"), TEXT("bool"), WinchableGlider::ToggleGear, EVENTTYPE_NORMAL);
    //pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("GearLeverSet"), TEXT("percent over 100"), WinchableGlider::GearLeverSet, EVENTTYPE_AXIS);
    //pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("GearLeverSetPct"), TEXT("percent over 100"), WinchableGlider::GearLeverSet, EVENTTYPE_NORMAL);
    //pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("IncGearLever"), TEXT("percent over 100"), WinchableGlider::IncGearLever, P3D::EVENTTYPE_NORMAL);
    //pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("DecGearLever"), TEXT("percent over 100"), WinchableGlider::DecGearLever, P3D::EVENTTYPE_NORMAL);
    //pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("SetGearUp"), TEXT("bool"), WinchableGlider::SetGearUp, P3D::EVENTTYPE_NORMAL);
    //pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("SetGearDown"), TEXT("bool"), WinchableGlider::SetGearDown, P3D::EVENTTYPE_NORMAL);
    //pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("GearLever"), TEXT("percent over 100"), WinchableGlider::GetGearLever);
    //pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("PctGearExtended"), TEXT("percent over 100"), WinchableGlider::GetPctGearExtended);

    //pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("PctGearExtended"), TEXT("percent over 100"), WinchableGlider::GetPctGearExtended);

    //pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("IsPaused"), TEXT("bool"), WinchableGlider::IsPaused);
    //pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("IsDisabled"), TEXT("bool"), WinchableGlider::IsDisabled);
    //pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("IsSlewMode"), TEXT("bool"), WinchableGlider::IsSlewMode);
    //pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("IsCrashMode"), TEXT("bool"), WinchableGlider::IsCrashMode);

    ////String properties                             
    //pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("CfgDir"), WinchableGlider::GetCfgDir);
    //pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("CfgFilePath"), WinchableGlider::GetCfgFilePath);
    //pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("CfgSectionName"), WinchableGlider::GetCfgSectionName);
    //pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("MFD_Message"), WinchableGlider::SetMFD_Message);
    //pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("MFD_Message"), WinchableGlider::GetMFD_Message);

    ////Sample secondary string properties            
    //pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("Channel"), TEXT("number"), WinchableGlider::GetChannelValue);
    //pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("Channel"), TEXT("number"), WinchableGlider::SetChannelValue);

    ////Sample indexed property                       
    //pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("MFD_ButtonId"), TEXT("number"), WinchableGlider::GetMFD_ButtonId);
    //pSimObjectMgr->RegisterProperty(GetClassId(), TEXT("MFD_ButtonId"), TEXT("number"), WinchableGlider::SetMFD_ButtonId, P3D::EVENTTYPE_NORMAL);


    hr = pSimObjectMgr->GetWorldConstants(WinchableGlider::getWorldConstants());

    return S_OK;

}
