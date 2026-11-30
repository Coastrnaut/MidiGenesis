#pragma once
// Optional LLM connection (MG-062) and model profiles (MG-063). Every request is checked against the provider
// networking policy (MG-139): offline by default, loopback in local-only mode, explicit HTTPS allowlist in
// approved-remote mode. Nothing is contacted unless the user configures it. No model is bundled or downloaded.
#include <QString>
#include <QUrl>
#include <QByteArray>
#include <QtNetwork/qtnetworkglobal.h>
#if QT_CONFIG(ssl)
#include <QSslConfiguration>
#endif
#include <atomic>
#include <functional>
#include <map>
#include <optional>
#include <utility>
#include <vector>

#include "midigenesis/ai/ai.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/qt/netpolicy.h"

namespace mg::qt {

struct LlmEndpointConfig {
    QString baseUrl;            // e.g. http://127.0.0.1:1234/v1 (user supplied; empty = disabled)
    QString model;              // model identifier as reported by the local server
    int timeoutMs = 60000;
    int maxTokens = 2048;
    double temperature = 0.7;
    double topP = 0.9;
    NetworkSettings network;    // MG-139: defaults to Offline; callers opt in explicitly
    ConsentCheck consent;       // MG-171: required for non-loopback (remote) endpoints; loopback needs none
};

// MG-168: the single guarded HTTP transport shared by every provider adapter. The MG-139 policy is evaluated
// inside before any network object exists; redirects are never followed; the deadline, cancellation flag and
// response-size bound are enforced. Header names in the result are lower-case.
struct GuardedHttpRequest {
    QString url;
    NetworkSettings network;
    std::vector<std::pair<QByteArray, QByteArray>> headers;
    QByteArray body;
    int timeoutMs = 60000;
    qint64 maxResponseBytes = 4 * 1024 * 1024;
    HostResolver resolver;  // MG-170: empty -> systemHostResolver(); used only for host names the policy admitted
    // MG-175 streaming: when set, the bytes of a 2xx response are handed to onChunk as they arrive (nothing is
    // accumulated); returning false stops reading (the result is marked stopped, not cancelled). Error responses
    // (>= 300) are still collected in body. idleTimeoutMs > 0: abort with timedOut/idleTimedOut when no bytes
    // arrive for that long. shouldCancel is polled with the cancel flag (e.g. a job's cancel request).
    std::function<bool(const QByteArray& chunk)> onChunk;
    int idleTimeoutMs = 0;
    std::function<bool()> shouldCancel;
};
#if QT_CONFIG(ssl)
// MG-170: peer verification on, TLS 1.2 or later; applied to every HTTPS provider request.
QSslConfiguration providerTlsConfiguration();
#endif
struct GuardedHttpResult {
    PolicyDecision decision;  // decision.allowed == false: nothing was sent
    int status = 0;
    QByteArray body;
    std::map<QByteArray, QByteArray> headers;
    bool timedOut = false, cancelled = false, tooLarge = false, networkError = false;
    bool idleTimedOut = false;  // MG-175: no bytes for idleTimeoutMs while streaming
    bool stoppedByReader = false;  // MG-175: onChunk returned false (the reader had what it needed or failed)
    qint64 streamedBytes = 0;
    QString errorString;
    qint64 elapsedMs = 0;
    int timeoutMs = 0;
};
GuardedHttpResult guardedPostJson(const GuardedHttpRequest& r, const std::atomic<bool>& cancel);
// Typed failure for policy refusal, cancellation, timeout, oversize, redirect or unreachable; nullopt for a
// completed exchange (including HTTP >= 400, which each adapter parses itself).
std::optional<mg::ai::ProviderFailure> transportFailure(const GuardedHttpResult& r);

// Local-only evaluation of the networking policy: accepts http(s) URLs whose host is 127.0.0.0/8, ::1 or localhost.
Result<QUrl> validateLoopbackUrl(const QString& url);

// MG-167: also implements the provider contract (structured request/response, tool calls, usage, typed
// failures). The MG-139 networking policy is always evaluated before any network object exists.
class OpenAiCompatibleProvider : public mg::ai::PlanProvider, public mg::ai::ModelProvider {
public:
    explicit OpenAiCompatibleProvider(LlmEndpointConfig cfg);
    std::string name() const override;
    bool isMock() const override { return false; }
    mg::ai::ProviderResponse complete(const std::string& system, const std::string& user) override;  // wraps send()
    mg::ai::ProviderCapabilities capabilities() const override;
    mg::ai::StructuredResponse send(const mg::ai::StructuredRequest& req) override;
    void cancel() override { cancelled_ = true; }
    const LlmEndpointConfig& config() const { return cfg_; }
    // Last request metadata for reproducibility manifests (no prompt text, no secrets).
    struct Telemetry { qint64 elapsedMs = 0; int httpStatus = 0; QString model; };
    Telemetry last() const { return last_; }

private:
    LlmEndpointConfig cfg_;
    std::atomic<bool> cancelled_{false};
    Telemetry last_;
};

struct ModelProfile {
    QString id, family, displayName;
    int contextTokens = 8192;
    double temperature = 0.7, topP = 0.9;
    int maxTokens = 2048;
    QString notes;
};
Result<std::vector<ModelProfile>> parseModelProfiles(const QByteArray& json);
LlmEndpointConfig applyProfile(LlmEndpointConfig cfg, const ModelProfile& p);

}  // namespace mg::qt
