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

#include "midigenesis/ai/provider.h"
#include "midigenesis/qt/netpolicy.h"

namespace mg::qt {

inline constexpr const char* kAnthropicApiVersion = "2026-10-21";  // anthropic-version header (pinned)
inline constexpr const char* kAnthropicApiBase = "https://api.anthropic.com";

// Supplies the API key on demand (MG-169 plugs in Windows Credential Manager). Never persisted by the adapter.
using CredentialSource = std::function<std::optional<QString>()>;

struct ClaudeConfig {
    QString baseUrl = kAnthropicApiBase;
    QString model;                      // user-selected model id; no built-in default
    QString apiVersion = kAnthropicApiVersion;
    int timeoutMs = 120000;
    int maxTokens = 4096;
    NetworkSettings network;            // default Offline
    CredentialSource credential;
    ConsentCheck consent;               // MG-171: empty or false -> consent_required, nothing is sent
};

class ClaudeMessagesProvider : public mg::ai::ModelProvider {
public:
    explicit ClaudeMessagesProvider(ClaudeConfig cfg);
    std::string name() const override;
    bool isMock() const override { return false; }
    mg::ai::ProviderCapabilities capabilities() const override;
    mg::ai::StructuredResponse send(const mg::ai::StructuredRequest& req) override;
    void cancel() override { cancelled_ = true; }
    const ClaudeConfig& config() const { return cfg_; }

private:
    ClaudeConfig cfg_;
    std::atomic<bool> cancelled_{false};
};

// Pure helpers (no I/O), exposed for contract tests.
QByteArray buildMessagesBody(const mg::ai::StructuredRequest& req, const QString& model);
mg::ai::StructuredResponse parseMessagesResponse(const QByteArray& body);
mg::ai::ProviderFailure parseMessagesError(int status, const QByteArray& body, const QByteArray& retryAfter, const QByteArray& shouldRetry,
                                           std::string* requestId = nullptr);

}  // namespace mg::qt
