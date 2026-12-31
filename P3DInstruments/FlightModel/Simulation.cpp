
#include "simulation.h"
#include "bad_values.h"




//Clamp value to range [min_val, max_val].
NumberT Simulation::clamp(NumberT value, NumberT min_val, NumberT max_val) {
	return std::max(min_val, std::min(max_val, value));
}

// Return default if value is NaN or Inf.
NumberT Simulation::safe_value(NumberT value, NumberT dflt) {
	if (isnan(value) || isinf(value)) {
		++bad_value_count();
		return dflt;
	}
	return value;
}


//Clamp velocity components to safe range.
V3d<NumberT> Simulation::sanitize_velocity(NumberT vx, NumberT vy, NumberT vz) {
	return V3d<NumberT>(
		clamp(safe_value(vx), -MAX_VELOCITY, MAX_VELOCITY),
		clamp(safe_value(vy), -MAX_VELOCITY, MAX_VELOCITY),
		clamp(safe_value(vz), -MAX_VELOCITY, MAX_VELOCITY)
		);
}

//Clamp angular velocity components to safe range.
V3d<NumberT> Simulation::sanitize_angular_velocity(NumberT p, NumberT q, NumberT r) {
	return V3d<NumberT>(
		clamp(safe_value(p), -MAX_ANGULAR_RATE, MAX_ANGULAR_RATE),
		clamp(safe_value(q), -MAX_ANGULAR_RATE, MAX_ANGULAR_RATE),
		clamp(safe_value(r), -MAX_ANGULAR_RATE, MAX_ANGULAR_RATE)
		);
}


// Reset simulation to initial state
void Simulation::reset() {
	total_time = 0.0;
	state = StateVector<NumberT>();
	rollBias = 0.0;
}




// Update aircraft state based on physics, control inputs, and world conditions
// Uses Runge-Kutta 4th order integration
StateVector<NumberT> Simulation::update(NumberT dt, const ControlInputs& controls, const World& world) {

	// Update control positions & world view
	this->controls = controls;
	this->world = world;


	//Advance simulation by one time step
	total_time += dt;

	// Advance winch engine dynamics (once per step, before RK4)
	winch.update(float(dt));

	// Integration
	state = rk4_step(state, dt);

	return state;
}

// Advance the model by exactly the elapsed time using equal steps of at most MAX_TIME_STEP.
void Simulation::advance(NumberT elapsed, const ControlInputs& controls, const World& world) {
	if (!(elapsed > 0)) { // also rejects NaN
		return;
	}

	// Tolerance stops rounding error adding a step when elapsed is a whole number of steps.
	const int steps = std::max(1, static_cast<int>(std::ceil(elapsed / MAX_TIME_STEP - 1e-6)));
	const NumberT dt = elapsed / steps;
	for (int i = 0; i < steps; ++i) {
		update(dt, controls, world);
	}
}

//     4th order Runge-Kutta integration step
// Args:
//     state: Current state vector
//     dt: Time step (s)
//     forces_moments_func: Function that returns (forces, moments)
//     mass: Aircraft mass (kg)
//     inertia: Inertia tensor
// Returns:
//     new_state: Updated state vector

StateVector<NumberT> Simulation::rk4_step(const StateVector<NumberT>& state, NumberT dt) {

	// k1
	V3d<NumberT>forces1, moments1;
	calculate_forces_moments(state, forces1, moments1);
	auto k1 = state_derivative(state, forces1, moments1);

	// k2
	auto state2 = state.offset(k1, 0.5f * dt); //[state[i] + 0.5*dt*k1[i] for i in range(13)]
	state2.normalize_orientation();
	V3d<NumberT>forces2, moments2;
	calculate_forces_moments(state2, forces2, moments2);
	auto k2 = state_derivative(state2, forces2, moments2);

	// k3
	auto state3 = state.offset(k2, 0.5f * dt); //[state[i] + 0.5*dt*k2[i] for i in range(13)]
	state3.normalize_orientation();
	V3d<NumberT>forces3, moments3;
	calculate_forces_moments(state3, forces3, moments3);
	auto k3 = state_derivative(state3, forces3, moments3);

	// k4
	auto state4 = state.offset(k3, dt); //[state[i] + dt*k3[i] for i in range(13)]
	state4.normalize_orientation();
	V3d<NumberT>forces4, moments4;
	calculate_forces_moments(state4, forces4, moments4);
	auto k4 = state_derivative(state4, forces4, moments4);

	// Combine & normalize
	auto new_state = state.rk4_sum(k1, k2, k3, k4, dt);
	new_state.normalize_orientation();

	return new_state;
}



// Calculate total forces and moments (aerodynamic + ground contact + winch)
// Args:
//     state: Current state vector
// Returns:
//     forces_body: [Fx, Fy, Fz] (N)
//     moments_body: [L, M, N] (N·m)
void Simulation::calculate_forces_moments(const StateVector<NumberT>& state, V3d<NumberT>& forces, V3d<NumberT>& moments) {

	// Get wind
	auto wind_earth = world.get_wind_vector(state.position(), total_time);

	// Calculate airspeed with wind
	auto V_air_body = apply_wind_to_state(state, wind_earth);

	// Calculate aerodynamics
	V3d<NumberT>aero_forces, aero_moments;
	model.calculate_aerodynamics(state, aircraft, controls, world, V_air_body, aero_forces, aero_moments);

	// Calculate ground contact forces
	V3d<NumberT>ground_forces, ground_moments;
	std::vector<ContactResult> results;
	ground_contact.calculate_ground_forces(state, aircraft.contact_points, world, aircraft.cg, controls.brake, ground_forces, ground_moments, results);


	// Calculate winch forces
	V3d<NumberT>winch_forces, winch_moments;
	
	auto winchHook = aircraft.winch_hook;
	V3d<NumberT> hook_body = V3d<NumberT>(winchHook[0], winchHook[1], winchHook[2]);
	winch.calculate_forces(state, hook_body, winch_forces, winch_moments);

	// Accumulate total forces and moments
	forces = V3d<NumberT>(
		aero_forces[0] + ground_forces[0] + winch_forces[0],
		aero_forces[1] + ground_forces[1] + winch_forces[1],
		aero_forces[2] + ground_forces[2] + winch_forces[2]
		);

	moments = V3d<NumberT>(
		aero_moments[0] + ground_moments[0] + winch_moments[0] + rollBias,
		aero_moments[1] + ground_moments[1] + winch_moments[1],
		aero_moments[2] + ground_moments[2] + winch_moments[2]
		);

	return;
}





// Calculate complete state derivative for integration
// Args:
//     state: Current state [X,Y,Z,u,v,w,qw,qx,qy,qz,p,q,r]
//     forces_body: Aerodynamic forces [Fx, Fy, Fz] (N)
//     moments_body: Aerodynamic moments [L, M, N] (N·m)
//     mass: Aircraft mass (kg)
//     inertia: Inertia tensor [Ixx, Iyy, Izz, Ixz]
// Returns:
//     state_dot: Time derivative of state vector
StateVector<NumberT> Simulation::state_derivative(const StateVector<NumberT>& state, const V3d<NumberT>& forces_body, const V3d<NumberT>& moments_body) {
	// Position derivative
	auto pos_dot = calculate_position_derivative(state);

	// Velocity derivative - note uses instance variable to allow access
	vel_dot = calculate_linear_acceleration(state, forces_body);

	// Quaternion derivative
	auto omega = state.angular_velocity();
	auto quat = state.orientation();
	auto quat_dot = quat.derivative(omega);

	// Angular velocity derivative - note uses instance variable to allow access
	omega_dot = calculate_angular_acceleration(state, moments_body);

	// Assemble complete derivative.  Returned state vector contains derivatives of each value rather than the values.
	StateVector<NumberT> state_dot;
	state_dot.set_position(pos_dot);           // [Ẋ, Ẏ, Ż]
	state_dot.set_velocity(vel_dot);           // [u̇, v̇, ẇ]
	state_dot.set_orientation(quat_dot);          // [q̇w, q̇x, q̇y, q̇z]
	state_dot.set_angular_velocity(omega_dot);           // [ṗ, q̇, ṙ]

	return state_dot;
}

//Linear Acceleration (Body Frame)
// Calculate linear acceleration in body frame
// Args:
//     state: Current state vector
//     forces_body: Aerodynamic forces [Fx, Fy, Fz] in body frame (N)
//     mass: Aircraft mass (kg)
// Returns:
//     [u̇, v̇, ẇ] - acceleration in body frame (m/s²)
V3d<NumberT> Simulation::calculate_linear_acceleration(const StateVector<NumberT>& state, const V3d<NumberT>& forces_body) {
	auto velocity = state.velocity();
	auto u = velocity[0];
	auto v = velocity[1];
	auto w = velocity[2];

	auto orientation = state.orientation();

	// roll, pitch & yaw rates
	auto av = state.angular_velocity();
	auto p = av[0];
	auto q = av[1];
	auto r = av[2];

	// Gravity in body frame
	auto g = 9.81f;
	auto g_earth = V3d<NumberT>(0, 0, g);
	auto g_body = orientation.rotate_vector_inverse(g_earth);

	auto mass = aircraft.mass;

	specific_force = V3d<NumberT>(forces_body[0] / mass, forces_body[1] / mass, forces_body[2] / mass);

	// Total force in body frame
	auto Fx_total = forces_body[0] + mass * g_body[0];
	auto Fy_total = forces_body[1] + mass * g_body[1];
	auto Fz_total = forces_body[2] + mass * g_body[2];

	// Acceleration (including Coriolis terms)
	auto u_dot = Fx_total / mass + r * v - q * w;
	auto v_dot = Fy_total / mass + p * w - r * u;
	auto w_dot = Fz_total / mass + q * u - p * v;

	return V3d<NumberT>(u_dot, v_dot, w_dot);
}

// Angular Acceleration (Body Frame)
//    Calculate angular acceleration in body frame
// Args:
//     state: Current state vector
//     moments_body: Aerodynamic moments [L, M, N] in body frame (N·m)
//     inertia: Inertia tensor components [Ixx, Iyy, Izz, Ixz]
// Returns:
//     [ṗ, q̇, ṙ] - angular acceleration (rad/s²)
V3d<NumberT> Simulation::calculate_angular_acceleration(const StateVector<NumberT>& state, const V3d<NumberT>& moments_body) {
	auto av = state.angular_velocity();
	auto p = av[0];
	auto q = av[1];
	auto r = av[2];

	// Inertia components
	NumberT Ixx = aircraft.Ixx;
	NumberT Iyy = aircraft.Iyy;
	NumberT Izz = aircraft.Izz;
	NumberT Ixz = aircraft.Ixz;

	auto L = moments_body[0]; // roll moment, 
	auto M = moments_body[1]; // pitch moment,
	auto N = moments_body[2]; // yaw moment

	// We calculate the "Inertial Terms" (Gyroscopic effects) first.
	// These are the terms typically on the RHS of the equations.

	// -----------------------------------------------------------------
	// 
	// Derived from M = I * w_dot + w x(I * w)
	//

	// Precompute the Determinant(Gamma)
	// This represents the inertial coupling magnitude
	auto Gamma = Ixx * Izz - Ixz * Ixz;

	// Pitch(Decoupled in this simplified symmetry) :
	// Iyy * dq = M - (Ixx - Izz) * p * r - Ixz * (p ^ 2 - r ^ 2)
	// Note: (Izz - Ixx) * p * r is equivalent to - (Ixx - Izz) * p * r

	auto term_pitch = (Izz - Ixx) * p * r + Ixz * (r * r - p * p);
	auto dq = (M + term_pitch) / Iyy;

	// Roll and Yaw(Coupled System) :
	// We define "Prime" moments(External + Gyroscopic terms)
	// L_prime = L - [(Izz - Iyy)qr - Ixz * pq] < --from w x(Iw) expansion
	// N_prime = N - [(Iyy - Ixx)pq + Ixz * qr]

	// CAUTION: Signs often flip depending on moving terms to LHS or RHS.
	// Below is derived for LHS = I * w_dot

	auto L_prime = L + (Iyy - Izz) * q * r + Ixz * p * q;
	auto N_prime = N + (Ixx - Iyy) * p * q - Ixz * q * r;

	// Solve using Cramer's Rule (Pre-calculated Gamma)
	auto dp = (Izz * L_prime + Ixz * N_prime) / Gamma;
	auto dr = (Ixz * L_prime + Ixx * N_prime) / Gamma;
	return V3d<NumberT>(dp, dq, dr);
}



// Position Update (Earth Frame)
//     Calculate position derivative in Earth frame - 
// note, by definition, this is velocity in Earth frame.
// Args:
//     state: Current state vector
// Returns:
//     [Ẋ, Ẏ, Ż] - velocity in Earth frame (m/s)
V3d<NumberT> Simulation::calculate_position_derivative(const StateVector<NumberT>& state) {
	auto v_body = state.velocity();
	auto q = state.orientation();

	// Rotate body velocity to Earth frame
	auto v_earth = q.rotate_vector(v_body);

	return v_earth;
}


// Calculate relative airflow vector in body frame allowing for wind
// Args:
//     state: Current state vector
//     wind_earth: Wind velocity in Earth frame (m/s)
// Returns:
//    new state object with corrected
//    airspeed vector in body frame (m/s)
V3d<NumberT> Simulation::apply_wind_to_state(const StateVector<NumberT>& state, const V3d<NumberT>& wind_earth) const {
	auto velocity = state.velocity();
	auto u = velocity[0];
	auto v = velocity[1];
	auto w = velocity[2];

	auto orientation = state.orientation();

	// Rotate wind to body frame
	auto wind_body = orientation.rotate_vector_inverse(wind_earth);

	// Airspeed = ground speed - wind
	auto u_air = u - wind_body[0];
	auto v_air = v - wind_body[1];
	auto w_air = w - wind_body[2];

	return V3d<NumberT>(u_air, v_air, w_air);
}

Simulation::GroundTouch Simulation::get_ground_touch() const {
	auto orientation = state.orientation();
	const auto position = state.position();
	const NumberT ground_z = world.get_ground_height();

	auto below_ground = [&](const V3d<NumberT>& point) { // body axes; NED so greater is lower
		return position[2] + orientation.rotate_vector(point)[2] >= ground_z;
	};

	GroundTouch touch;
	for (const ContactPoint* cp : aircraft.contact_points) {
		if (below_ground(cp->position_body())) {
			if (cp->contact_type == ContactPoint::ContactType::WINGTIP) touch.wingtip = true;
			else touch.wheel = true;
		}
	}
	for (const auto& point : aircraft.crash_points) {
		if (below_ground(point)) touch.fuselage = true;
	}
	return touch;
}

//     Set up for a winch launch.
// Args:
//     winch_distance: Distance to winch from starting position (m)
//     weak_link: Weak link breaking tension (N)
void Simulation::setup_winch_launch(float winch_distance, float weak_link) {
	// Position winch ahead of glider along its heading direction
	auto pos = state.position();
	auto orientation = state.orientation();

	// Get aircraft forward direction in earth frame and project onto ground plane
	auto fwd_earth = orientation.rotate_vector(V3d<NumberT>(1.0f, 0.0f, 0.0f));
	NumberT hx = fwd_earth[0];
	NumberT hy = fwd_earth[1];
	NumberT h_len = sqrt(hx * hx + hy * hy);
	if (h_len < 1e-6f) { hx = 1.0f; hy = 0.0f; h_len = 1.0f; }

	auto winch_pos = V3d<float>(
		float(pos[0] + winch_distance * hx / h_len),
		float(pos[1] + winch_distance * hy / h_len),
		float(pos[2]) );  // On ground, same elevation as aircraft

	winch = Winch(winch_pos, weak_link, winch_distance + 200.0f);
}

//Set up for a winch launch at an explicit position (NED metres).
void Simulation::setup_winch_launch_at(const V3d<float>& winch_pos, float weak_link) {
	auto pos = state.position();
	float dx = float(winch_pos[0] - pos[0]);
	float dy = float(winch_pos[1] - pos[1]);
	float cable_length = sqrtf(dx * dx + dy * dy) + 200.0f;
	winch = Winch(winch_pos, weak_link, cable_length);
}

//Engage the winch cable.
void Simulation::engage_winch() {
	winch.engage();
}

//Release the winch cable.
void Simulation::release_winch() {
	winch.release("manual");
	setRollBias(0); // ensure wing drop tendency removed.
}

// Winch throttle passthrough
void Simulation::set_winch_throttle(float t) { winch.set_throttle(t); }
float Simulation::get_winch_throttle() const { return winch.get_throttle(); }
float Simulation::get_winch_cable_angle() const { return winch.get_cable_angle(); }
bool  Simulation::is_winch_engaged() const { return winch.is_engaged(); }
NumberT Simulation::get_winch_tension() const { return winch.get_tension(); }
float Simulation::get_winch_engine_rpm() const { return winch.get_engine_rpm(); }
int   Simulation::get_winch_gear() const { return winch.get_current_gear(); }