// MG-1369: the rate-limit headers of an answer (rate_limit.h).
#include "midigenesis/ai/rate_limit.h"

#include <cmath>
#include <utility>

#include "midigenesis/ai/claude_connect.h"

namespace mg::ai {
namespace {
bool digit(char c) { return c >= '0' && c <= '9'; }
std::string trimmed(const std::string& s) {
    const auto a = s.find_first_not_of(" \t"), b = s.find_last_not_of(" \t");
    return a == std::string::npos ? std::string() : s.substr(a, b - a + 1);
}
std::optional<std::int64_t> count(const std::string& text) {
    const std::string t = trimmed(text);
    if (t.empty() || t.size() > 18) return std::nullopt;
    std::int64_t n = 0;
    for (const char c : t) {
        if (!digit(c)) return std::nullopt;
        n = n * 10 + (c - '0');
    }
    return n;
}
// Digits with at most one point, whatever the computer's own number format is.
std::optional<double> decimal(const std::string& t) {
    double v = 0, unit = 1;
    bool point = false, any = false;
    for (const char c : t) {
        if (c == '.' && !point) {
            point = true;
            continue;
        }
        if (!digit(c)) return std::nullopt;
        any = true;
        v = v * 10 + (c - '0');
        if (point) unit *= 10;
    }
    return any ? std::optional<double>(v / unit) : std::nullopt;
}
std::optional<std::int64_t> wholeMs(double ms) {
    if (!(ms >= 0) || ms > 1e12) return std::nullopt;
    return static_cast<std::int64_t>(std::ceil(ms - 1e-6));
}
// The fraction behind the whole second of a time that parseRfc3339 could read, in ms, rounded up.
std::int64_t fractionMs(const std::string& t) {
    if (t.size() < 20 || t[19] != '.') return 0;
    std::size_t end = 20;
    while (end < t.size() && digit(t[end])) ++end;
    const auto part = decimal("0" + t.substr(19, end - 19));
    return part ? static_cast<std::int64_t>(std::ceil(*part * 1000 - 1e-6)) : 0;
}
}  // namespace

std::optional<std::int64_t> parseRateLimitDuration(const std::string& text) {
    const std::string t = trimmed(text);
    if (t.empty() || t.size() > 32) return std::nullopt;
    if (const auto seconds = decimal(t)) return wholeMs(*seconds * 1000);
    double ms = 0;
    for (std::size_t i = 0; i < t.size();) {
        std::size_t number = i;
        while (number < t.size() && (digit(t[number]) || t[number] == '.')) ++number;
        std::size_t end = number;
        while (end < t.size() && t[end] >= 'a' && t[end] <= 'z') ++end;
        const auto v = decimal(t.substr(i, number - i));
        const std::string unit = t.substr(number, end - number);
        const double each = unit == "h" ? 3600000 : unit == "m" ? 60000 : unit == "s" ? 1000 : unit == "ms" ? 1 : 0;
        if (!v || each == 0) return std::nullopt;
        ms += *v * each;
        i = end;
    }
    return wholeMs(ms);
}

std::optional<RateLimitReading> parseRateLimitHeaders(const std::map<std::string, std::string>& headers, std::int64_t nowUtcMs) {
    RateLimitReading r;
    bool seen = false;
    const auto has = [&](const char* name) { return headers.count(name) > 0; };
    const auto take = [&](const char* name, std::optional<std::int64_t>& into, const auto& parse) {
        const auto it = headers.find(name);
        if (it == headers.end()) return;
        seen = true;
        into = parse(it->second);
        if (!into) r.unreadable.push_back(name);
    };
    const auto time = [&](const std::string& text) -> std::optional<std::int64_t> {
        const std::string t = trimmed(text);
        const std::int64_t seconds = parseRfc3339(t);
        if (seconds <= 0) return std::nullopt;
        const std::int64_t in = seconds * 1000 + fractionMs(t) - nowUtcMs;
        return in < 0 ? 0 : in;
    };
    take("anthropic-ratelimit-requests-remaining", r.requestsRemaining, count);
    take("anthropic-ratelimit-requests-reset", r.requestsResetInMs, time);
    if (has("anthropic-ratelimit-tokens-remaining") || has("anthropic-ratelimit-tokens-reset")) {
        take("anthropic-ratelimit-tokens-remaining", r.tokensRemaining, count);
        take("anthropic-ratelimit-tokens-reset", r.tokensResetInMs, time);
    } else {
        take("anthropic-ratelimit-input-tokens-remaining", r.tokensRemaining, count);
        take("anthropic-ratelimit-input-tokens-reset", r.tokensResetInMs, time);
    }
    if (!seen) {
        take("x-ratelimit-remaining-requests", r.requestsRemaining, count);
        take("x-ratelimit-reset-requests", r.requestsResetInMs, parseRateLimitDuration);
        take("x-ratelimit-remaining-tokens", r.tokensRemaining, count);
        take("x-ratelimit-reset-tokens", r.tokensResetInMs, parseRateLimitDuration);
    }
    if (!seen) return std::nullopt;
    return r;
}

void RateLimitBook::put(const std::string& place, RateLimitReading reading, std::int64_t atMs) {
    std::lock_guard lock(m_);
    entries_[place] = Entry{std::move(reading), atMs, false};
}

void RateLimitBook::noHeaders(const std::string& place) {
    std::lock_guard lock(m_);
    if (entries_.count(place) == 0) entries_[place] = Entry{{}, 0, true};
}

std::optional<RateLimitBook::Entry> RateLimitBook::get(const std::string& place) const {
    std::lock_guard lock(m_);
    const auto it = entries_.find(place);
    return it == entries_.end() ? std::nullopt : std::optional<Entry>(it->second);
}

}  // namespace mg::ai
