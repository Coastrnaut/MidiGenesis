// Durable UTC timestamps (MG-318).
#include "midigenesis/workspace/utc_time.h"

#include <algorithm>
#include <chrono>
#include <cstdio>

namespace mg::ws {
namespace {

constexpr std::int64_t kMsPerDay = 86400000;

bool isLeap(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }

int daysInMonth(int y, int m) {
    static constexpr int kDays[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return m == 2 && isLeap(y) ? 29 : kDays[m - 1];
}

// Days since 1970-01-01 for a proleptic Gregorian date (year >= 1970), by whole years then months.
std::int64_t daysFromDate(int y, int m, int d) {
    // Whole 400-year cycles are 146097 days; count remaining years individually (bounded: < 400 iterations).
    std::int64_t days = 0;
    int year = 1970;
    const int cycles = (y - year) / 400;
    days += static_cast<std::int64_t>(cycles) * 146097;
    year += cycles * 400;
    for (; year < y; ++year) days += isLeap(year) ? 366 : 365;
    for (int mm = 1; mm < m; ++mm) days += daysInMonth(y, mm);
    return days + (d - 1);
}

void dateFromDays(std::int64_t days, int& y, int& m, int& d) {
    y = 1970;
    const std::int64_t cycles = days / 146097;
    y += static_cast<int>(cycles) * 400;
    days -= cycles * 146097;
    for (;;) {
        const int len = isLeap(y) ? 366 : 365;
        if (days < len) break;
        days -= len;
        ++y;
    }
    m = 1;
    for (;;) {
        const int len = daysInMonth(y, m);
        if (days < len) break;
        days -= len;
        ++m;
    }
    d = static_cast<int>(days) + 1;
}

bool digits(std::string_view s, std::size_t pos, std::size_t n, int& out) {
    out = 0;
    for (std::size_t i = 0; i < n; ++i) {
        const char c = s[pos + i];
        if (c < '0' || c > '9') return false;
        out = out * 10 + (c - '0');
    }
    return true;
}

}  // namespace

std::string formatUtc(UtcTime t) {
    const std::int64_t ms = std::clamp<std::int64_t>(t.ms, 0, kMaxUtcMs);
    const std::int64_t days = ms / kMsPerDay;
    std::int64_t rem = ms % kMsPerDay;
    int y = 0, m = 0, d = 0;
    dateFromDays(days, y, m, d);
    const int hh = static_cast<int>(rem / 3600000);
    rem %= 3600000;
    const int mi = static_cast<int>(rem / 60000);
    rem %= 60000;
    const int ss = static_cast<int>(rem / 1000);
    const int mmm = static_cast<int>(rem % 1000);
    char buf[64];  // GCC assumes any int for the year, month and day (47 bytes at most)
    std::snprintf(buf, sizeof buf, "%04d-%02d-%02dT%02d:%02d:%02d.%03dZ", y, m, d, hh, mi, ss, mmm);
    return buf;
}

Result<UtcTime> parseUtc(std::string_view s) {
    // 0123456789012345678901234
    // YYYY-MM-DDTHH:MM:SS.mmmZ  (24 characters)
    auto syntax = [] { return Result<UtcTime>::fail("ws.time.syntax", "expected YYYY-MM-DDTHH:MM:SS.mmmZ (UTC)"); };
    if (s.size() >= 24 && s.size() <= 29 && s.size() != 24 && (s[23] == '+' || s[23] == '-'))
        return Result<UtcTime>::fail("ws.time.offset", "only UTC ('Z') timestamps are accepted");
    if (s.size() != 24) return syntax();
    if (s[4] != '-' || s[7] != '-' || s[10] != 'T' || s[13] != ':' || s[16] != ':' || s[19] != '.' || s[23] != 'Z')
        return syntax();
    int y = 0, mo = 0, d = 0, hh = 0, mi = 0, ss = 0, mmm = 0;
    if (!digits(s, 0, 4, y) || !digits(s, 5, 2, mo) || !digits(s, 8, 2, d) || !digits(s, 11, 2, hh) ||
        !digits(s, 14, 2, mi) || !digits(s, 17, 2, ss) || !digits(s, 20, 3, mmm))
        return syntax();
    if (y < 1970 || mo < 1 || mo > 12 || d < 1 || d > daysInMonth(y, mo) || hh > 23 || mi > 59 || ss > 59)
        return Result<UtcTime>::fail("ws.time.range", "date or time out of range (1970-01-01..9999-12-31, no leap seconds)");
    const std::int64_t ms = daysFromDate(y, mo, d) * kMsPerDay + hh * 3600000LL + mi * 60000LL + ss * 1000LL + mmm;
    return UtcTime{ms};
}

UtcTime utcNow() {
    const auto now = std::chrono::time_point_cast<std::chrono::milliseconds>(std::chrono::system_clock::now());
    return UtcTime{std::clamp<std::int64_t>(now.time_since_epoch().count(), 0, kMaxUtcMs)};
}

}  // namespace mg::ws
