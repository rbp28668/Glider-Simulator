#pragma once

#include "..\P3DCommon\simobjectdata.h"
#include "..\P3DCommon\Folder.h"
#include "sim_types.h"
#include "P3DEvent.h"
#include "SimConnectAnnouncer.h"
#include "../FlightModel/LaunchController.h"

class Prepar3D;
class Simulation;
class StateOutput;

// Get state data from the simulator
class StateInput :public SimObjectData
{

	static DataItem dataItems[];

#pragma pack(push, 1)
	struct Data {

		// Body velocity components (m/s) - individual FLOAT32 so SimConnect converts units
		NumberT velocity_body_x;		// lateral speed (right positive)
		NumberT velocity_body_y;		// vertical speed (up positive)
		NumberT velocity_body_z;		// longitudinal speed (forward positive)
		// Body rotation velocity components (rad/s)
		NumberT rotation_velocity_body_x;	// pitch rate
		NumberT rotation_velocity_body_y;	// yaw rate
		NumberT rotation_velocity_body_z;	// roll rate
		
		NumberT pitch;//{ "PLANE PITCH DEGREES","Radians",SIMCONNECT_DATATYPE_FLOAT32 },
		NumberT bank; //{ "PLANE BANK DEGREES", "Radians",SIMCONNECT_DATATYPE_FLOAT32 },
		NumberT heading;//{ "PLANE HEADING DEGREES TRUE","Radians",SIMCONNECT_DATATYPE_FLOAT32 },
	
		NumberT latitude; // {"PLANE LATITUDE", "Radians", SIMCONNECT_DATATYPE_FLOAT32}, //	Latitude of aircraft, North is positive, South negative	Radians	Y -
		NumberT longitude; // { "PLANE LONGITUDE", "Radians", SIMCONNECT_DATATYPE_FLOAT32 }, //	Longitude of aircraft, East is positive, West negative	Radians	Y -
		NumberT altitude; // { "PLANE ALTITUDE", "Meters", SIMCONNECT_DATATYPE_FLOAT32 }, //	Altitude of aircraft	Feet	Y

		float rudder;   //{ "RUDDER POSITION", "Position", SIMCONNECT_DATATYPE_FLOAT32 }, //	Rudder input deflection[-1.0:Full Left, 1.0 : Full Right]	Position	Y -
		float elevator; //{ "ELEVATOR POSITION", "Position",SIMCONNECT_DATATYPE_FLOAT32 }, //	Elevator input deflection[-1.0:Full Down, 1.0 : Full Up]	Position	Y -
		float aileron;  //{ "AILERON POSITION", "Position",SIMCONNECT_DATATYPE_FLOAT32 }, // Aileron input left/right [-1.0: Full Left, 1.0: Full Right]
		float spoiler;  //{ "SPOILERS HANDLE POSITION", "Position",SIMCONNECT_DATATYPE_FLOAT32 }, //Spoiler handle position [0: Retracted, 1.0: Fully Extended]
		float brake;    //{ "BRAKE LEFT POSITION", "Position", SIMCONNECT_DATATYPE_FLOAT32 }, //Brake input [0: Released, 1.0: Full]
		float release;  // {"TOW RELEASE HANDLE","Position", SIMCONNECT_DATATYPE_FLOAT32},  //Position of tow release handle. 100 is fully deployed.	Percent over 100	N

		double time; // {"SIM TIME", "Seconds", SIMCONNECT_DATATYPE_FLOAT64}, //	The elapsed simulation time	Seconds

	    // World information
		NumberT windX; // { "AMBIENT WIND X", "meters per second", SIMCONNECT_DATATYPE_FLOAT32 }, //	Wind component in East / West direction.Feet per second	N -
		NumberT windY; // { "AMBIENT WIND Y", "meters per second", SIMCONNECT_DATATYPE_FLOAT32 }, //		Wind component in vertical direction.Feet per second	N -
		NumberT windZ; // { "AMBIENT WIND Z", "meters per second", SIMCONNECT_DATATYPE_FLOAT32 }, //		Wind component in North / South direction.Feet per second	N -
		NumberT ground; // { "GROUND ALTITUDE", "meters per second", SIMCONNECT_DATATYPE_FLOAT32 }, //		Altitude of surface	Meters	N	-

		int32_t onGround; //{ "SIM ON GROUND","",SIMCONNECT_DATATYPE_INT32 },
	};
#pragma pack(pop)

	Simulation* pFlightModel;
	StateOutput* pOutput;
	P3DEvent events;
	SimConnectAnnouncer announcer; // must be before launcher, which uses it
	LaunchController launcher;

	NumberT lastSimTime = 0.0f;
	bool initialised = false;
	bool engaged = false;  // set true if should be controlling the sim.
	bool winch_launch_pending = false;  // deferred until state is initialised
	bool releasePulled = false;
	bool spinKit = false;
	
	bool autoDisengage = true;
	bool early = false;
	bool reInitFromP3D = false;
	bool keepP3DModel = false;


	// Target throttle used for each launch.  The launch power may be modified
	// prior to launch but this set point isn't changed.
	NumberT targetThrottle = 0.8; // default value - about right for 8-10 kts headwind.

	// Where the aircraft was when model was engaged and resulting scale from lat/lon to metres.
	NumberT start_lat;
	NumberT start_lon;
	NumberT metresPerRadianLat;
	NumberT metresPerRadianLon;

	CriticalSection criticalSection;
	
	void engage();
	void disengage();

	void initialiseModel(const Data& data);
	void tickModel(const Data& data);
	void sendOutput();
public:

	virtual DataItem* items();

	virtual int itemCount();

	virtual void onData(void* pData, SimObject* pObject);

	StateInput(Prepar3D*, Simulation* pFlightModel);

	void setAutoDisengage(bool ad = true) {
		autoDisengage = ad;
	}

	// if true send data to P3d at start of handler
	void setEarly(bool early = false) {
		this->early = early;
	}

	void setTargetThrottle(NumberT targetThrottle) {
		this->targetThrottle = targetThrottle;
	}

	void setRootFolder(const Directory& folder) {
		announcer.setResourceFolder(folder.sub("resources"));
	}

};

