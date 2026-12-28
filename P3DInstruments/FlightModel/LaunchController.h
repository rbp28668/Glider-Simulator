#pragma once

#include "sim_types.h"
class LaunchAnnouncer;
class Simulation;

/// <summary>
/// Class to control a winch launch
/// </summary>
class LaunchController
{
public:
	// The DLL exposes these numbers as a P3D property, so don't renumber them.
	enum class Stage {
		IDLE = 0,
		SETTLE = 1,     // Settling after launch initiated
		CABLE_ON = 2,
		WINGS_LEVEL = 3,
		UP_SLACK = 4,
		GROUND_RUN = 5,
		LAUNCHING = 6
	};

	static constexpr NumberT DEFAULT_POWER = 0.8; // about right for 8-10 kts headwind.

private:

	Simulation* pSimulation;
	LaunchAnnouncer* pAnnouncer; // may be null
	bool inProgress = false;
	float startTime = 0.0f;
	float stageStartTime = 0.0f;
	NumberT startingBank = 0.0f;
	
	// target position whilst winching.  Doesn't mean that the throttle position is set to 
	// this at any given point in time but it's where it will be during the majority of the launch.
	NumberT targetThrottle = DEFAULT_POWER;

	bool powerFade = false;
	NumberT powerFadeStartTime = 0.0;
	NumberT powerFadeDuration = 0.0;
	NumberT powerFadeStartThrottle = 0.0;

	Stage stage = Stage::IDLE;

	const float SETTLE_TIME = 4.0f;    // time to settle after control passes to this.
	const float CABLE_ON_TIME = 3.0f;    // Initial verify cable on.
	const float WINGS_LEVEL_TIME = 2.0f; // Time to go to wings level (s)
	const float UP_SLACK_TIME = 5.0f;  // Time to wait whilst up-slack
	const float THROTTLE_RAMP_TIME = 5.0f;  // Time to go to full throttle
	const float WING_RELEASE_SPEED = 2.7f;  // a fast jog, time to let go...

	void levelWings(float dt);
	void holdWingsLevel();
	void endLaunch();
	NumberT fadedThrottle(NumberT time) const;

	void showText(const char* text);
	void playSound(const char* name);



public:
	// pAnnouncer can be null if there is no way of telling the pilot what is happening.
	LaunchController(LaunchAnnouncer* pAnnouncer, Simulation* pSimulation);
	bool launch(float time);
	void tick(float time);
	bool isLaunching() const { return inProgress; }
	Stage getStage() const { return stage; }
	void release();
	// Fades the winch power to nothing. Time must be from the same clock as tick().
	// Returns false if ignored because there's no power on yet or it's already fading.
	bool startPowerFade(NumberT startTime, NumberT seconds = 10.0);
	void dropWing(NumberT startTime, bool rollRight);
	NumberT adjustPower(NumberT amount);
	void setPower(NumberT amount);
};

