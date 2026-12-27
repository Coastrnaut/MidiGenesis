#pragma once
// Claude Messages API adapter (MG-168). Implements the MG-167 provider contract over the single guarded
// transport in llm.cpp (MG-139 policy first, redirects never followed, bounded, cancellable). Nothing is
// contacted unless the user enabled a network mode that admits the endpoint, selected a model and supplied a
// credential. The API facts below were verified against the official documentation on 2026-11-30
// (specs/168-mg-168-claude-messages-api/research.md); they are living facts to re-verify at MG-181/MG-298.
#include <QByteArray>
#include <QString>
#include <atomic>
#include <functional>
#include <optional>
#include <string>

#include "midigenesis/ai/provider.h"
#include "midigenesis/core/result.h"
#include "midigenesis/qt/netpolicy.h"

namespace mg::qt {

inline constexpr const char* kAnthropicApiVersion = "2026-10-21";  // anthropic-version header (pinned)
inline constexpr const char* kAnthropicApiBase = "https://api.anthropic.com";

// Supplies the API key on demand (MG-169 plugs in Windows Credential Manager). Never persisted by the adapter.
using CredentialSource = std::function<std::optional<QString>()>;

struct ClaudeConfig {
    QString baseUrl = kAnthropicApiBase;
    QString model;                      // user-selected model id; no built-in default
    // MG-1329: the pinned model id of the settings (empty: none). When it is `model`, the chain keeps only answers that name it.
    QString pinnedModel;
    QString apiVersion = kAnthropicApiVersion;
    int timeoutMs = 120000;
    int maxTokens = 4096;
    NetworkSettings network;            // default Offline
    CredentialSource credential;
    ConsentCheck consent;               // MG-171: empty or false -> consent_required, nothing is sent
    QString workspaceId;                // MG-172: optional anthropic-workspace-id (wrkspc_...); empty -> header not sent
    // MG-175 streaming (server-sent events). A result is returned only after message_stop; cancellation, idle
    // timeout, an error event or a broken stream return a failure and discard partial output.
    bool stream = false;
    int streamIdleTimeoutMs = 30000;
    bool cachePrefix = false;  // MG-1330: the provider chain marks every request's stable prefix for caching
    std::function<void(const std::string& partialText)> onPartialText;  // preview only, never a result
    std::function<bool()> cancelRequested;                             // external cancellation (polled)
    // MG-181: optional reasoning effort sent as output_config.effort (low|medium|high|xhigh|max). Empty = not sent, so
    // every request body without it is byte-identical to before. Invalid values refuse before anything is sent.
    QString effort;
    PayloadGate payloadGate;  // MG-487: exact payload binding, checked immediately before transmission
    // MG-2876: name lookup for the resolved-address check of every request (the account failover's too). Empty = the system
    // lookup; the product never sets it, so only tests plant one.
    HostResolver resolver;
    NetworkSettingsSource liveNetwork;  // MG-2335: the person's current settings, judged before every request; empty = set-up only
};

// MG-172: `wrkspc_` followed by 1..64 ASCII letters or digits (official API overview, verified 2026-11-30). Returns the
// trimmed id; code workspace.invalid otherwise. Not a secret, but validated so it can never inject header text.
Result<QString> validateWorkspaceId(const QString& id);
// MG-181: exactly one of low, medium, high, xhigh, max (no trimming, no case folding). Code claude.effort_invalid.
Result<QString> validateEffort(const QString& effort);

class ClaudeMessagesProvider : public mg::ai::ModelProvider {
public:
    explicit ClaudeMessagesProvider(ClaudeConfig cfg);
    std::string name() const override;
    bool isMock() const override { return false; }
    mg::ai::ProviderCapabilities capabilities() const override;
    mg::ai::StructuredResponse send(const mg::ai::StructuredRequest& req) override;
    void cancel() override { cancelled_ = true; }
    void resetCancel() override { cancelled_ = false; }  // MG-832: the next request may be sent
    const ClaudeConfig& config() const { return cfg_; }

private:
    ClaudeConfig cfg_;
    std::atomic<bool> cancelled_{false};
};

// Pure helpers (no I/O), exposed for contract tests.
QByteArray buildMessagesBody(const mg::ai::StructuredRequest& req, const QString& model, bool stream = false, const QString& effort = {});
mg::ai::StructuredResponse parseMessagesResponse(const QByteArray& body);
mg::ai::ProviderFailure parseMessagesError(int status, const QByteArray& body, const QByteArray& retryAfter, const QByteArray& shouldRetry,
                                           std::string* requestId = nullptr);
// MG-5240: Claude's own address: https, port 443, no user name, the host api.anthropic.com. What an answer says about itself
// doesn't count.
bool isClaudeAddress(const QString& url);
// MG-5240: sets `knownFree` on the failure of a request that went to `url`: a status 400 from Claude's own address, or one from
// another address whose words name the context length. Nothing else is known to be free, so it stays unmarked.
void markKnownFree(mg::ai::ProviderFailure& failure, const QString& url);

}  // namespace mg::qt
