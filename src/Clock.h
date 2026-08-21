#pragma once

#include <chrono>

using namespace std::chrono;

class Clock
{

public:
	static void wait(int ms);
	template<typename Rep, typename Period>
	static void wait(std::chrono::duration<Rep, Period> duration);


};

template<typename Rep, typename Period>
void Clock::wait(std::chrono::duration<Rep, Period> duration)
{
	auto start = steady_clock::now();
	while (steady_clock::now() - start < duration);

}
