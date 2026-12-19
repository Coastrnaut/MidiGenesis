#pragma once
// MG-2022 platform seam: launching a process with no network (extensions on Linux and macOS). Qt-free and network-free;
// part of mg_platform. One implementation file per platform, chosen in src/CMakeLists.txt:
//   Linux   net_isolation_linux.cpp  seccomp filter installed in the child before exec (socket() refused for every
//                                    family except AF_UNIX, io_uring_setup refused, foreign-architecture calls killed)
//   macOS   net_isolation_macos.cpp  the program runs under /usr/bin/sandbox-exec with a profile denying network*
//   other   net_isolation_none.cpp   not supported and not required (Windows behaviour unchanged)
// Contract: specs/2022-mg-2022-evaluation-form-and-tension-system-create/contracts/no-network-launch.md
#include <string>
#include <vector>

namespace mg::platform {

struct NoNetworkLaunch {
    bool required = false;   // this platform must isolate (Linux, macOS): a start without isolation is refused
    bool supported = false;  // isolation can be set up here and now
    bool childHook = false;  // call denyNetworkInThisProcess() in the child between fork and exec
    std::string mechanism;   // "seccomp", "sandbox-exec" or "none"
    std::string program;     // what to start (the program itself, or the wrapper)
    std::vector<std::string> args;
    std::string why;         // why isolation is unavailable (empty when supported)
};

// Test override: environment MG_TEST_NET_ISOLATION=unavailable reports isolation as unavailable (only ever refuses more).
NoNetworkLaunch noNetworkLaunch(const std::string& program, const std::vector<std::string>& args);

// Installs the no-network filter on the calling process (Linux; async-signal-safe: prctl and seccomp only). Returns
// false when it could not be installed, and on every other platform.
bool denyNetworkInThisProcess();

}  // namespace mg::platform
