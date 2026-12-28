#include "LimitMonitor.h"
#include <algorithm>
#include <cmath>

static constexpr NumberT KMH = 1.0 / 3.6; // m/s

// Speeds (flight manual II.4)
static constexpr NumberT MANOEUVRING_SPEED = 180 * KMH;
static constexpr NumberT NEVER_EXCEED_SPEED = 280 * KMH;
static constexpr NumberT WINCH_SPEED = 150 * KMH;
static constexpr NumberT FLYING_SPEED = 80 * KMH; // bottom of the green arc

// VNE is at most this fraction of the fastest speed flown in testing (CS 22.1505(b)), so nothing
// is proven beyond VNE divided by this.
static constexpr NumberT PROVEN_SPEED_MARGIN = 0.9;

// Factor of safety from the permitted load to failure (CS 22.303)
static constexpr NumberT SAFETY_FACTOR = 1.5;

// With airbrakes out the manual's lower limit is 0 G, so there's nothing to multiply by the
// factor of safety. CS 22.345 requires sailplanes to stand this.
static constexpr NumberT AIRBRAKES_BREAKING_MIN_G = -1.5;
static constexpr NumberT AIRBRAKES_OUT = 0.1; // of the lever's travel

// Touchdown: the undercarriage has to be designed for the first (CS 22.473(b)). The second is a judgement.
static constexpr NumberT HARD_LANDING_SPEED = 1.77;
static constexpr NumberT CRASH_LANDING_SPEED = 3.0;

static constexpr NumberT ON_ITS_SIDE = 60 * 3.14159265358979 / 180; // bank, rad
static constexpr NumberT TAXI_SPEED = 2.0; // m/s, below this a wingtip on the ground is just parking

// The model takes a moment to settle after being moved.
static constexpr NumberT SETTLING_TIME = 1.0; // s

// Reduced with height because flutter depends on true airspeed (flight manual II.4).
NumberT LimitMonitor::never_exceed_speed(NumberT altitude)
{
    static const NumberT heights[] = { 2000, 3000, 4000, 5000, 6000 }; // m
    static const NumberT speeds[] = { 280, 267, 255, 239, 226 };       // km/h
    static const int count = sizeof(heights) / sizeof(heights[0]);

    if (!(altitude > heights[0])) return NEVER_EXCEED_SPEED;
    for (int i = 1; i < count; ++i)
    {
        if (altitude < heights[i])
        {
            const NumberT fraction = (altitude - heights[i - 1]) / (heights[i] - heights[i - 1]);
            return (speeds[i - 1] + fraction * (speeds[i] - speeds[i - 1])) * KMH;
        }
    }
    return speeds[count - 1] * KMH;
}

// Goes from one value at manoeuvring speed to another at VNE.
static NumberT limit_for_speed(NumberT airspeed, NumberT manoeuvring, NumberT never_exceed)
{
    const NumberT fraction = (airspeed - MANOEUVRING_SPEED) / (NEVER_EXCEED_SPEED - MANOEUVRING_SPEED);
    return manoeuvring + (never_exceed - manoeuvring) * std::max(NumberT(0), std::min(NumberT(1), fraction));
}

// Flight manual II.5
NumberT LimitMonitor::max_g(NumberT airspeed, NumberT airbrakes)
{
    return airbrakes > AIRBRAKES_OUT ? 3.5 : limit_for_speed(airspeed, 6.5, 5.3);
}

NumberT LimitMonitor::min_g(NumberT airspeed, NumberT airbrakes)
{
    return airbrakes > AIRBRAKES_OUT ? 0.0 : limit_for_speed(airspeed, -4.0, -3.0);
}

void LimitMonitor::restart()
{
    broken = false;
    too_fast = false;
    settling_time = 0;
    was_wheel_down = true;
    airborne_closing_speed = 0;
}

void LimitMonitor::clear_record()
{
    exceeded_limits = 0;
    crash_cause = Crash::NONE;
    broken = false;
    g_high = 1;
    g_low = 1;
    last_touchdown = 0;
}

LimitMonitor::Crash LimitMonitor::update(NumberT dt, const Sample& s)
{
    Crash cause = Crash::NONE;
    const bool touching = s.wheel_down || s.wingtip_down || s.fuselage_down;
    const bool touchdown = s.wheel_down && !was_wheel_down;
    const NumberT touchdown_speed = airborne_closing_speed; // before the ground slowed it

    was_wheel_down = s.wheel_down;
    if (!s.wheel_down)
    {
        airborne_closing_speed = s.closing_speed;
    }

    const NumberT vne = never_exceed_speed(s.altitude);
    too_fast = s.airspeed > vne;

    if (settling_time < SETTLING_TIME)
    {
        settling_time += dt;
        return Crash::NONE;
    }

    // Speed
    if (too_fast) exceeded_limits |= EXCEEDED_SPEED;
    if (s.on_winch && s.airspeed > WINCH_SPEED) exceeded_limits |= EXCEEDED_WINCH_SPEED;
    if (s.airspeed > vne / PROVEN_SPEED_MARGIN) cause = Crash::OVERSPEED;

    // G, in flight only: landings are judged by the touchdown speed.
    if (!touching)
    {
        g_high = std::max(g_high, s.g);
        g_low = std::min(g_low, s.g);

        const NumberT upper = max_g(s.airspeed, s.airbrakes);
        const NumberT lower = min_g(s.airspeed, s.airbrakes);
        const NumberT breaking_lower = s.airbrakes > AIRBRAKES_OUT ? AIRBRAKES_BREAKING_MIN_G : lower * SAFETY_FACTOR;
        if (s.g > upper || s.g < lower) exceeded_limits |= EXCEEDED_G;
        if (s.g > upper * SAFETY_FACTOR || s.g < breaking_lower) cause = Crash::OVERSTRESS;
    }

    // Ground
    if (touchdown)
    {
        last_touchdown = std::max(NumberT(0), touchdown_speed);
        if (touchdown_speed > HARD_LANDING_SPEED) exceeded_limits |= EXCEEDED_LANDING;
        if (touchdown_speed > CRASH_LANDING_SPEED) cause = Crash::HARD_LANDING;
    }
    if (s.wingtip_down)
    {
        if (s.ground_speed > TAXI_SPEED) exceeded_limits |= EXCEEDED_WINGTIP;
        if (s.airspeed > FLYING_SPEED) cause = Crash::WINGTIP;
    }
    if (s.fuselage_down || (touching && std::abs(s.bank) > ON_ITS_SIDE))
    {
        cause = Crash::FUSELAGE;
    }

    if (cause == Crash::NONE || broken)
    {
        return Crash::NONE;
    }
    broken = true;
    crash_cause = cause;
    return cause;
}
