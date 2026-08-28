

#include "Clock.h"
#include <chrono>
#include <thread>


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
	initWait();
	Clock::wait(milliseconds(ms));
}

void Clock::threadWait(int ms)
{
	initWait();
	std::this_thread::sleep_for(milliseconds(ms));
}


