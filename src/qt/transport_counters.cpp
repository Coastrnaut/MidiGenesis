// MG-292 transport counters: passive process-wide counts used to prove that the studio makes no background network.
// MG-1078: the real_validation transport spy reads deltas of these counts (never resets them).
#include "midigenesis/qt/transport_counters.h"

#include <atomic>

namespace mg::qt {
namespace {
std::atomic<std::uint64_t> gAttempts{0};
std::atomic<std::uint64_t> gLookups{0};
std::atomic<std::uint64_t> gObjects{0};
thread_local std::uint64_t tObjects = 0;  // MG-3799
}  // namespace

TransportCounters transportCounters() {
    TransportCounters c;
    c.attempts = gAttempts.load();
    c.hostLookups = gLookups.load();
    c.networkObjects = gObjects.load();
    return c;
}

std::uint64_t networkRequestsOfThisThread() { return tObjects; }

namespace detail {
void countTransportAttempt() { ++gAttempts; }
void countHostLookup() { ++gLookups; }
void countNetworkObject() {
    ++gObjects;
    ++tObjects;
}
}  // namespace detail

}  // namespace mg::qt
