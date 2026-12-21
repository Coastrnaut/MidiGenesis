#pragma once
// Payload preview (MG-179): exactly what a provider request would transmit, built by the same code as the real
// request (buildMessagesBody / buildChatCompletionsBody) on the same sanitised request that PrivacyFilteredProvider
// sends. Credentials are never read for a preview and appear only as a fixed marker. The policy decision is
// evaluated (pure, no DNS), so local-only refusals are visible before anything is attempted.
//
// MG-487 payload inspector: every preview carries the full request URL and the SHA-256 of the exact body bytes. A
// PayloadApproval armed from a preview binds that digest and URL: both adapters call the configuration's payloadGate
// immediately before transmission, so what is sent equals what was previewed; a changed, unapproved or reused
// approval sends nothing (payload.mismatch / payload.not_approved).
#include <QByteArray>
#include <QString>
#include <memory>
#include <mutex>
#include <optional>
#include <utility>
#include <vector>

#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/batch_send.h"
#include "midigenesis/core/result.h"
#include "midigenesis/qt/claude.h"
#include "midigenesis/qt/llm.h"

namespace mg::qt {

// Privacy policy with the current user name (USERNAME; USER and LOGNAME on macOS and Linux, except general account names
// such as root or user) and computer name added as personal terms, for every provider.
mg::ai::PrivacyPolicy defaultPrivacyPolicy();

struct PayloadPreview {
    QString destination;      // "this computer (127.0.0.1:1234)" or the remote host:port
    bool leavesComputer = false;
    QString provider;
    QString model;
    PolicyDecision decision;  // allowed == false: the request would be refused before sending
    std::vector<std::pair<QByteArray, QByteArray>> headers;  // credential values shown as [REDACTED]
    QByteArray body;          // byte-identical to the transmitted body
    mg::ai::RedactionReport report;
    mg::ai::RetentionDisclosure retention;
    // MG-487
    QString url;              // the full request URL the adapter posts to
    QString bodySha256;       // lowercase hex SHA-256 of `body` (64 characters)
    bool streaming = false;   // Claude server-sent events requested (part of the body)
};

// MG-487: lowercase hex SHA-256 of the exact bytes.
QString payloadDigest(const QByteArray& body);
// MG-487: human-readable rendering for the inspector: destination, provider, model, policy decision, digest, retention
// summary, headers (credentials are already [REDACTED] in the preview), redaction counts and the body (JSON
// pretty-printed). Never contains a credential.
QString renderPayloadPreview(const PayloadPreview& p);

// MG-487: a single-use approval bound to the digest of the exact body bytes and the destination URL. Thread-safe.
class PayloadApproval {
public:
    // payload.policy_refused when the preview's policy decision refuses; payload.empty for an empty body.
    Result<bool> approve(const PayloadPreview& p);
    void clear();
    bool armed() const;
    // Called by the adapter immediately before transmission. Not armed: payload.not_approved; digest or URL differ:
    // payload.mismatch (and disarms); match: disarms and returns nullopt (exactly one transmission).
    std::optional<mg::ai::ProviderFailure> consume(const QByteArray& body, const QString& url);

private:
    mutable std::mutex m_;
    bool armed_ = false;
    QString digest_;
    QString url_;
};
// The gate to install into ClaudeConfig::payloadGate / LlmEndpointConfig::payloadGate.
PayloadGate payloadGateFor(std::shared_ptr<PayloadApproval> approval);

PayloadPreview previewClaudePayload(const ClaudeConfig& c, const mg::ai::StructuredRequest& req, const mg::ai::PrivacyPolicy& p);
// MG-3801: a batch as ClaudeBatchRoute submits it, with the retention of batches.
PayloadPreview previewClaudeBatchPayload(const ClaudeConfig& c, const std::vector<mg::ai::BatchItem>& items, const mg::ai::PrivacyPolicy& p);
PayloadPreview previewCompatiblePayload(const LlmEndpointConfig& c, const mg::ai::StructuredRequest& req, const mg::ai::PrivacyPolicy& p);

}  // namespace mg::qt
