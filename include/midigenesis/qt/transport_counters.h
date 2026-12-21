#pragma once
// Transport counters (MG-292). Process-wide, monotonic counts of what the single guarded HTTP transport (MG-168,
// guardedPostJson) and the system host resolver actually did. They are the oracle for "no background network": the
// studio tests read them before and after startup, idle time and settings edits and require no change. Passive
// increments only; nothing here opens, resolves or sends anything.
#include <cstdint>

namespace mg::qt {

struct TransportCounters {
    std::uint64_t attempts = 0;        // guardedPostJson calls (including those refused by the policy)
    std::uint64_t hostLookups = 0;     // system host-name resolutions (systemHostResolver)
    std::uint64_t networkObjects = 0;  // network access managers created (only after the policy and address checks)
};

TransportCounters transportCounters();
// MG-3799: network requests started by the calling thread, so two routes used at the same moment do not mix.
std::uint64_t networkRequestsOfThisThread();

namespace detail {
void countTransportAttempt();
void countHostLookup();
void countNetworkObject();
}  // namespace detail

}  // namespace mg::qt
