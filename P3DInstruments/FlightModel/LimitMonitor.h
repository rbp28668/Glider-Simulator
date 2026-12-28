#pragma once
#include "sim_types.h"

// Watches for the ASK21's limits being exceeded, and decides when it would have broken.
//
// There are two levels for each limit: going past it is only recorded, and going far enough
// past it is a crash. The limits are from the flight manual and EASA type certificate A.221.
// CS-22 is the guide for how far is too far, although it's newer than the ASK21's own
// certification. Update this in SI units, once per frame.
class LimitMonitor
{
public:
    // Values are published by the winch DLL, so don't renumber them.
    enum class Crash
    {
        NONE = 0,
        OVERSPEED = 1,
        OVERSTRESS = 2,   // too much G
        HARD_LANDING = 3,
        WINGTIP = 4,      // wingtip hit the ground at flying speed
        FUSELAGE = 5      // nose, canopy or fin hit the ground, or it landed on its side or back
    };

    // Bit flags for limits that have been exceeded.
    enum Exceeded
    {
        EXCEEDED_SPEED = 1,
        EXCEEDED_WINCH_SPEED = 2,
        EXCEEDED_G = 4,
        EXCEEDED_LANDING = 8,
        EXCEEDED_WINGTIP = 16
    };

    struct Sample
    {
        NumberT airspeed = 0;     // indicated, m/s
        NumberT ground_speed = 0; // m/s
        NumberT altitude = 0;     // above sea level, m
        NumberT g = 1;            // normal load factor, positive when pressed into the seat
        NumberT airbrakes = 0;    // 0 to 1
        bool    on_winch = false;
        NumberT closing_speed = 0; // speed towards the ground surface, m/s
        NumberT bank = 0;         // rad
        bool    wheel_down = false;
        bool    wingtip_down = false;
        bool    fuselage_down = false;
    };

    // Returns the cause when the glider breaks: once only, until restart() or clear_record().
    Crash update(NumberT dt, const Sample& sample);

    // The glider has been moved or reset. The record is kept.
    void restart();

    // Forget what has been exceeded, e.g. for a new flight.
    void clear_record();

    static NumberT never_exceed_speed(NumberT altitude); // indicated, m/s
    static NumberT max_g(NumberT airspeed, NumberT airbrakes);
    static NumberT min_g(NumberT airspeed, NumberT airbrakes);

    int     exceeded() const { return exceeded_limits; }
    Crash   crash() const { return crash_cause; }     // the last crash
    bool    overspeed() const { return too_fast; }    // now, not recorded
    NumberT highest_g() const { return g_high; }
    NumberT lowest_g() const { return g_low; }
    NumberT touchdown_speed() const { return last_touchdown; } // of the last landing, m/s

private:
    int     exceeded_limits = 0;
    Crash   crash_cause = Crash::NONE;
    bool    too_fast = false;
    NumberT g_high = 1;
    NumberT g_low = 1;
    NumberT last_touchdown = 0;

    bool    broken = false;          // already reported
    NumberT settling_time = 0;       // s since restart
    bool    was_wheel_down = true;   // so that starting on the ground isn't a landing
    NumberT airborne_closing_speed = 0; // when last clear of the ground
};
