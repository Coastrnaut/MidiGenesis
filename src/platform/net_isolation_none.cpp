// MG-2022 no-network launch: platforms without an isolation mechanism here (Windows and others). Not required, so
// extensions start as before and are reported as not isolated.
#include "midigenesis/core/net_isolation.h"

namespace mg::platform {

NoNetworkLaunch noNetworkLaunch(const std::string& program, const std::vector<std::string>& args) {
    NoNetworkLaunch l;
    l.mechanism = "none";
    l.program = program;
    l.args = args;
    l.why = "no network isolation on this platform";
    return l;
}

bool denyNetworkInThisProcess() { return false; }

}  // namespace mg::platform
