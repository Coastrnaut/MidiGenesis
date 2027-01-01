#pragma once
// MG-1369: what a provider says about its limits in the headers of an answer, and the book in which the program keeps it for as
// long as it runs. The budget layer waits by it (BudgetLimits::paceFromHeaders). Qt-free. Nothing of it is ever sent, stored or
// shown as model text.
#include <cstdint>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

namespace mg::ai {

struct RateLimitReading {
    std::optional<std::int64_t> requestsRemaining;  // >= 0
    std::optional<std::int64_t> requestsResetInMs;  // >= 0; a time that has passed reads as 0
    std::optional<std::int64_t> tokensRemaining;
    std::optional<std::int64_t> tokensResetInMs;
    std::vector<std::string> unreadable;  // names of the headers whose value can't be read
    std::string place;                    // the address, key and model it is for, as one hash (qt::rateLimitPlace); empty: not known
};

// `headers` has lower-case names. Claude: anthropic-ratelimit-requests-remaining and -requests-reset (a time), -tokens-... (the
// -input-tokens-... pair only when that pair is absent). Compatible servers: x-ratelimit-remaining-requests, -reset-requests (a
// duration: "250ms", "1s", "6m0s", or seconds as a number), -remaining-tokens, -reset-tokens. Times are counted from nowUtcMs,
// fractions of a second included and rounded up. Empty when none of them is there.
std::optional<RateLimitReading> parseRateLimitHeaders(const std::map<std::string, std::string>& headers, std::int64_t nowUtcMs);
std::optional<std::int64_t> parseRateLimitDuration(const std::string& text);  // in ms, rounded up; empty when unreadable

// The last reading of each place. Thread-safe.
class RateLimitBook {
public:
    struct Entry {
        RateLimitReading reading;
        std::int64_t atMs = 0;    // on the clock of the budget layer
        bool noHeaders = false;   // answers came, none with such headers
    };
    void put(const std::string& place, RateLimitReading reading, std::int64_t atMs);
    void noHeaders(const std::string& place);  // an earlier reading stays
    std::optional<Entry> get(const std::string& place) const;

private:
    mutable std::mutex m_;
    std::map<std::string, Entry> entries_;
};

}  // namespace mg::ai
