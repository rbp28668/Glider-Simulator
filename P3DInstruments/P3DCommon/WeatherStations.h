#pragma once
#include "WeatherStation.h"
#include <string>
#include <map>
#include <mutex>
#include <condition_variable>


class Prepar3D;

class WeatherStations
{
public:
	using StationMap = std::map<std::string, WeatherStation*>;

private:
	Prepar3D* p3d;
	WeatherStation* globalWeatherStation;
	int sequence;
	StationMap stations;

	// Requests made by observe that haven't been answered, by request ID.
	struct Observation {
		std::string metar;		// empty until the reply comes
		bool abandoned = false;	// nothing is waiting for it now
	};
	std::map<DWORD, Observation> observations;
	std::mutex observationGuard;
	std::condition_variable observationReceived;

public:
	WeatherStations(Prepar3D* p3d);
	~WeatherStations();

	WeatherStation* globalWeather() { return globalWeatherStation; }
	void update(DWORD requestId, const char* pszMetar);

	// Gets the weather at a position, waiting up to the given time for P3D to reply.
	// Returns false if it didn't. Always fails on the thread that runs Prepar3D::DispatchLoop, as
	// that has to receive the reply.
	bool observe(float lat, float lon, DWORD milliseconds, std::string& metar);

	void add(const char* szIACO);
	void add(const char* szIcao, const char* szName, float lat, float lon);
	std::string add(float lat, float lon);
	void refresh();
	WeatherStation* get(const std::string& ICAO);
	StationMap::const_iterator begin() const;
	StationMap::const_iterator end() const;
};

