#pragma once
#include <stdint.h>

// How P3DControl and ASK21_Winch.dll talk to each other. Both are SimConnect clients: commands go to
// the DLL as custom client events, and the DLL publishes the state of the winch in a client data area.
// Used by both programs, so build both after changing it, and change VERSION if Status changes.
namespace WinchProtocol
{
	enum class Command : int {
		LAUNCH,          // Put the cable on and start a launch. Ignored unless parked.
		RELEASE,         // Drop the cable. Ignored unless launching.
		SET_POWER,       // Data is the power for this launch, or the next one, in percent.
		FADE,            // Fade the power to nothing. Data is the time to take in seconds, 0 for the default.
		WING_DROP_LEFT,  // Push that wing down until the cable comes off. Ignored unless launching.
		WING_DROP_RIGHT,
		COUNT
	};

	// Names in the same order as Command. SimConnect only passes an event from one client
	// to another if there's a full stop in its name.
	static const char* const EVENT_NAMES[] = {
		"CGC.WinchLaunch",
		"CGC.WinchRelease",
		"CGC.WinchSetPower",
		"CGC.WinchFade",
		"CGC.WingDropLeft",
		"CGC.WingDropRight"
	};
	static_assert(sizeof(EVENT_NAMES) / sizeof(EVENT_NAMES[0]) == (int)Command::COUNT, "One name per command");

	static const char* const STATUS_AREA = "CGC.WinchStatus";

	static const int32_t VERSION = 1;

	// Contents of the client data area. The DLL writes it about 6 times a second, even when nothing
	// has changed. P3D keeps the last values if the DLL stops, so a reader must check they're still coming.
	struct Status {
		int32_t version;    // VERSION
		int32_t available;  // 1 if the user's aircraft is the winch glider
		int32_t stage;      // LaunchController::Stage, 0 when not launching
		int32_t ready;      // 1 if parked and able to launch
		double power;       // power asked for, 0 to 1
		double throttle;    // power the winch is giving now, 0 to 1
		double tension;     // cable tension, Newtons
	};
}
