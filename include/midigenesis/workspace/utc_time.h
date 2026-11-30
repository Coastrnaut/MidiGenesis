#pragma once
// Durable UTC timestamps for the workspace (MG-318). Contract: specs/318-mg-318-stable-workspace-identity/contracts/
// identity-api.md. Milliseconds since 1970-01-01T00:00:00.000Z, one text form "YYYY-MM-DDTHH:MM:SS.mmmZ", range
// 1970-01-01..9999-12-31. No time zones, no locale. Part of mg_core: no Qt, no network.
#include <compare>
#include <cstdint>
#include <string>
#include <string_view>

#include "midigenesis/core/result.h"

namespace mg::ws {

struct UtcTime {
    std::int64_t ms = 0;
    auto operator<=>(const UtcTime&) const = default;
};

inline constexpr std::int64_t kMaxUtcMs = 253402300799999;  // 9999-12-31T23:59:59.999Z

// Precondition 0 <= t.ms <= kMaxUtcMs (values outside are clamped).
std::string formatUtc(UtcTime t);
// Exact form only. Errors: ws.time.syntax (shape), ws.time.offset (a numeric offset instead of 'Z'),
// ws.time.range (impossible date/time or outside 1970..9999).
Result<UtcTime> parseUtc(std::string_view text);
// Current system time in UTC, clamped to the supported range.
UtcTime utcNow();

}  // namespace mg::ws
