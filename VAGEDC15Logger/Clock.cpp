#include "Clock.h"

#include <chrono>

using namespace std::chrono;

void Clock::wait(int ms)
{

	auto start = steady_clock::now();
	while (steady_clock::now() < start + microseconds(ms * 1000));

}
