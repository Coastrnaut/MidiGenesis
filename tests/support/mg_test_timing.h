// Load-robust timing helpers for tests (chore C8, 2026-12-06). A wall-clock bound on work done by one thread fails
// when the machine is busy (parallel ctest, other build slots, a gate): the thread waits for a core and the wall clock
// keeps running. The CPU time the calling thread itself used does not grow with that wait, so a bound on it keeps the
// check's intent (the work is cheap) without depending on machine load. Resolution: about 15.6 ms on Windows.
// docs/lab/engineering/process/regression-and-ci.md (section 7, load-robust tests) lists when to use these.
#pragma once

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <time.h>
#endif

#include <cstdint>

namespace mg::test {

// User plus kernel CPU time of the calling thread, in milliseconds.
inline double threadCpuMs() {
#ifdef _WIN32
    FILETIME created, exited, kernel, user;
    if (!GetThreadTimes(GetCurrentThread(), &created, &exited, &kernel, &user)) return 0.0;
    auto ticks = [](const FILETIME& f) { return (std::uint64_t(f.dwHighDateTime) << 32) | f.dwLowDateTime; };
    return double(ticks(kernel) + ticks(user)) / 1e4;  // 100 ns units
#else
    timespec ts{};
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &ts);
    return double(ts.tv_sec) * 1e3 + double(ts.tv_nsec) / 1e6;
#endif
}

}  // namespace mg::test
