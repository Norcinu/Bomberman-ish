#include "Timer.h"

Timer::Timer()
{
    Reset();
}

void Timer::Reset()
{
    start_time = std::chrono::steady_clock::now();
}

double Timer::Seconds() const
{
    return std::chrono::duration<double>(
        std::chrono::steady_clock::now() - start_time).count();
}

double Timer::Milliseconds() const
{
    return Seconds() * 1000.0;
}
