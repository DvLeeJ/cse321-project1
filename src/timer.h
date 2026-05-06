#ifndef TIMER_H
#define TIMER_H

#include <chrono>

class ScopedTimer {
public:
    ScopedTimer() : start_(Clock::now()) {}

    double elapsed_ms() const {
        const auto end = Clock::now();
        const auto delta = std::chrono::duration<double, std::milli>(end - start_);
        return delta.count();
    }

private:
    using Clock = std::chrono::steady_clock;
    Clock::time_point start_;
};

#endif
