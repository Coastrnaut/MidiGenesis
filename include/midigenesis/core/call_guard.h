#pragma once
// MG-1146 (Round 8, GEN adapter b, G4): the run-time read-only guard of a GEN tool call. While a scope is open (one at a
// time, process-wide, so work a handler hands to another thread is covered too), write entry points (the song store's
// write transaction, atomic file saves, a registry call of a tool that is not read-only) and the metric family compute
// entries consult it. A write records gen.not_read_only with the entry name; a metric of a denied family records
// gen.metric_leak with the family. Both entry functions return true when the call must be refused; the caller then takes
// its existing error path (writes) or returns no values (metrics). The GEN tool wrapper reads the violations after the
// handler returns and replaces the result with the refusal, so a handler that swallows an inner refusal still fails
// closed. Without an open scope every entry is one atomic load and returns false: other routes are unchanged.
// Pure C++20, no Qt.
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace mg::core {

struct GuardViolation {
    std::string code;    // gen.not_read_only | gen.metric_leak
    std::string entry;   // inner handler or entry point, e.g. "ws.store.write", "file.save", "registry:song.commit"
    std::string family;  // metric family for gen.metric_leak, else empty
};

// RAII scope around one GEN tool call. A second scope while one is open is refused (ok() false, code gen.guard_nested)
// and changes nothing. Violations are cleared when a scope opens.
class CallGuardScope {
public:
    CallGuardScope(std::string outerTool, std::set<std::string> deniedFamilies);
    ~CallGuardScope();
    CallGuardScope(const CallGuardScope&) = delete;
    CallGuardScope& operator=(const CallGuardScope&) = delete;
    bool ok() const { return state_ != nullptr; }
    std::vector<GuardViolation> violations() const;
    struct State;  // defined in call_guard.cpp

private:
    State* state_ = nullptr;
};

bool guardActive();
// True (refuse) when a scope is open; records gen.not_read_only with `entry`.
bool guardWrite(std::string_view entry);
// True (refuse) when a scope is open and `family` is denied; records gen.metric_leak with the family.
bool guardMetricFamily(std::string_view family);

}  // namespace mg::core
