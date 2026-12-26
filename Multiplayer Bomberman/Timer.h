#ifndef TIMER_H
#define TIMER_H

#include <chrono>

class Timer
{
public:
    Timer();

    void Reset();
    double Seconds() const;
    double Milliseconds() const;

private:
    std::chrono::steady_clock::time_point start_time;
};

#endif
