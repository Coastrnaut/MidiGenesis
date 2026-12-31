#pragma once
// Unified provider factory (MG-482). The only production code that constructs the Claude Messages and
// OpenAI-compatible adapters (enforced by `mg_repo_check architecture` rule provider-adapter-factory-only, ADR 0007). Every
// chain it builds composes, outermost first:
//
//   validation -> audit (MG-180) -> [persistent audit (MG-490, when bound)] -> privacy (MG-179) -> budget (MG-176) -> [failover policy (MG-493, when bound)] ->
//   [persistent budget (MG-485, when bound)] ->
//   consent gate (MG-171, when a store is
//   given) -> account failover (key-file accounts, Claude only; 401/403 only) -> optional inner guard -> adapter
//
// and the adapter's single guarded transport applies the MG-139/MG-170 endpoint policy. Building a chain performs no
// I/O and opens no connection. An adapter that requires consent is refused (factory.consent_missing) unless a consent
// gate (store + request) or an embedded consent check in its configuration is present. Whether consent is required is
// decided by the single MG-486 rule (mg::ai::consentRequired): loopback local endpoints need none under the default
// "exempt" loopback policy (MG-171) and need it under "require"; status-check entry points get no exemption. Chains
// built on a worker thread use the embedded check because ConsentStore is GUI-thread only.
#include <QtGlobal>
#include <atomic>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/ai/ai.h"
#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/call_identity.h"
#include "midigenesis/ai/key_ring.h"
#include "midigenesis/ai/keyfile.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/ai/response_isolation.h"
#include "midigenesis/ai/send_report.h"
#include "midigenesis/core/result.h"
#include "midigenesis/qt/claude.h"
#include "midigenesis/qt/claude_cli.h"
#include "midigenesis/qt/consent.h"
#include "midigenesis/qt/llm.h"
#include "midigenesis/workspace/provider_audit.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/provider_pause.h"
#include "midigenesis/qt/payload.h"

namespace mg::qt {

enum class ProviderEntryPoint {
    StudioComposeClaude,
    StudioComposeLocal,
    ComposerSession,       // MG-221; the orchestration coordinator receives this chain
    ProviderStudioCheck,   // MG-292
    ModelsConnectionTest,
    SmokeTool,             // MG-181 developer tool (tests/tools)
    HybridRunTool,         // MG-128 developer tool (tests/tools)
    PairwiseJudge,         // MG-631 two-order pairwise judge (orch::PairwiseJudge receives this chain)
    Test,
    ExperimentCli,         // MG-1208: experiment lanes started with --backend cli; the only non-test entry for the CLI (Q2)
    StudioCliCritic,       // MG-1196 T011: `studio critique s5a` in midigenesis_ws; local:qwen on loopback only
    StudioClaudeCli,       // MG-3588: the studio's opt-in, announced Claude Code CLI route (owner amendment 2026-12-13)
    StudioVerbApi,         // MG-3655: the studio's Claude API route for the AI verbs (studio_verb_api), beside the CLI route
};
std::string entryPointName(ProviderEntryPoint e);  // snake_case, stable

// What the adapter builder receives: exactly one of `claude` / `local` / `claudeCli` is non-null.
struct AdapterSpec {
    mg::ai::ProviderKind kind = mg::ai::ProviderKind::Offline;
    const ClaudeConfig* claude = nullptr;
    const LlmEndpointConfig* local = nullptr;
    const ClaudeCodeCliConfig* claudeCli = nullptr;  // MG-1208
};
using AdapterBuilder = std::function<std::unique_ptr<mg::ai::ModelProvider>(const AdapterSpec&)>;
// Wraps the adapter directly (e.g. the smoke tool's scope guard); must return a provider that forwards to `adapter`.
using InnerGuard = std::function<std::unique_ptr<mg::ai::ModelProvider>(mg::ai::ModelProvider& adapter)>;

// MG-494: who retries a failed request. Pipeline = the MG-176/MG-177 in-memory loop of the "budget" layer (as configured
// by `budget`); DurablePolicy = the MG-372 retry policy, where every retry is a new, recorded journal attempt - the
// chain then makes exactly one call per send (zero automatic retries, an empty MG-177 policy), so retries are never
// doubled. A DurablePolicy chain whose `budget` asks for automatic retries is refused (factory.retry_owner).
enum class RetryOwner { Pipeline, DurablePolicy };
std::string retryOwnerName(RetryOwner o);  // pipeline | durable_policy

struct ProviderChainOptions {
    ProviderEntryPoint entry = ProviderEntryPoint::Test;
    RetryOwner retryOwner = RetryOwner::Pipeline;  // MG-494
    std::optional<ClaudeConfig> claude;      // exactly one of claude / local / claudeCli
    std::optional<LlmEndpointConfig> local;
    // MG-2335: the person's current network settings, judged before every request; copied into the chosen claude/local
    // config when that config has none (empty = only the settings the work started with).
    NetworkSettingsSource liveNetwork;
    // MG-1208: the Claude Code CLI backend: allowed only for the experiment_cli, studio_claude_cli (MG-3588) and test
    // entry points (factory.cli_entry), never with keyRing, accounts or payloadApproval (factory.cli_options); provider
    // kind Claude; not billable per token (owner Q3). Consent comes from its embedded check or the consent gate.
    std::optional<ClaudeCodeCliConfig> claudeCli;
    // MG-171 consent gate: both or neither. Must be used on the thread that owns the store.
    ConsentStore* consentStore = nullptr;
    std::optional<ConsentRequest> consentRequest;
    // MG-179: nullopt -> defaultPrivacyPolicy().
    std::optional<mg::ai::PrivacyPolicy> privacy;
    // MG-176: nullopt -> unlimited, ledger only, no automatic rate-limit retry.
    std::optional<mg::ai::BudgetLimits> budget;
    // MG-4822: after a rate limit the chain keeps its next request back until the wait that the provider named has passed
    // (MG-1363's RetryPolicy::holdNextAfterRateLimit; at most maxRetryWaitMs, else budget.rate_limit_wait). Nothing is resent.
    // Useful only for a chain that sends more than one request.
    bool holdNextAfterRateLimit = false;
    // MG-4354: the count the limits are checked against, shared by every chain that is given it, also at the same time.
    std::shared_ptr<mg::ai::SpendCount> spendCount;
    mg::ai::PriceTable prices;
    mg::ai::OverCapApprover approver;
    // RP-179 C12-R1: the person's recorded approval (Provider studio, "Send to a billable model without a price") to
    // send to a billable model that has no complete price in `prices`. The chain is billable when its adapter is not a
    // mock and its destination is not loopback (Claude at a non-loopback base URL, or a non-loopback compatible
    // endpoint); without this approval such a request is refused before sending with budget.price_missing.
    bool unpricedApproved = false;
    std::function<std::string()> accountLabel;
    // MG-1337: the per-request cost record sink of the budget layer (real_validation --spend-records); empty = no record.
    mg::ai::SpendRecorder spendRecorder;
    // Key-file account failover (Claude only).
    std::shared_ptr<mg::ai::AccountPool> accounts;
    mg::ai::AccountFailoverProvider::NoticeSink accountNotices;
    // MG-871: multi-key Claude key ring (Claude only; never together with key-file `accounts`). Layer "key_ring" at the
    // account-failover position: reserves each request's worst case against the active key and the combined cap,
    // makes at most one call, and rolls over (announced, recorded) only on a key's own cap or a credit-exhausted
    // refusal. The adapter's credential source must read the session's active label (makeKeyRingCredentialSource).
    std::shared_ptr<mg::ai::KeyRingSession> keyRing;
    // MG-180: null -> the chain keeps its own hash-only audit. A supplied audit must outlive the chain.
    mg::ai::SessionAudit* audit = nullptr;
    bool auditTranscript = false;
    InnerGuard innerGuard;
    // MG-487: when set, every transmission needs an approval armed from this chain's previewPayload(); the adapter
    // checks the exact body digest and URL immediately before sending (payload.not_approved / payload.mismatch).
    std::shared_ptr<PayloadApproval> payloadApproval;
    // MG-489: response isolation limits for this chain (nullopt -> the defaults). Never disabled: limits out of range
    // fail the build with isolation.invalid_limits.
    std::optional<mg::ai::IsolationLimits> isolation;
    // MG-485: workspace provider budget. When set, layer "persistent_budget" sits directly below "budget": every
    // attempt (each retry included) is durably reserved against the session/role budget before it can be sent, and
    // settled with its outcome. The port must outlive the chain (it is shared).
    struct PersistentBudget {
        std::shared_ptr<mg::ws::ProviderBudgetPort> port;
        std::string sessionLabel;
        std::string role;
        std::string providerProfile;
        // MG-4650: the person's limits against what the song used in all its studio windows; bound only for a destination
        // that is paid per request (a model on this computer goes as before).
        std::optional<mg::ws::SongSpan> span;
        // FR-014 (ruling 480): the start of the song's count, read from the person's settings before every reservation.
        std::function<mg::Result<std::optional<mg::ws::UtcTime>>()> countFrom;
    };
    std::optional<PersistentBudget> persistentBudget;
    // MG-4650 (finding 12): whether the song shown in the window is read-only there now, asked before every request to a
    // destination paid per request (BudgetedProvider::setSongReadOnlyNow). Empty: not asked (the connection test, Check status).
    std::function<bool()> songReadOnlyNow;
    // MG-490: workspace audit. When set, layer "persistent_audit" sits directly inside "audit" and appends one
    // transcript-free row per exchange (with the MG-485 attempt id when "persistent_budget" is also bound).
    struct PersistentAudit {
        std::shared_ptr<mg::ws::ProviderAuditPort> port;
        std::string sessionLabel;
        std::string role;
        std::string providerProfile;
        // MG-4207: called after each recorded row with its seq, the exchange as the audit layer saw it (above the
        // privacy layer: not yet redacted) and the chain's privacy policy, so the caller can keep a redacted transcript.
        std::function<void(std::int64_t seq, const mg::ai::StructuredRequest&, const mg::ai::StructuredResponse&,
                            const mg::ai::PrivacyPolicy&)>
            onRecorded;
    };
    std::optional<PersistentAudit> persistentAudit;
    // MG-493: provider failover policy. When set, layer "failover_policy" sits between "budget" and "persistent_budget":
    // rate-limit, spend-limit and overload failures are returned not retryable (no automatic retry, no other account,
    // no other provider) and recorded as pending pauses through `port` (may be null) with the MG-485 attempt id.
    struct FailoverPolicy {
        std::shared_ptr<mg::ws::ProviderPausePort> port;
    };
    std::optional<FailoverPolicy> failoverPolicy;
};

// What the observer sees for every built chain: no URL, credential, prompt or e-mail.
struct ChainRecord {
    ProviderEntryPoint entry = ProviderEntryPoint::Test;
    mg::ai::ProviderKind kind = mg::ai::ProviderKind::Offline;
    std::vector<std::string> layers;  // outermost first
    bool mockAdapter = false;
    // MG-486: whether the consent rule (adapter capabilities or mg::ai::consentRequired under the configured policy)
    // requires consent, and what enforces it: "gate" (consent store), "embedded" (configuration check) or "none".
    bool consentRequired = false;
    std::string consentSource = "none";
    bool payloadBound = false;  // MG-487: built with a payload approval
    std::string retryOwner = "pipeline";  // MG-494: pipeline | durable_policy
};

// MG-590: what the optional outcome observer sees around every send of a chain (the studio's connection status): the
// entry point, provider kind, model and, when finished, success or the typed failure (already redacted by the chain).
// No URL, credential, prompt or response text.
struct ChainOutcome {
    ProviderEntryPoint entry = ProviderEntryPoint::Test;
    mg::ai::ProviderKind kind = mg::ai::ProviderKind::Offline;
    bool finished = false;  // false: the send is starting
    bool ok = false;
    bool mockAdapter = false;
    std::string model;
    mg::ai::ProviderFailure failure;
    // MG-1134: set when a sent request's cost could not be recorded in the workspace budget (its worst case stays booked).
    std::optional<mg::ws::UnsettledAttempt> unsettled;
};
using ChainOutcomeObserver = std::function<void(const ChainOutcome&)>;

class ProviderChain : public mg::ai::ModelProvider, public mg::ai::PlanProvider {
public:
    ~ProviderChain() override;
    ProviderChain(const ProviderChain&) = delete;
    ProviderChain& operator=(const ProviderChain&) = delete;

    std::string name() const override;
    bool isMock() const override;
    mg::ai::ProviderCapabilities capabilities() const override;
    mg::ai::StructuredResponse send(const mg::ai::StructuredRequest& req) override;  // never throws
    // MG-4314: what this chain's privacy step would refuse; asks no other layer and sends nothing.
    std::optional<mg::ai::ProviderFailure> refusalBeforeSend(const mg::ai::StructuredRequest& req) const override;
    // MG-4765: the refusal that every request of this chain gets because its model has no price. Sends nothing.
    std::optional<mg::ai::ProviderFailure> priceRefusal() const { return budget_ ? budget_->priceRefusal() : std::nullopt; }
    // MG-4650 (ruling 483): the refusal that every request of this chain gets because the song is open read-only. Sends nothing.
    std::optional<mg::ai::ProviderFailure> readOnlyRefusal() const { return budget_ ? budget_->readOnlyRefusal() : std::nullopt; }
    void cancel() override;
    // MG-832: a cancel stops one request; the send it stopped resets every layer (resetCancel) when it ends.
    void resetCancel() override;
    bool sharesTrackNames() const override { return top_ && top_->sharesTrackNames(); }  // MG-4315
    std::int64_t waitBeforeSendMs() const override;  // MG-4822: asked of the budget layer, the only one that holds a request
    std::int64_t pauseBeforeNextMs() const override;
    // Same semantics as OpenAiCompatibleProvider::complete: the configured model and output limit; on failure the
    // configured model is reported.
    mg::ai::ProviderResponse complete(const std::string& system, const std::string& user) override;
    // MG-4338: what a request holds of a song when it doesn't say so itself, as a plan asked for with complete(). Said by the one who
    // builds the chain. Neither said: refused.
    void stateContent(mg::ai::SongContent content) { statedContent_ = std::move(content); }
    // MG-4883: the last question (StructuredRequest::lastCheck) of every request that brings none of its own, a repair included.
    void stateLastCheck(std::function<mg::Status()> check) { statedLastCheck_ = std::move(check); }

    const std::vector<std::string>& layers() const { return layers_; }
    ProviderEntryPoint entry() const { return entry_; }
    mg::ai::ModelProvider& adapter() { return *adapter_; }
    const mg::ai::BudgetLedger& budgetLedger() const;
    const mg::ai::SessionAudit& audit() const { return *audit_; }
    // Last OpenAI-compatible exchange as measured by the adapter; otherwise the wall time of the last send.
    qint64 adapterElapsedMs() const;
    // MG-487: the exact wire payload this chain would transmit for `req` (same configuration, same privacy policy, same
    // body builder); no I/O, no credential read.
    PayloadPreview previewPayload(const mg::ai::StructuredRequest& req) const;
    // MG-494: the next send uses a ledger attempt reserved beforehand (linked by the request journal) instead of the
    // "persistent_budget" layer reserving again (charged once across both views). Error factory.no_persistent_budget
    // when the chain has no workspace budget binding. reservationFor is the reservation that layer would make.
    Status adoptReservation(const mg::ws::ProviderAttemptId& id);
    Result<mg::ws::ReservationRequest> reservationFor(const mg::ai::StructuredRequest& req) const;
    // MG-1134: the workspace budget attempt whose cost is not recorded yet (empty without a workspace budget), and the
    // repeated try to record it. See PersistentBudgetProvider.
    std::optional<mg::ws::UnsettledAttempt> unsettledAttempt() const;
    Status settlePending();
    RetryOwner retryOwner() const { return retryOwner_; }

private:
    mg::ai::StructuredRequest withCaching(const mg::ai::StructuredRequest& req) const;  // MG-1330
    mg::ws::PersistentBudgetProvider* persistentBudget_ = nullptr;  // MG-494
    RetryOwner retryOwner_ = RetryOwner::Pipeline;
    std::atomic<bool> cancelSeen_{false};  // MG-832
    friend class ProviderFactory;
    ProviderChain() = default;
    ProviderEntryPoint entry_ = ProviderEntryPoint::Test;
    std::string planModel_;
    mg::ai::SongContent statedContent_;
    std::function<mg::Status()> statedLastCheck_;
    int planMaxTokens_ = 1;
    std::string planReasoning_;  // MG-2528: "low" for the studio's song plan on a model server on this computer; else ""
    std::vector<std::string> layers_;
    std::unique_ptr<mg::ai::SessionAudit> ownAudit_;
    std::shared_ptr<mg::ws::ProviderBudgetPort> persistentPort_;  // MG-485; declared before owned_ so it outlives the layers
    std::shared_ptr<mg::ws::ProviderAuditPort> auditPort_;        // MG-490; same lifetime rule
    std::shared_ptr<mg::ws::ProviderPausePort> pausePort_;        // MG-493; same lifetime rule
    std::shared_ptr<mg::ai::CallIdentityLog> identityLog_;        // MG-1228; same lifetime rule
    mg::ws::PersistentAuditProvider* persistentAudit_ = nullptr;

public:
    // MG-490: the persistent audit layer (null when the chain has no workspace audit binding).
    const mg::ws::PersistentAuditProvider* persistentAudit() const { return persistentAudit_; }

private:
    mg::ai::SessionAudit* audit_ = nullptr;
    // Owned layers, innermost first (destroyed in reverse order, outermost first).
    std::vector<std::unique_ptr<mg::ai::ModelProvider>> owned_;
    mg::ai::ModelProvider* adapter_ = nullptr;
    mg::ai::BudgetedProvider* budget_ = nullptr;
    mg::ai::ModelProvider* top_ = nullptr;
    qint64 lastWallMs_ = 0;
    std::optional<ClaudeConfig> claudeCfg_;  // MG-487: the adapter configuration, for previews
    std::optional<LlmEndpointConfig> localCfg_;
    std::optional<ClaudeCodeCliConfig> cliCfg_;  // MG-1208
    mg::ai::PrivacyPolicy policy_;
    ChainOutcomeObserver outcome_;  // MG-590; called on the sending thread
    mg::ai::ProviderKind kind_ = mg::ai::ProviderKind::Offline;
    bool mock_ = false;
    mg::ai::PrivacyFilteredProvider* privacy_ = nullptr;
    std::shared_ptr<mg::ai::SendReport> sendReport_;  // MG-3799: the factory's report
};

class ProviderFactory {
public:
    ProviderFactory() = default;
    // Test seam: replaces real adapter construction; an empty builder restores the real adapters.
    void setAdapterBuilder(AdapterBuilder b);
    // Called once per successfully built chain, under a mutex (build() may run on job threads).
    void setObserver(std::function<void(const ChainRecord&)> o);
    // MG-590: called before and after every send of chains built after this call (on the sending thread; the observer
    // must be thread-safe). Adds no layer and changes nothing that is sent. Empty: no calls.
    void setOutcomeObserver(ChainOutcomeObserver o);
    // MG-1228: the call identity log of every chain built after this call. Layer "call_identity" sits directly around the
    // adapter, so each attempt that reaches it (retries, other keys and accounts included) is recorded before it is sent,
    // and a request refused by an outer layer is not. A record that cannot be written stops the send
    // (identity.write_failed). Empty (the default): no layer.
    void setCallIdentityLog(std::shared_ptr<mg::ai::CallIdentityLog> log);
    // MG-1329: an answer that does not name the pinned model stops every chain of this factory with that pin. The window
    // calls this after a successful Connect; changing or clearing the pin ends the stop by itself.
    void clearPinStops();
    // MG-3799: what every chain of this factory did, per route. Filled after each send.
    const mg::ai::SendReport& sendReport() const { return *sendReport_; }
    // Codes: factory.adapter_config, factory.cli_entry, factory.cli_options (MG-1208), factory.consent_incomplete, factory.consent_missing, factory.accounts_local,
    // factory.adapter_null, budget.invalid_limits, isolation.invalid_limits (MG-489), factory.persistent_budget (MG-485:
    // a binding without a port; factory.persistent_audit for an MG-490 audit binding without a port). No I/O; nothing is sent.
    Result<std::unique_ptr<ProviderChain>> build(ProviderChainOptions o) const;

private:
    mutable std::mutex m_;
    AdapterBuilder builder_;
    std::function<void(const ChainRecord&)> observer_;
    ChainOutcomeObserver outcomeObserver_;
    std::shared_ptr<mg::ai::SendReport> sendReport_ = std::make_shared<mg::ai::SendReport>();  // MG-3799
    std::shared_ptr<mg::ai::CallIdentityLog> identityLog_;  // MG-1228
    mutable std::map<std::string, std::shared_ptr<mg::ai::PinStop>> pinStops_;  // MG-1329: per pinned model id
};

// MG-4650 (FR-007): "<kind>:<MG-483 profile id>" of the provider the chain sends to, or the kind alone when the id can't be
// derived (no model, an address that isn't valid). Attempt and audit rows name it.
std::string chainProfileText(const ProviderChainOptions& o);

}  // namespace mg::qt
