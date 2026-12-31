#pragma once
// Optional LLM connection (MG-062) and model profiles (MG-063). Every request is checked against the provider
// networking policy (MG-139): offline by default, loopback in local-only mode, explicit HTTPS allowlist in
// approved-remote mode. Nothing is contacted unless the user configures it. No model is bundled or downloaded.
#include <QJsonObject>
#include <QString>
#include <QUrl>
#include <QByteArray>
#include <QIODevice>
#include <cstdint>
#include <QtNetwork/qtnetworkglobal.h>
#if QT_CONFIG(ssl)
#include <QSslConfiguration>
#endif
#include <atomic>
#include <functional>
#include <map>
#include <optional>
#include <optional>
#include <optional>
#include <utility>
#include <vector>

#include "midigenesis/ai/ai.h"
#include "midigenesis/ai/consent_policy.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/qt/netpolicy.h"

namespace mg::qt {

// MG-178: supplies a secret (e.g. an LM Studio API token) on demand; never persisted by the adapter.
using SecretSource = std::function<std::optional<QString>()>;

struct LlmEndpointConfig {
    QString baseUrl;            // e.g. http://127.0.0.1:1234/v1 (user supplied; empty = disabled)
    QString model;              // model identifier as reported by the local server; never defaulted (MG-178)
    int timeoutMs = 60000;      // MG-178: > 900 000 ms refused at send; the LM Studio preset uses 300 000
    int maxTokens = 2048;
    double temperature = 0.7;
    double topP = 0.9;
    NetworkSettings network;    // MG-139: defaults to Offline; callers opt in explicitly
    ConsentCheck consent;       // MG-171/MG-486: required when consentRequired(...) says so (see consentPolicy)
    // MG-178 (trailing so existing aggregate initialisers keep working):
    int contextTokens = 0;               // the model's context length as configured by the user; 0 = unknown (no check)
    bool supportsTools = true;           // false: requests with tools are refused as unsupported before sending
    bool supportsStructuredOutput = true;// false: requests with an output schema are refused as unsupported
    SecretSource apiToken;               // optional bearer token (LM Studio "Require Authentication")
    HostResolver resolver;               // empty -> system resolver; used only for names the policy admitted
    // MG-486: the explicit consent policy. Loopback endpoints need consent only under LoopbackConsent::Require; the
    // adapter's capabilities, its send check and model listing all apply mg::ai::consentRequired.
    mg::ai::ConsentPolicy consentPolicy;
    PayloadGate payloadGate;  // MG-487
    // MG-1254: the person states that this server takes a GBNF grammar in the request field "grammar" (llama.cpp's server
    // documents it). Nothing is probed. false: a request with a grammar is refused before sending.
    bool supportsGrammar = false;
    // MG-1196: called once after the transport ran, with the exact body bytes and whether any of the request left this
    // program. Not called when the request was refused before the transport (nothing was sent). Never logged here.
    std::function<void(const QByteArray& body, bool requestSent)> onTransport;
    NetworkSettingsSource liveNetwork;  // MG-2335: the person's current settings, judged before every request; empty = set-up only
    QString checkedOrigin;  // MG-2334: the origin the consent was given for; empty = no check (old route)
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
    QByteArray method = "POST";  // MG-178: "POST" (JSON body) or "GET" (no body, e.g. GET /v1/models)
    NetworkSettingsSource liveNetwork;  // MG-2335: empty = no live check (old route)
    QString checkedOrigin;  // MG-2334: a request whose URL has another origin is refused (net.unchecked_destination); empty = no check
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
    // MG-4227: the person's current network settings (liveNetwork) refused the call while it was running, Offline for
    // example: the call was stopped as a cancel is (what it sent stays sent and is never resent), with this refusal.
    std::optional<PolicyDecision> liveRefusal;
    qint64 streamedBytes = 0;
    // RP-179 (C12-R3): the whole request body was handed to the connection (uploadProgress reached the body size).
    // A transport error after that has an uncertain outcome (net.uncertain_delivery): the request may have been
    // processed and charged, so it is recorded as sent and never resent.
    bool uploadComplete = false;
    bool uploadStarted = false;  // MG-1196: at least one byte of the request body was handed to the connection
    bool withoutProxy = false;   // MG-1365: read from the connection just before the send: it was set to use no proxy
    bool getSent = false;        // MG-4227: a GET (no body) was handed to the connection
    // RP-179: Qt tried to resend the request after the connection dropped and the one-shot body refused the rewind
    // (QNetworkReply::ContentReSendError); also an uncertain outcome. A POST is never written twice.
    bool resendRefused = false;
    QString errorString;
    qint64 elapsedMs = 0;
    int timeoutMs = 0;
    // MG-1358: for a 3xx answer, the host of its Location (resolved against the request URL) and the network policy's
    // decision for that target. Never followed, resolved or contacted; empty and unset for other answers.
    QString redirectTarget;
    std::optional<PolicyDecision> redirectDecision;
    // MG-4072: the transport's proxy choice for this request: true for this computer and an approved LAN server, which are
    // reached directly, never through a system or application proxy. Set as soon as the policy admits the request.
    bool skipsProxy = false;
    // MG-1357: ms from transport start (the clock of elapsedMs) to the connection accepting the first bytes of the
    // request, and to the first byte of the answer; unset when not reached. 0 <= connectMs <= firstByteMs <= elapsedMs.
    std::optional<qint64> connectMs, firstByteMs;
};
GuardedHttpResult guardedPostJson(const GuardedHttpRequest& r, const std::atomic<bool>& cancel);
// MG-1196: true when any part of the POST left this program: an answer arrived (a redirect or an error included) or body
// bytes went to the connection. False for a policy refusal and for a server that could not be reached.
bool requestLeft(const GuardedHttpResult& r);
// RP-179 (C12-R3): the upload device behind every provider POST. Open for reading, random access; reset() and
// backward seeks fail once any byte was read, so Qt's HTTP stack cannot write the request a second time (a resend it
// attempts ends with QNetworkReply::ContentReSendError instead). The caller owns it (or gives it a parent).
QIODevice* newOneShotUploadBody(const QByteArray& body, QObject* parent = nullptr);
// Typed failure for policy refusal, cancellation, timeout, oversize, redirect, unreachable (net.unreachable) or a
// connection lost after the whole body was sent (net.uncertain_delivery, kind Network); nullopt for a completed exchange (including HTTP >= 400, which each adapter parses itself).
std::optional<mg::ai::ProviderFailure> transportFailure(const GuardedHttpResult& r);
// MG-177/178: transportFailure() or, for HTTP >= 400, the typed failure from an OpenAI-compatible error body.
std::optional<mg::ai::ProviderFailure> compatibleFailure(const GuardedHttpResult& r);
// MG-1369: the rate-limit headers of an answer for the place of `address`, `key` and `model`; times are counted from its `date`
// header, else from this computer's clock. Empty when it had none.
std::optional<mg::ai::RateLimitReading> rateLimitFrom(const GuardedHttpResult& r, const QString& address, const QString& key, const QString& model);
// One hash of the three; kept in memory only and never logged. The key itself is not kept.
std::string rateLimitPlace(const QString& address, const QString& key, const QString& model);
// MG-179: the exact /chat/completions body; used by OpenAiCompatibleProvider::send and the payload preview.
QByteArray buildChatCompletionsBody(const mg::ai::StructuredRequest& req, const QString& model, double temperature, double topP);
inline constexpr int kMaxCompatibleTimeoutMs = 900000;  // MG-178: 15 minutes, the upper bound for any compatible request

// MG-482: true when the endpoint host is localhost or a loopback literal (the rule behind requiresConsent of the
// OpenAI-compatible adapter: loopback endpoints need no consent, MG-171). Pure; no lookup.
bool endpointIsLoopback(const QString& url);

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
    void resetCancel() override { cancelled_ = false; }  // MG-832: the next request may be sent
    const LlmEndpointConfig& config() const { return cfg_; }
    // Last request metadata for reproducibility manifests (no prompt text, no secrets).
    struct Telemetry { qint64 elapsedMs = 0; int httpStatus = 0; QString model; };
    Telemetry last() const { return last_; }

private:
    LlmEndpointConfig cfg_;
    mg::ai::StructuredResponse sendOnce(const mg::ai::StructuredRequest& req);
    void readUsageAndModel(const QJsonObject& root, mg::ai::StructuredResponse& out);  // MG-5240
    std::atomic<bool> cancelled_{false};
    Telemetry last_;
    std::int64_t keyReadMs_ = 0;  // MG-1356: this request's token lookup time (0 when none was read)
    std::optional<mg::ai::RateLimitReading> rateLimit_;  // MG-1369: of the last answer
    bool handedOver_ = false;  // MG-2620: the last sendOnce handed its body to the transport
    std::optional<std::int64_t> connectMs_, firstByteMs_;  // MG-1357: the last transport's timing (unset: not measured)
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
