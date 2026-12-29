#pragma once
#include <string>

// The surface wind, and how to read and change it in P3D's version of a METAR.
// See the SimConnect reference, "Metar Data Format".
struct SurfaceWind
{
	int direction;		// degrees true that it blows from. 0 if variable.
	int speed;			// knots
	int gust;			// knots, or 0 for no gusts
	char turbulence;	// N(one), L(ight), M(oderate), H(eavy) or S(evere)
	char shear;			// G(radual), M(oderate), S(teep) or I(nstantaneous)

	SurfaceWind();

	// Reads the wind from a METAR. Calm if it doesn't have one.
	static SurfaceWind fromMetar(const std::string& metar);

	// Returns the global weather to send to P3D: the given METAR with this surface wind,
	// and without any winds aloft. The rest of it isn't changed.
	std::string applyTo(const std::string& metar) const;

	// Changes a turbulence letter to one of those above. Returns false if it isn't one.
	static bool parseTurbulence(const std::string& text, char& turbulence);
};
