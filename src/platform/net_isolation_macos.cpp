// MG-2022 no-network launch on macOS: the program runs under the system Seatbelt tool with a profile that allows
// everything except network access. The profile is inherited by every child process.
#include "midigenesis/core/net_isolation.h"

#include <cstdlib>
#include <cstring>
#include <unistd.h>

namespace mg::platform {

namespace {
constexpr const char* kSandboxExec = "/usr/bin/sandbox-exec";
constexpr const char* kProfile = "(version 1)(allow default)(deny network*)";
}  // namespace

NoNetworkLaunch noNetworkLaunch(const std::string& program, const std::vector<std::string>& args) {
    NoNetworkLaunch l;
    l.required = true;
    l.mechanism = "sandbox-exec";
    const char* forced = std::getenv("MG_TEST_NET_ISOLATION");
    if (forced && std::strcmp(forced, "unavailable") == 0) {
        l.why = "isolation switched off by MG_TEST_NET_ISOLATION";
        return l;
    }
    if (::access(kSandboxExec, X_OK) != 0) {
        l.why = std::string(kSandboxExec) + " is not available";
        return l;
    }
    l.supported = true;
    l.program = kSandboxExec;
    l.args = {"-p", kProfile, program};
    l.args.insert(l.args.end(), args.begin(), args.end());
    return l;
}

bool denyNetworkInThisProcess() { return false; }

}  // namespace mg::platform
