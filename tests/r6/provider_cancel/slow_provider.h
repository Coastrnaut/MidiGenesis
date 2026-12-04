#pragma once
// MG-832 (R6-256): scripted slow provider for the provider-cancel tests. Qt-free, no network, 0 USD. Each send blocks
// until the test releases it, the provider is cancelled, or `holdMs` elapses (then it answers ok). Like the real
// adapters it keeps a sticky cancel flag that only resetCancel() clears, and refuses a send while the flag is set
// ("cancelled before request"). It counts sends (requests that reached it), cancels and resets; every answer is
// labelled mock.
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <string>

#include "midigenesis/ai/provider.h"

namespace mg::r6test {

inline ai::ProviderCapabilities slowCaps() {
    auto c = ai::claudeCapabilities();
    c.kind = ai::ProviderKind::Mock;
    c.remote = false;
    c.requiresConsent = false;
    c.requiresCredential = false;
    c.toolUse = false;  // single-request role path
    return c;
}

class SlowScriptedProvider : public ai::ModelProvider {
public:
    explicit SlowScriptedProvider(std::int64_t holdMs, std::string answer = R"({"commentary":"Symbolic findings summarized."})")
        : holdMs_(holdMs), answer_(std::move(answer)) {}
    std::string name() const override { return "slow-scripted"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return slowCaps(); }

    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        if (cancelled_.load())
            return ai::failedResponse(*this, ai::makeFailure(ai::FailureKind::Cancelled, "provider.cancelled", "cancelled before request"));
        std::unique_lock lock(m_);
        ++sends_;
        inFlight_ = true;
        cv_.notify_all();
        const bool woke = cv_.wait_for(lock, std::chrono::milliseconds(holdMs_), [&] { return released_ || cancelled_.load(); });
        inFlight_ = false;
        const bool wasCancelled = cancelled_.load();
        released_ = false;
        (void)woke;
        if (wasCancelled)  // stopped in flight: sent, outcome unknown (counted as sent by the budget layer)
            return ai::failedResponse(*this, ai::makeFailure(ai::FailureKind::Cancelled, "provider.cancelled", "cancelled while waiting for the answer"));
        ai::StructuredResponse r;
        r.ok = true;
        r.isMock = true;
        r.providerName = name();
        r.providerKind = ai::ProviderKind::Mock;
        r.model = "slow-model";
        r.text = answer_;
        r.stopReason = ai::StopReason::EndTurn;
        r.usage.reported = true;
        r.usage.inputTokens = 100;
        r.usage.outputTokens = 20;
        return r;
    }
    void cancel() override {
        std::lock_guard lock(m_);
        cancelled_ = true;
        ++cancels_;
        cv_.notify_all();
    }
    void resetCancel() override {
        cancelled_ = false;
        ++resets_;
    }

    // Test controls.
    void release() {
        std::lock_guard lock(m_);
        released_ = true;
        cv_.notify_all();
    }
    bool waitInFlight(std::int64_t ms) {
        std::unique_lock lock(m_);
        return cv_.wait_for(lock, std::chrono::milliseconds(ms), [&] { return inFlight_; });
    }
    int sends() const { std::lock_guard lock(m_); return sends_; }
    int cancels() const { std::lock_guard lock(m_); return cancels_; }
    int resets() const { return resets_.load(); }
    bool cancelFlag() const { return cancelled_.load(); }

private:
    std::int64_t holdMs_;
    std::string answer_;
    mutable std::mutex m_;
    std::condition_variable cv_;
    std::atomic<bool> cancelled_{false};
    std::atomic<int> resets_{0};
    bool released_ = false;
    bool inFlight_ = false;
    int sends_ = 0;
    int cancels_ = 0;
};

// A plain forwarding decorator (like the audit and privacy layers): forwards cancel and resetCancel.
class ForwardingDecorator : public ai::ModelProvider {
public:
    explicit ForwardingDecorator(ai::ModelProvider& inner) : inner_(inner) {}
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return inner_.isMock(); }
    ai::ProviderCapabilities capabilities() const override { return inner_.capabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& r) override { return inner_.send(r); }
    void cancel() override { inner_.cancel(); }
    void resetCancel() override { inner_.resetCancel(); }

private:
    ai::ModelProvider& inner_;
};

inline ai::StructuredRequest slowRequest() {
    ai::StructuredRequest r;
    r.model = "slow-model";
    r.system = "Answer with a JSON object.";
    ai::ChatTurn t;
    t.role = "user";
    t.text = "Summarize the symbolic findings.";
    r.turns.push_back(t);
    r.maxTokens = 64;
    return r;
}

}  // namespace mg::r6test
