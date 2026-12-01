#pragma once
// Helper-process side of the fault-injection harness (MG-558..MG-562). A helper prints "ACK <json>" lines for what it
// has durably acknowledged and finally "READY <point> <json>", flushed, and then blocks reading standard input until
// the test kills it (QProcess::kill = TerminateProcess on Windows: no destructor, close, flush or atexit code runs).
// killSelf() terminates the process from inside an operation (exit code 9) for points where blocking is not possible.
#include <cstdio>
#include <iostream>
#include <string>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::fault {

inline void ack(const Json& j) {
    std::printf("ACK %s\n", j.dump().c_str());
    std::fflush(stdout);
}

[[noreturn]] inline void readyAndBlock(const std::string& point, const Json& j) {
    std::printf("READY %s %s\n", point.c_str(), j.dump().c_str());
    std::fflush(stdout);
    std::string line;
    for (;;) std::getline(std::cin, line);  // the parent never writes; it kills this process
}

[[noreturn]] inline void killSelf() {
    std::fflush(stdout);
    TerminateProcess(GetCurrentProcess(), 9);
    for (;;) Sleep(1000);
}

inline int childFail(const char* tool, const Error& e) {
    std::fprintf(stderr, "%s: %s: %s\n", tool, e.code.c_str(), e.message.c_str());
    return 1;
}

}  // namespace mg::fault
