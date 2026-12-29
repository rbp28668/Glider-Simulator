#include "stdafx.h"
#include <sstream>
#include <chrono>
#include "WeatherStations.h"
#include "Prepar3D.h"

WeatherStations::WeatherStations(Prepar3D* p3d)
	: p3d(p3d)
	, sequence(0)
	, globalWeatherStation(new WeatherStation(p3d))
{
	// make sure we can find and eventually delete the global weather station
	stations[globalWeatherStation->name()] = globalWeatherStation;
}

WeatherStations::~WeatherStations()
{
	for (StationMap::iterator iter = stations.begin();
		iter != stations.end();
		++iter) {
		delete iter->second;
		iter->second = 0;
	}
}

void WeatherStations::update(DWORD requestId, const char* pszMetar)
{
	{
		std::lock_guard<std::mutex> lock(observationGuard);
		auto it = observations.find(requestId);
		if (it != observations.end()) {
			if (it->second.abandoned) {
				observations.erase(it);
			}
			else {
				it->second.metar = pszMetar;
				observationReceived.notify_all();
			}
			return; // it's for a position, so not a report from any of the stations
		}
	}

	std::string metar(pszMetar);
	std::string station = metar.substr(0, 4); // first 4 chars should have the ICAO code or GLOB
	StationMap::iterator it = stations.find(station);
	if (it != stations.end()) {
		it->second->updateFromSim(pszMetar);
	}
}

bool WeatherStations::observe(float lat, float lon, DWORD milliseconds, std::string& metar)
{
	DWORD requestId = p3d->nextRequestId();
	{
		std::lock_guard<std::mutex> lock(observationGuard);
		observations[requestId]; // before asking, in case the reply comes at once
	}

	// Not locked here, as SimConnect may have locks of its own.
	HRESULT hr = ::SimConnect_WeatherRequestInterpolatedObservation(p3d->getHandle(), requestId, lat, lon, 0.0f);

	std::unique_lock<std::mutex> lock(observationGuard);
	Observation& observation = observations[requestId];
	if (hr == S_OK) {
		observationReceived.wait_for(lock, std::chrono::milliseconds(milliseconds),
			[&observation] { return !observation.metar.empty(); });
		if (observation.metar.empty()) {
			observation.abandoned = true; // so that a late reply is ignored
			return false;
		}
		metar = observation.metar;
	}
	observations.erase(requestId);
	return hr == S_OK;
}

// Add an existing weather station to the list.
void WeatherStations::add(const char* szIACO)
{
	WeatherStation* wxs = new WeatherStation(p3d, szIACO);
	stations[wxs->name()] = wxs;
}

// Add a new weather station at the given location
void WeatherStations::add(const char* szIcao, const char* szName, float lat, float lon)
{
	WeatherStation* wxs = new WeatherStation(p3d, szIcao, szName, lat, lon);
	stations[wxs->name()] = wxs;
}

// Add a new weather station at the given location but make up a name/icao code.
std::string WeatherStations::add(float lat, float lon)
{
	// Magic up a dummy ICAO identifier.
	std::ostringstream ss;
	ss << "X";
	ss.width(3);
	ss.fill('0');
	ss << sequence;
	++sequence;

	add(ss.str().c_str(), ss.str().c_str(), lat, lon);

	return ss.str();
}

void WeatherStations::refresh()
{
	for (StationMap::iterator iter = stations.begin();
		iter != stations.end();
		++iter) {
		iter->second->requestWeather();
	}

}

WeatherStation* WeatherStations::get(const std::string& ICAO)
{
	WeatherStation* station = 0;
	StationMap::iterator iter = stations.find(ICAO);
	if (iter != stations.end()) {
		station = iter->second;
	}
	return station;
}

WeatherStations::StationMap::const_iterator WeatherStations::begin() const {
	return stations.cbegin();
}

WeatherStations::StationMap::const_iterator WeatherStations::end() const {
	return stations.cend();
}
