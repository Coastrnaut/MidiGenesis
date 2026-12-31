#pragma once
// Provider pauses (MG-493). Contract: specs/493-mg-493-provider-failover-policy/contracts/failover-policy.md.
// A rate-limit, spend-limit or overload answer pauses the work (mg::ai::decideFailover). The pause is stored in the
// workspace as an event (`provider.paused`, subject = the MG-485 attempt id) and stays pending - also across restart -
// until the musician resolves it (`provider.pause_resolved`). Only a user may resolve, once. "Wait and retry" reserves
// a NEW attempt in the MG-485 ledger (visible and counted; refused when the budget is exhausted, the pause then stays
// pending); "switch provider" needs a different provider profile and a confirmation that the host's consent check for
// it succeeded; "continue offline" and "cancel" store only the resolution. Nothing here sends a request. Event
// payloads hold codes, ids and fixed text only. Part of mg_core: no Qt, no network.
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/failover_policy.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/core/result.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

namespace mg::ws {

class WriterQueue;

struct PendingPause {
    ProviderAttemptId attempt;
    mg::ai::PauseReason reason = mg::ai::PauseReason::RateLimited;
    std::string failureCode;
    int httpStatus = 0;
    int retryAfterMs = -1;
    std::vector<mg::ai::PauseChoice> choices;
    UtcTime pausedAt;
};

struct PauseResolution {
    mg::ai::PauseChoice choice = mg::ai::PauseChoice::Cancel;
    std::string targetProfile;      // SwitchProvider: the other provider profile id
    bool consentConfirmed = false;  // SwitchProvider: the host's MG-486 consent check for the target succeeded
    mg::ai::PriceTable prices{};    // WaitAndRetry: the prices of today (MG-5239)
};

struct PauseOutcome {
    mg::ai::PauseChoice choice = mg::ai::PauseChoice::Cancel;
    std::optional<ProviderAttemptRecord> newAttempt;  // WaitAndRetry: the new reserved attempt
};

class ProviderPauseLog {
public:
    using Clock = std::function<UtcTime()>;
    explicit ProviderPauseLog(WorkspaceStore& store, IdGenerator& ids = processIdGenerator(), Clock clock = {});

    // Errors: ws.pause.reason (decision is not a pause), ws.pause.attempt (unknown attempt), ws.pause.exists, ws.store.*.
    Status record(const ProviderAttemptId& attempt, const mg::ai::FailoverDecision& decision, const mg::ai::ProviderFailure& failure);
    Result<std::vector<PendingPause>> pending();  // oldest first
    // Errors: ws.pause.not_authorized (not a user), ws.pause.missing, ws.pause.resolved, ws.pause.choice (not offered),
    // ws.pause.profile, ws.pause.consent, ws.pause.price (WaitAndRetry without today's price), and MG-485 ledger errors for
    // WaitAndRetry (e.g. ws.budget.exceeded). WaitAndRetry reserves the higher of the old amount and today's (MG-5239).
    Result<PauseOutcome> resolve(const ProviderAttemptId& attempt, const PauseResolution& resolution, const Actor& caller);

private:
    UtcTime now() const;
    WorkspaceStore* store_;
    IdGenerator* ids_;
    Clock clock_;
};

class ProviderPausePort {
public:
    virtual ~ProviderPausePort() = default;
    virtual Status record(const ProviderAttemptId& attempt, const mg::ai::FailoverDecision& decision,
                          const mg::ai::ProviderFailure& failure) = 0;
};

class DirectPausePort final : public ProviderPausePort {
public:
    explicit DirectPausePort(WorkspaceStore& store) : log_(store) {}
    Status record(const ProviderAttemptId& a, const mg::ai::FailoverDecision& d, const mg::ai::ProviderFailure& f) override {
        return log_.record(a, d, f);
    }

private:
    ProviderPauseLog log_;
};

// Runs each record as a writer-queue job and waits for it. Not callable from a job.
class QueuedPausePort final : public ProviderPausePort {
public:
    explicit QueuedPausePort(WriterQueue& queue) : queue_(queue) {}
    Status record(const ProviderAttemptId& a, const mg::ai::FailoverDecision& d, const mg::ai::ProviderFailure& f) override;

private:
    WriterQueue& queue_;
};

// ModelProvider decorator applying the policy: a paused failure is returned with retryable = false (so no layer
// retries it) and the choices appended to its message; it is recorded when a port and an attempt id exist. Other
// results pass through unchanged. It never calls another provider and never changes accounts.
class FailoverPolicyProvider : public mg::ai::ModelProvider {
public:
    using AttemptSource = std::function<std::optional<ProviderAttemptId>()>;
    using KeyFileActive = std::function<bool()>;
    FailoverPolicyProvider(mg::ai::ModelProvider& inner, ProviderPausePort* port, AttemptSource attempts = {}, KeyFileActive keyFile = {});
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return inner_.isMock(); }
    mg::ai::ProviderCapabilities capabilities() const override { return inner_.capabilities(); }
    mg::ai::StructuredResponse send(const mg::ai::StructuredRequest& req) override;
    void cancel() override { inner_.cancel(); }
    void resetCancel() override { inner_.resetCancel(); }  // MG-832
    bool sharesTrackNames() const override { return inner_.sharesTrackNames(); }
    const std::optional<mg::ai::FailoverDecision>& lastDecision() const { return last_; }
    std::optional<Error> lastRecordError() const { return recordError_; }

private:
    mg::ai::ModelProvider& inner_;
    ProviderPausePort* port_;
    AttemptSource attempts_;
    KeyFileActive keyFile_;
    std::optional<mg::ai::FailoverDecision> last_;
    std::optional<Error> recordError_;
};

}  // namespace mg::ws
