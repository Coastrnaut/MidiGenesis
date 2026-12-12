// MG-1146 run-time read-only guard of a GEN tool call (see include/midigenesis/core/call_guard.h). No Qt.
#include "midigenesis/core/call_guard.h"

#include <atomic>
#include <functional>
#include <mutex>
#include <utility>

namespace mg::core {

struct CallGuardScope::State {
    std::string outerTool;
    std::set<std::string, std::less<>> denied;
    std::vector<GuardViolation> violations;
};

namespace {
// The fast path reads only g_on; the scope's state is reached under g_m, so a worker thread that records while the scope
// closes never sees a freed state.
std::atomic<bool> g_on{false};
std::mutex g_m;
CallGuardScope::State* g_active = nullptr;
}  // namespace

CallGuardScope::CallGuardScope(std::string outerTool, std::set<std::string> deniedFamilies) {
    std::lock_guard<std::mutex> lk(g_m);
    if (g_active) return;  // gen.guard_nested: the open scope is left as it is
    state_ = new State;
    state_->outerTool = std::move(outerTool);
    state_->denied.insert(deniedFamilies.begin(), deniedFamilies.end());
    g_active = state_;
    g_on.store(true);
}

CallGuardScope::~CallGuardScope() {
    if (!state_) return;
    std::lock_guard<std::mutex> lk(g_m);
    g_on.store(false);
    g_active = nullptr;
    delete state_;
}

std::vector<GuardViolation> CallGuardScope::violations() const {
    if (!state_) return {GuardViolation{"gen.guard_nested", "call_guard", ""}};
    std::lock_guard<std::mutex> lk(g_m);
    return state_->violations;
}

bool guardActive() { return g_on.load(); }

bool guardWrite(std::string_view entry) {
    if (!g_on.load()) return false;
    std::lock_guard<std::mutex> lk(g_m);
    if (!g_active) return false;
    g_active->violations.push_back({"gen.not_read_only", std::string(entry), ""});
    return true;
}

bool guardMetricFamily(std::string_view family) {
    if (!g_on.load()) return false;
    std::lock_guard<std::mutex> lk(g_m);
    if (!g_active || !g_active->denied.count(family)) return false;
    g_active->violations.push_back({"gen.metric_leak", "metrics." + std::string(family), std::string(family)});
    return true;
}

}  // namespace mg::core
