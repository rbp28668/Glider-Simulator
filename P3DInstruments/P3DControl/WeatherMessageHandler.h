#pragma once
#include <string>
#include "MessageHandler.h"
#include "../P3DCommon/Folder.h"
#include "../P3DCommon/Metar.h"
#include "SurfaceWind.h"

class Prepar3D;
class File;
class JSONWriter;
class APIParameters;

class WeatherMessageHandler :
	public MessageHandler
{
	Simulator* pSim;
	static void processTheme(File& file, JSONWriter& json);
	static void tidy(std::string& value);

	static bool processMetarParam(const APIParameters& params, Metar::FieldType type, const char* pszName, Metar& metar, std::ostringstream& errorMessage, bool& valid);
	static bool buildMetar(const APIParameters& params, Metar& metar, std::string& error);
public:

	WeatherMessageHandler(Prepar3D* p3d);
	virtual ~WeatherMessageHandler();

	static bool createStation(Simulator* pSim, const std::string& icao, const std::string& name);
	static bool createStation(Simulator* pSim, const std::string& icao, const std::string& name, float latitude, float longitude);
	static bool setGlobal(Simulator* pSim);
	static bool setCustom(Simulator* pSim);
	static bool setTheme(Simulator* pSim, const std::string& themeName);
	static void processTheme(File& file, std::string& name, std::string& title, std::string& description);
	static File::ListT& listThemes(Simulator* pSim, File::ListT& fileList);
	static bool refresh(Simulator* pSim);
	static std::string requestMetar(Simulator* pSim, const std::string& icao, std::string& name);
	static std::string requestGlobalMetar(Simulator* pSim);
	static bool addStation(Simulator* pSim, const std::string& icao);
	static std::string addWeatherStationHere(Simulator* pSim, const std::string& icao, const std::string& name);
	static std::string addWeatherStationAt(Simulator* pSim, const std::string& icao, const std::string& name, float latitude, float longitude);
	static bool update(Simulator* pSim, Metar& m, DWORD seconds);
	static bool updateGlobal(Simulator* pSim, Metar& m, DWORD seconds);
	static bool set(Simulator* pSim, Metar& m, DWORD seconds);
	static bool setGlobal(Simulator* pSim, Metar& m, DWORD seconds);

	// These ask P3D for the weather at the user's aircraft, and wait up to a second for it.
	// They return false and the reason if they fail.
	static const DWORD WIND_CHANGE_SECONDS = 10;
	static bool windHere(Simulator* pSim, SurfaceWind& wind, std::string& reason);
	// Sets the surface wind everywhere, and removes any winds aloft. If turbulence is empty it isn't changed.
	static bool setWind(Simulator* pSim, int direction, int speed, int gust, const std::string& turbulence, DWORD seconds, std::string& reason);

	virtual void run(const std::string& cmd, const APIParameters& params, std::string& output);

private:
	void createStationHere(const std::string& icao, const std::string& name, std::string& output);
	void setGlobalWeather(std::string& output);
	void setCustomWeather(std::string& output);

	void setWeatherTheme(const std::string& themeName, std::string& output);
	void listWeatherThemes(std::string& output);
	void refresh(std::string& output);

	void requestWeather(const std::string& icao, std::string& output);
	void requestGlobalWeather(std::string& output);

	void addWeatherStation(const std::string& icao, std::string& output);
	void addWeatherStationHere(const std::string& icao, const std::string& name, std::string& output);
	void getWeatherStations(std::string& output);

	void update(Metar& m, DWORD seconds, std::string& output);
	void updateGlobal(Metar& m, DWORD seconds, std::string& output);

	void set(Metar& m, DWORD seconds, std::string& output);
	void setGlobal(Metar& m, DWORD seconds, std::string& output);

	void reportWind(std::string& output);
	void setWind(const APIParameters& params, std::string& output);

};

