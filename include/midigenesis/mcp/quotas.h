#pragma once
// MCP tool-call quotas (MG-199). Contract: specs/199-mg-199-tool-fuzz-and-quotas/contracts/quotas.md; bounds table:
// docs/lab/reference/mcp/protocol.md "Bounds, quotas and fuzzing (MG-199)". Before a permitted tool runs, the server checks the size of its
// arguments, a server-wide token bucket (all calls; closing and reopening sessions does not reset it), and, when the call names an
// open session, that session's token bucket and lifetime call total. A refused call runs nothing and consumes nothing; the client
// gets an isError result whose text starts with mcp.quota.arguments_too_large, mcp.quota.rate_limited (with "retry after N ms")
// or mcp.quota.session_exhausted. Time comes from the caller (a monotonic clock, injectable for tests).
// Toolservice layer: no Qt, no I/O.
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>

#include "midigenesis/core/json.h"

namespace mg::mcp {

class ToolRegistry;

struct QuotaPolicy {
    bool enabled = true;                      // false: buckets and totals off (the argument bound stays)
    std::size_t maxArgumentBytes = 524288;    // compact JSON of one call's arguments
    std::uint32_t serverPerMinute = 600;      // refill of the server-wide bucket
    std::uint32_t serverBurst = 120;          // its capacity
    std::uint32_t sessionPerMinute = 240;     // refill of each session's bucket
    std::uint32_t sessionBurst = 60;          // its capacity
    std::uint64_t sessionTotal = 5000;        // calls per session lifetime
    Json toJson() const;
};

struct QuotaDecision {
    bool allowed = true;
    std::string code;           // mcp.quota.* when refused
    std::string message;        // full refusal text (starts with the code)
    std::int64_t retryAfterMs = 0;
};

class QuotaTracker {
public:
    using TimePoint = std::chrono::steady_clock::time_point;
    explicit QuotaTracker(QuotaPolicy policy = {});
    const QuotaPolicy& policy() const { return policy_; }

    // Admits or refuses one call. `sessionId` is the open session the call names (nullptr: none). `sessionExists` prunes records
    // of sessions that were closed (bounded bookkeeping). An admitted call consumes one server token and, with a session, one
    // session token and one call of the session total.
    QuotaDecision admit(std::size_t argumentBytes, const std::string* sessionId, TimePoint now,
                        const std::function<bool(const std::string&)>& sessionExists = {});

    struct SessionView {
        std::uint64_t callsUsed = 0;
        std::uint64_t callsRemaining = 0;
        std::uint32_t tokensAvailable = 0;
    };
    SessionView session(const std::string& sessionId, TimePoint now) const;  // a session without calls has full buckets
    std::uint32_t serverTokens(TimePoint now) const;
    std::size_t trackedSessions() const { return sessions_.size(); }

private:
    struct Bucket {
        std::int64_t micro = 0;  // tokens * 1e6
        TimePoint last{};
        bool started = false;
    };
    struct SessionState {
        Bucket bucket;
        std::uint64_t calls = 0;
    };
    static std::int64_t level(const Bucket& b, std::uint32_t perMinute, std::uint32_t burst, TimePoint now);
    static std::int64_t retryMs(std::int64_t micro, std::uint32_t perMinute);

    QuotaPolicy policy_;
    Bucket server_;
    std::map<std::string, SessionState, std::less<>> sessions_;
};

void registerQuotaTools(ToolRegistry& r);  // workspace.quota (read only, workspace.session)

}  // namespace mg::mcp
