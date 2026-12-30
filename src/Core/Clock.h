#pragma once

#include <vagedc15/Logging/Logger.h>

#ifdef _WIN32
#include <Windows.h>
#include <timeapi.h>
#endif

#include <chrono>
#include <thread>

#ifdef _WIN32

struct TimerResolution {
    TimerResolution() { 
        timeBeginPeriod(1); 
        SetPriorityClass(GetCurrentProcess(), HIGH_PRIORITY_CLASS);
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
        Logger::debug("Setting high priority on windows and lowering sleep resolution");
    }
    ~TimerResolution() { timeEndPeriod(1); }
};

#endif

class Clock
{

public:

	static void wait(int ms);
    static void threadWait(int ms);
	template<typename Rep, typename Period>
	static void wait(std::chrono::duration<Rep, Period> duration);
    template<typename Rep, typename Period>
    static void threadWait(std::chrono::duration<Rep, Period> duration);

private:
	static void initWait();
};

template<typename Rep, typename Period>
inline void Clock::threadWait(std::chrono::duration<Rep, Period> duration)
{
    initWait();
    std::this_thread::sleep_for(duration);
}

template<typename Rep, typename Period>
void Clock::wait(std::chrono::duration<Rep, Period> duration)
{
    initWait();
    const auto deadline = std::chrono::steady_clock::now() + duration;
    if (duration > std::chrono::milliseconds(5))
        std::this_thread::sleep_until(deadline - std::chrono::milliseconds(3));
    while (std::chrono::steady_clock::now() < deadline)
        std::this_thread::yield();

}
