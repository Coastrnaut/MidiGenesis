#pragma once
// Payload preview (MG-179): exactly what a provider request would transmit, built by the same code as the real
// request (buildMessagesBody / buildChatCompletionsBody) on the same sanitised request that PrivacyFilteredProvider
// sends. Credentials are never read for a preview and appear only as a fixed marker. The policy decision is
// evaluated (pure, no DNS), so local-only refusals are visible before anything is attempted.
#include <QByteArray>
#include <QString>
#include <utility>
#include <vector>

#include "midigenesis/ai/privacy.h"
#include "midigenesis/qt/claude.h"
#include "midigenesis/qt/llm.h"

namespace mg::qt {

// Privacy policy with the current Windows user name and computer name added as personal terms.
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
};

PayloadPreview previewClaudePayload(const ClaudeConfig& c, const mg::ai::StructuredRequest& req, const mg::ai::PrivacyPolicy& p);
PayloadPreview previewCompatiblePayload(const LlmEndpointConfig& c, const mg::ai::StructuredRequest& req, const mg::ai::PrivacyPolicy& p);

}  // namespace mg::qt
