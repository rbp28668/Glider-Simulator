#pragma once
#include <cmath>
#include "sim_types.h"
#include "world.h"
#include "state_vector.h"
#include "aircraft_params.h"
#include "control_inputs.h"
#include "model.h"
#include "ask21.h"
#include "ground_contact.h"
#include "winch.h"





//  Main simulation class that integrates all components and runs the simulation loop.

class Simulation {

    // State limits to prevent numerical divergence
    NumberT MAX_VELOCITY = 500.0;        // m/s - well beyond any realistic flight speed
    NumberT MAX_ANGULAR_RATE = 20.0;     // rad/s - about 1150 deg/s
    NumberT MAX_POSITION = 1000000.0;    // m - 1000 km

    static constexpr NumberT MAX_TIME_STEP = 0.002; // s - longest integration step used by advance()


    NumberT time_step = 0.01f;  // seconds
    NumberT total_time = 0.0f;  // seconds

    World world;
    ASK21 aircraft;
    StateVector<NumberT> state;
    ControlInputs controls;
    Model model;
    GroundContact ground_contact;
    Winch winch;

    // Derived values for driving P3d    
    V3d<NumberT> vel_dot; // Linear velocity derivative - linear acceleration
    V3d<NumberT> omega_dot; // Angular velocity derivative - angular acceleration
    V3d<NumberT> specific_force; // Acceleration without gravity (m/s^2, body axes), which is what instruments feel

    NumberT rollBias = 0.0; // adds roll bias force-  primarily for simulating wing drops

    NumberT clamp(NumberT value, NumberT min_val, NumberT max_val);
    NumberT safe_value(NumberT value, NumberT dflt = 0.0f);
    V3d<NumberT> sanitize_velocity(NumberT vx, NumberT vy, NumberT vz);
    V3d<NumberT> sanitize_angular_velocity(NumberT p, NumberT q, NumberT r);
    StateVector<NumberT> rk4_step(const StateVector<NumberT>& state, NumberT dt);
    void calculate_forces_moments(const StateVector<NumberT>& state, V3d<NumberT>& forces, V3d<NumberT>& moments);
    StateVector<NumberT> state_derivative(const StateVector<NumberT>& state, const V3d<NumberT>& forces_body, const V3d<NumberT>& moments_body);
    V3d<NumberT> calculate_linear_acceleration(const StateVector<NumberT>& state, const V3d<NumberT>& forces_body);
    V3d<NumberT> calculate_angular_acceleration(const StateVector<NumberT>& state, const V3d<NumberT>& moments_body);
    V3d<NumberT> calculate_position_derivative(const StateVector<NumberT>& state);
    V3d<NumberT> apply_wind_to_state(const StateVector<NumberT>&state, const V3d<NumberT>&wind_earth) const;

public:

    // Acceleration values from last update.
    const V3d<NumberT>& get_linear_acceleration() const { return vel_dot;}
    const V3d<NumberT>& get_angular_acceleration() const { return omega_dot; }

    // Acceleration without gravity, body axes (m/s^2). (0, 0, -9.81) when parked level.
    const V3d<NumberT>& get_specific_force() const { return specific_force; }

    // Wind used for the last update, NED (m/s).
    V3d<NumberT> get_wind() const { return world.get_wind_vector(state.position(), total_time); }

    // Velocity through the air, body axes (m/s).
    V3d<NumberT> get_air_velocity() const { return apply_wind_to_state(state, get_wind()); }

    // Current state vector
    StateVector<NumberT>& get_state() { return state; }
    const StateVector<NumberT>& get_state() const { return state; }

    // reset and upate state.
    void reset();
    StateVector<NumberT> update(NumberT dt, const ControlInputs& controls, const World& world);

    // Advance by exactly the elapsed time (s), split into equal steps no longer than MAX_TIME_STEP.
    // Landing exactly on the simulator's time matters: over- or under-running it by a varying
    // part of a step shows up as visual jitter.
    void advance(NumberT elapsed, const ControlInputs& controls, const World& world);

    // Access the controls
    ControlInputs& get_controls() { return controls; }
    const ControlInputs& get_controls() const { return controls; }

    void setup_winch_launch(float winch_distance = 1500.0f,
        float weak_link = 10000.0f);
    void setup_winch_launch_at(const V3d<float>& winch_pos, float weak_link = 10000.0f);
    void engage_winch();
    void release_winch();

    // Winch throttle passthrough
    void set_winch_throttle(float t);
    //void clear_winch_throttle_override();
    float get_winch_throttle() const;
    float get_winch_cable_angle() const;
    bool  is_winch_engaged() const;
    NumberT get_winch_tension() const;
    float get_winch_engine_rpm() const;
    int   get_winch_gear() const;

    // Spin-kit
    void set_spin_kit(float kg) {
        aircraft.set_spin_kit(kg);
    }


    // ground contact
    bool is_on_ground() const {
        return ground_contact.is_on_ground();
    }
    // Which parts are touching the ground
    struct GroundTouch {
        bool wheel = false;
        bool wingtip = false;
        bool fuselage = false; // nose, canopy or fin
    };
    GroundTouch get_ground_touch() const;

    // and height of aircraft datum off the main wheel.
    float zOffset() const { return aircraft.zOffset(); }

    // Sets a bias to roll in Nm
    void setRollBias(NumberT bias) { rollBias = bias; }

    // speed over the ground (in any direction)
    NumberT getTotalVelocity() const {
        return state.TotalAirspeed();
    }

    NumberT getIndicatedAirspeed() const {
        // The pitot only reads air from ahead. The model uses sea level air density at all
        // heights, so there's no TAS->IAS conversion to do.
        return std::max(NumberT(0), get_air_velocity()[0]);
    }
};