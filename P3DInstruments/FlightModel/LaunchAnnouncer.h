#pragma once

// Tells the pilot how the launch is progressing. LaunchController uses this so that it doesn't
// depend on how the program running the flight model shows text or plays sounds.
class LaunchAnnouncer
{
public:
	virtual ~LaunchAnnouncer() {}

	virtual void showText(const char* text) = 0;

	// name is the file name of the sound, without any folder or extension.
	virtual void playSound(const char* name) = 0;
};
