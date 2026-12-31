#pragma once
#include <atomic>

// How many times the flight model has replaced an invalid number (NaN or infinity) with a default.
// The replacement keeps the glider flying but hides that a calculation failed, so programs can
// check this and report it. Shared by every glider in the program.
inline std::atomic<unsigned long>& bad_value_count() {
	static std::atomic<unsigned long> count{ 0 };
	return count;
}
