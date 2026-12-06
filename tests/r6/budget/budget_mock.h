#pragma once
// MG-678 (R6-045): shared mock pieces for the budget tests: a scripted provider of ok replies with reported usage, a
// fake clock (no real waits) and labelled requests. Qt-free, offline, 0 USD.
#include <atomic>
#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/ai/budget.h"

namespace mg::r6budget {

inline ai::StructuredResponse okReply(std::int64_t in = 100, std::int64_t out = 50) {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = "{}";
    r.model = "mock-model";
    r.isMock = true;
    r.usage.inputTokens = in;
    r.usage.outputTokens = out;
    r.usage.reported = true;
    return r;
}

inline ai::StructuredResponse failReply(ai::ProviderFailure f) {
    ai::StructuredResponse r;
    r.ok = false;
    r.isMock = true;
    r.failure = std::move(f);
    return r;
}

inline ai::ProviderCapabilities caps() { return ai::offlineCapabilities(); }

inline ai::StructuredRequest request(const std::string& role, int maxTokens = 64) {
    ai::StructuredRequest q;
    q.model = "mock-model";
    q.turns.push_back({"user", "compose"});
    q.maxTokens = maxTokens;
    q.role = role;
    return q;
}

inline ai::PriceTable prices() {
    ai::PriceTable t;
    ai::ModelPrice p;
    p.model = "mock-model";
    p.inputPerMTok = 3.0;
    p.outputPerMTok = 15.0;
    (void)t.set(p);
    return t;
}

class FakeClock : public ai::BudgetClock {
public:
    std::int64_t nowMs() override { return now_; }
    bool sleepMs(std::int64_t ms, const std::atomic<bool>& cancel) override {
        if (cancel) return false;
        now_ += ms;
        slept_ += ms;
        return true;
    }
    std::int64_t slept() const { return slept_; }

private:
    std::int64_t now_ = 1000;
    std::int64_t slept_ = 0;
};

}  // namespace mg::r6budget
