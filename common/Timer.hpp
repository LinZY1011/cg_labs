#pragma once

#include <chrono>

class Timer {
public:
	Timer() : last_(Clock::now()) {}

	float tick() {
		auto now = Clock::now();
		std::chrono::duration<float> dt = now - last_;
		last_ = now;
		return dt.count();
	}

private:
	using Clock = std::chrono::high_resolution_clock;
	Clock::time_point last_;
};
