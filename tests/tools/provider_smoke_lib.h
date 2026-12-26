#pragma once
// MG-181 real provider smoke (test tooling, not product code). Runs ONE fixed original brief through the app's own
// provider stack against (a) the real Claude API inside the owner-approved scope and (b) the approved local model on
// loopback (MG-128 settings), composes each accepted plan with the offline engine and compares it with the
// algorithmic baseline on conformance only. The guard rails live here so default CTest can prove them on loopback
// mocks: a hard scope guard (one model listing, at most two plan requests, 2048 output tokens per request, nothing
// after close), the approved model ids, an endpoint gate (HTTPS, exactly the official API host, port 443) and an
// evidence writer that refuses to write key text or the account e-mail. Keys come only from the app's key-file
// loader and are never printed, logged or stored; reasoning text is never read.
#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <QUrl>
#include <atomic>
#include <cstdint>
#include <vector>

#include "hybrid_run_lib.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/core/result.h"
#include "midigenesis/qt/netpolicy.h"

namespace mgsmoke {

inline constexpr int kSmokeEvidenceFormatVersion = 1;
inline constexpr const char* kClaudeApiHost = "api.anthropic.com";
inline constexpr const char* kClaudeApiBase = "https://api.anthropic.com";
inline constexpr const char* kApprovedClaudeModel = "claude-opus-5-5";
inline constexpr const char* kApprovedLocalModel = "qwen/qwen3.8-27b";
inline constexpr int kMaxModelListings = 1;
inline constexpr int kMaxPlanRequests = 2;  // one plan request plus at most one repair turn
inline constexpr int kMaxOutputTokensPerRequest = 2048;

// Owner approvals, verbatim (given in chat on 2026-11-30).
inline constexpr const char* kLocalApprovalQuote = "the owner chose to run MG-128 with their local model";
inline constexpr const char* kClaudeKeyConfirmationQuote = "the keys are compared, they are the same";
inline constexpr const char* kClaudeApprovalQuote = "approved, use opus 5.5";

// The fixed original brief and seed used for both providers.
mghybrid::Brief smokeBrief();

// claude-opus-5-5, or a dated snapshot claude-opus-5-5-YYYYMMDD. Nothing else.
bool isApprovedClaudeModelId(const QString& id);

// HTTPS, host exactly api.anthropic.com, port 443, no user info, path empty or "/", no query or fragment. With
// allowLoopbackMock (tests only) an http://127.0.0.1:<port> base is also admitted. Code smoke.endpoint.
mg::Result<QUrl> validateClaudeBase(const QString& base, bool allowLoopbackMock);
// Approved-remote mode with exactly one allowlist entry: api.anthropic.com:443.
mg::qt::NetworkSettings claudeNetworkSettings();

// Hard request budget for the approved scope. Thread-compatible (the tool is single-threaded).
class ScopeGuard {
public:
    bool takeListing();      // false once kMaxModelListings were taken or after close()
    bool takePlanRequest();  // false once kMaxPlanRequests were taken or after close()
    void close() { closed_ = true; }
    bool closed() const { return closed_; }
    int listings() const { return listings_; }
    int planRequests() const { return plans_; }
    int refusals() const { return refusals_; }

private:
    int listings_ = 0, plans_ = 0, refusals_ = 0;
    bool closed_ = false;
};

// Innermost decorator around the real adapter: every plan request must be admitted by the guard and stay within
// the output cap, otherwise it is refused (codes smoke.scope_exhausted, smoke.output_cap) and nothing is sent.
class ScopedProvider : public mg::ai::ModelProvider {
public:
    ScopedProvider(mg::ai::ModelProvider& inner, ScopeGuard& guard, int maxOutputTokens) : inner_(inner), guard_(guard), cap_(maxOutputTokens) {}
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return inner_.isMock(); }
    mg::ai::ProviderCapabilities capabilities() const override { return inner_.capabilities(); }
    mg::ai::StructuredResponse send(const mg::ai::StructuredRequest& req) override;
    void cancel() override { inner_.cancel(); }

private:
    mg::ai::ModelProvider& inner_;
    ScopeGuard& guard_;
    int cap_;
};

// One model listing (GET <base>/v1/models?limit=100) through the guarded transport (policy, TLS, no redirects,
// size bound). Only data[].id, has_more and the request id are read.
struct ModelListing {
    bool attempted = false;  // false: refused before sending (guard spent, no key, policy)
    bool ok = false;
    int status = 0;
    QStringList ids;
    bool hasMore = false;
    QString requestId;
    QString failureKind;
    QString failureCode;
    QString failure;  // redacted
    qint64 elapsedMs = 0;
};
ModelListing listClaudeModels(const QString& base, const mg::qt::NetworkSettings& net, const QString& key, ScopeGuard& guard,
                              const std::atomic<bool>& cancel);

// One plan request as recorded (no prompt or answer text, hashes only).
struct SendRecord {
    int index = 0;
    qint64 wallMs = 0;
    bool ok = false;
    QString responseModel;
    bool responseModelApproved = false;
    QString requestId;
    QString stopReasonRaw;
    QString stopReason;
    bool usageReported = false;
    qint64 inputTokens = 0, outputTokens = 0, cacheCreationTokens = 0, cacheReadTokens = 0, reasoningTokens = 0;
    bool reasoningReported = false;  // false: no separate reasoning count was reported (not "zero reasoning")
    QString failureKind, failureCode, failure;
    int failureStatus = 0;
    QString contentSha256;
    qint64 contentBytes = 0;
    QString payloadSha256;
    qint64 payloadBytes = 0;
    int redactions = 0;
    QString cost;
};

struct ProviderSection {
    QString provider;     // claude | local
    bool run = false;
    QString endpoint;
    QString networkMode;
    QString account;      // "account 1" (key-file order) for Claude, "none (loopback)" for local
    QStringList approvals;
    QString license;      // local model license as stated by the owner
    // listing
    bool listingAttempted = false, listingOk = false, listingHasMore = false;
    int listingStatus = 0;
    QString listingRequestId, listingFailure;
    qint64 listingMs = 0;
    QStringList listedIds;
    // request
    QString model;        // the listed id used, verbatim
    int maxOutputTokens = 0;
    QString effort;
    int timeoutMs = 0;
    QString status;       // completed | blocked | skipped
    QString blockedReason;
    std::vector<SendRecord> sends;
    int attempts = 0;
    bool repairNeeded = false;
    QStringList attemptFailures;
    QString outcome;      // accepted | fallback | cancelled | not-run
    QString fallbackReason;
    bool outputValidated = false;  // accepted + composed + conformance recorded
    mghybrid::ArmResult arm;
    // scope accounting (Claude: what reached the host)
    int listingsSent = 0, planRequestsSent = 0, scopeRefusals = 0;
    QString budgetSummary;
    QString cost;         // "price not configured" or an estimate from owner-entered prices
    qint64 totalInputTokens = 0, totalOutputTokens = 0, totalCacheCreationTokens = 0, totalCacheReadTokens = 0, totalReasoningTokens = 0;
    // MG-180 audit
    QString auditFile, auditSha256;
    int auditRecords = 0;
    bool replayChecked = false, replayReproduced = false;
    QString replayNote;
};

struct SmokeEvidence {
    int formatVersion = kSmokeEvidenceFormatVersion;
    QString timestampUtc;
    QString revision;
    QString briefId, brief;
    std::uint64_t seed = 0;
    QString parsedConstraints;
    ProviderSection claude, local;
    mghybrid::ArmResult baseline;
    QString keyMaterialScan;  // "clean" or the offending file names
};

// MG-4538: the command name an approval record (mg.auth/1) must list, and the least cap it must allow: two requests of 2048
// output tokens and their input stay below it at the price of Claude Opus 5.5.
inline constexpr const char* kSmokeCommand = "provider-smoke";
inline constexpr std::int64_t kSmokeMinCapMicros = 500'000;

struct SmokeConfig {
    QString authorizationFile;  // MG-4538: mg.auth/1; paid for exactly claudeModel, or local_model when runClaude is off
    QString share;              // the paid record's share (research | engineering)
    // A paid record is good for one start: this folder gets a file <authorization_id>.used, so a copy or another file name of
    // the record counts as the same one (auth.already_used). Required for a Claude run; the tool uses one folder per user.
    QString usedDir;
    QString keyFilePath;  // required when runClaude
    QString claudeBase = kClaudeApiBase;
    QString claudeModel = kApprovedClaudeModel;
    int claudeMaxOutputTokens = kMaxOutputTokensPerRequest;
    QString claudeEffort = "low";
    int claudeTimeoutSeconds = 300;
    bool allowLoopbackClaudeForTests = false;  // tests only: admit an http://127.0.0.1 mock as the Claude base
    bool runClaude = true;
    bool runLocal = true;
    QString localEndpoint = "http://127.0.0.1:1234/v1";
    QString localModel = kApprovedLocalModel;
    int localMaxOutputTokens = 4096;
    int localTimeoutSeconds = 900;
    QString revision;
    mghybrid::Brief brief = smokeBrief();
};

struct SmokeOutput {
    SmokeEvidence evidence;
    QString runDir;
};
// MG-4538: the approval record is checked first of all; without a fitting one nothing is read, made or sent (auth.*).
// Refusals (bad endpoint, model outside the approved scope, output cap above 2048) happen before any directory or
// request. Errors: smoke.endpoint, smoke.model_scope, smoke.output_cap, smoke.io, smoke.secret_in_evidence.
mg::Result<SmokeOutput> runSmoke(const SmokeConfig& cfg, const QString& outRoot);

QJsonObject toJson(const SmokeEvidence& e);
QString summaryMarkdown(const SmokeEvidence& e);
// Writes evidence.json and summary.md; refuses (smoke.secret_in_evidence) to write a file containing any secret.
mg::Status writeEvidence(const SmokeEvidence& e, const QString& dir, const QStringList& secrets);
// Files in dir (recursively) that contain any of the secrets, or an "sk-ant-" token.
QStringList scanForSecrets(const QString& dir, const QStringList& secrets);

}  // namespace mgsmoke
