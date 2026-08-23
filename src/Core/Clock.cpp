

#include "Clock.h"

#include <chrono>

using namespace std::chrono;

void Clock::initWait()
{
#ifdef _WIN32
	// On Windows, create a TimerResolution object that will call timeBeginPeriod and timeEndPeriod upon destruction
	static TimerResolution tr{};
#endif
}

void Clock::wait(int ms)
{
	Clock::wait(milliseconds(ms));
}


