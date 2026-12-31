// MG-4674 stop on Ctrl+C, Windows implementation (include/midigenesis/core/stop_request.h).
#include "midigenesis/core/stop_request.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace mg::platform {

namespace {
std::atomic<bool> stopAsked{false};

BOOL WINAPI onConsoleEvent(DWORD event) {  // runs in a thread of its own
    if (event != CTRL_C_EVENT && event != CTRL_BREAK_EVENT) return FALSE;
    return stopAsked.exchange(true) ? FALSE : TRUE;  // FALSE: Windows ends the program
}
}  // namespace

const std::atomic<bool>& stopOnCtrlC() {
    static const BOOL set = ::SetConsoleCtrlHandler(onConsoleEvent, TRUE);
    (void)set;  // without a console there is no Ctrl+C either
    return stopAsked;
}

}  // namespace mg::platform
