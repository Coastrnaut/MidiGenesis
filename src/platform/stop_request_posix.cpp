// MG-4674 stop on Ctrl+C, POSIX implementation (include/midigenesis/core/stop_request.h). Compiled and run by the Linux and macOS CI.
#include "midigenesis/core/stop_request.h"

#include <signal.h>

namespace mg::platform {

namespace {
std::atomic<bool> stopAsked{false};
static_assert(std::atomic<bool>::is_always_lock_free, "a signal handler may only write a lock-free flag");

extern "C" void onInterrupt(int) { stopAsked.store(true); }

bool setHandler() {
    struct sigaction old {};
    if (::sigaction(SIGINT, nullptr, &old) != 0 || old.sa_handler == SIG_IGN) return false;
    struct sigaction now {};
    now.sa_handler = onInterrupt;
    sigemptyset(&now.sa_mask);  // without ::, because it is a macro on macOS
    now.sa_flags = SA_RESTART | static_cast<int>(SA_RESETHAND);  // the next one ends the program
    return ::sigaction(SIGINT, &now, nullptr) == 0;
}
}  // namespace

const std::atomic<bool>& stopOnCtrlC() {
    static const bool set = setHandler();
    (void)set;
    return stopAsked;
}

}  // namespace mg::platform
