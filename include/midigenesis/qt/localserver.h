#pragma once
// Local OpenAI-compatible servers such as LM Studio (MG-178). Service layer only: a preset with the documented
// example address and no model, configuration checks for large local models (context length, output limit,
// bounded timeout, tool/structured-output support), model discovery via GET <base>/models through the single
// guarded transport (same policy, consent, DNS and size rules as chat), and the optional per-endpoint API token
// kept in the Windows Credential Manager. MidiGenesis never downloads or selects a model on its own; a mock
// server never counts as a real model (real runs are MG-181). LM Studio facts: specs/178-mg-178-local-qwen-lm-studio/research.md.
#include <QString>
#include <atomic>
#include <memory>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/llm.h"

namespace mg::qt {

inline constexpr int kLocalDefaultTimeoutMs = 300000;  // 5 min: first-token latency of a large local model
inline constexpr int kMinEndpointTimeoutMs = 1000;
inline constexpr int kMaxEndpointTimeoutMs = kMaxCompatibleTimeoutMs;  // 15 min
inline constexpr int kMaxListedModels = 500;
inline constexpr int kModelListTimeoutMs = 30000;

struct LocalServerPreset {
    QString name;
    QString baseUrl;
    int timeoutMs = kLocalDefaultTimeoutMs;
    QString notes;
};
// "LM Studio" at http://127.0.0.1:1234/v1 (the port of LM Studio's documented examples); no model.
LocalServerPreset lmStudioPreset();
// Endpoint configuration for a preset: local-only network mode, preset timeout, empty model (the user selects one).
LlmEndpointConfig configFromPreset(const LocalServerPreset& p);
// endpoint.timeout (1 000..900 000 ms), endpoint.max_tokens (> 0), endpoint.context (>= 0; > maxTokens when set).
Result<bool> validateEndpointConfig(const LlmEndpointConfig& c);

// One listed model, labeled so a picker can keep non-chat models (e.g. embedding models) out of chat selection.
struct ListedModel {
    QString id;
    bool chat = true;  // false: the id or the server's "type" says embedding model
    QString note;      // why it is not offered for chat
};
struct ModelListResult {
    bool ok = false;
    std::vector<QString> models;      // every id the server reported, server order, at most kMaxListedModels
    std::vector<QString> chatModels;  // the subset usable for chat (offer these in the model picker)
    std::vector<ListedModel> entries; // labeled list, same order as models
    bool truncated = false;
    mg::ai::ProviderFailure failure;
    qint64 elapsedMs = 0;
};
// GET <base>/models (OpenAI list shape {"data":[{"id":...}]}); policy, consent and token rules as for chat.
ModelListResult listCompatibleModels(const LlmEndpointConfig& c, const std::atomic<bool>& cancel);

// Credential Manager target for an endpoint's token: MidiGenesis/compatible-token/<host>:<port>.
QString compatibleTokenTarget(const QString& baseUrl);
// MG-4613: every target under which this server's token may be stored: compatibleTokenTarget(baseUrl) first; for localhost,
// 127.0.0.1 and [::1], which are one computer, also the targets of the other two on the same port.
QStringList compatibleTokenTargets(const QString& baseUrl);
// Reads the token on demand; missing or blank -> nullopt (the token is optional). MG-4613: a token read is registered for
// masking (redactSecrets).
SecretSource makeCompatibleTokenSource(std::shared_ptr<CredentialStore> store, QString target);
// MG-4613: the one way to store a local server's token, under compatibleTokenTarget(baseUrl). Trimmed first; refused with
// cred.token_invalid by validateCompatibleToken, the check that every store makes itself too, and with
// cred.token_needs_tls when the address is http and not on this computer (a token never goes off it in clear text). On a
// refusal the store is not touched, so the old token stays. Then it is registered for masking, written once and read back
// (cred.write_failed when it is not there); a store error keeps its code and its text is masked.
Result<bool> writeCompatibleToken(CredentialStore& store, const QString& baseUrl, const QString& token);

}  // namespace mg::qt
