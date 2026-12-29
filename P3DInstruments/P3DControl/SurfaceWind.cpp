#include "stdafx.h"
#include <cmath>
#include <cstdio>
#include <regex>
#include <sstream>
#include "SurfaceWind.h"

// The surface wind applies from the ground up to this height, in metres. With no winds aloft
// it's the wind for a whole flight. P3D's default is only 305 m.
static const int DEPTH = 3000;

// Direction, speed, gust, units, then P3D's extension: depth (surface) or altitude (aloft),
// turbulence and wind shear.
static const std::regex WIND("([0-9]{3}|VRB)([0-9]{1,3})(?:G([0-9]{1,3}))?(KMH|KT|MPS)(?:&[AD]-?[0-9]+([NOLMHS])([GMSI]))?");
static const std::regex VARIATION("[0-9]{3}V[0-9]{3}");

// What can come between the station's name and the wind.
static const std::regex HEADING("METAR|SPECI|AUTO|COR|NIL|[0-9]{4}Z?|[0-9]{6}Z?");

// Comes before the other format for winds aloft, which is always last.
static const char* const WINDS_FOLLOW = "@@@";

static int toKnots(const std::string& speed, const std::string& units)
{
	double value = std::stoi(speed);
	if (units == "KMH") value /= 1.852;
	else if (units == "MPS") value *= 3600.0 / 1852.0;
	return (int)std::lround(value);
}

SurfaceWind::SurfaceWind()
	: direction(0)
	, speed(0)
	, gust(0)
	, turbulence('N')
	, shear('G')
{
}

SurfaceWind SurfaceWind::fromMetar(const std::string& metar)
{
	SurfaceWind wind;
	std::istringstream words(metar);
	std::string word;
	while (words >> word && word != WINDS_FOLLOW) {
		std::smatch match;
		if (std::regex_match(word, match, WIND)) {	// the first is the surface wind
			if (match[1] != "VRB") wind.direction = std::stoi(match[1]);
			wind.speed = toKnots(match[2], match[4]);
			if (match[3].matched) wind.gust = toKnots(match[3], match[4]);
			if (match[5].matched) {
				parseTurbulence(match[5], wind.turbulence);
				wind.shear = *match[6].first;
			}
			break;
		}
	}
	return wind;
}

std::string SurfaceWind::applyTo(const std::string& metar) const
{
	char text[64];
	int length = std::snprintf(text, sizeof(text), "%03d%02d", direction, speed);
	if (gust > speed) {
		length += std::snprintf(text + length, sizeof(text) - length, "G%02d", gust);
	}
	std::snprintf(text + length, sizeof(text) - length, "KT&D%d%c%c", DEPTH, turbulence, shear);

	std::istringstream words(metar);
	std::string word;
	words >> word;	// the station
	std::string result("GLOB");

	bool heading = true;
	while (words >> word && word != WINDS_FOLLOW) {
		if (heading && !std::regex_match(word, HEADING)) {
			heading = false;
			result.append(" ").append(text);
		}
		// The variation goes too, as it's around the old direction.
		if (!std::regex_match(word, WIND) && !std::regex_match(word, VARIATION)) {
			result.append(" ").append(word);
		}
	}
	if (heading) {
		result.append(" ").append(text);
	}
	return result;
}

bool SurfaceWind::parseTurbulence(const std::string& text, char& turbulence)
{
	if (text.length() != 1) return false;

	char letter = (char)::toupper((unsigned char)text[0]);
	if (letter == 'O') letter = 'L';	// P3D has two letters for light
	if (std::string("NLMHS").find(letter) == std::string::npos) return false;

	turbulence = letter;
	return true;
}
