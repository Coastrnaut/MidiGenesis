#pragma once
// Provider settings (MG-172). The user's explicit, persisted choice of model provider (offline by default),
// model id (never a built-in default), endpoint, limits and the optional Claude workspace id, stored per user in
// QSettings group providers/ with a version marker. Secrets are never stored here: API keys live only in the
// MG-169 credential store, and the migration moves any key-like value found in old settings into that store (when
// valid) and always erases it from the settings file. Converters build the existing adapter configurations;
// nothing in this file opens a connection.
#include <QSettings>
#include <QString>
#include <QStringList>

#include <cstdint>
#include <optional>
#include <vector>

#include "midigenesis/ai/claude_connect.h"
#include "midigenesis/ai/connect_reopen.h"
#include "midigenesis/ai/consent_policy.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/core/result.h"
#include "midigenesis/qt/claude.h"
#include "midigenesis/qt/consent.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/llm.h"
#include "midigenesis/qt/netpolicy.h"

namespace mg::qt {

enum class ProviderChoice { Offline, LocalCompatible, Claude };
QString providerChoiceName(ProviderChoice c);  // offline | local-compatible | claude

inline constexpr int kProviderSettingsVersion = 1;
inline constexpr int kMaxModelIdLength = 128;

struct ProviderLimits {
    int maxOutputTokens = 1024;     // 1..64000
    int timeoutSeconds = 60;        // 1..600
    int maxRequestsPerSession = 0;  // 0..10000, 0 = no limit
};

// MG-178 settings for large local models (LM Studio / Qwen), persisted under providers/local/. The optional
// bearer token is never stored here: it lives in the Credential Manager (compatibleTokenTarget, MG-178).
inline constexpr int kMaxLocalContextTokens = 4 * 1024 * 1024;
inline constexpr int kMaxLocalTimeoutSeconds = 900;  // = kMaxCompatibleTimeoutMs / 1000
struct LocalModelSettings {
    int contextTokens = 0;               // 0..kMaxLocalContextTokens; 0 = unknown (no pre-send context check)
    int timeoutSeconds = 0;              // 0 = use limits.timeoutSeconds; otherwise 1..kMaxLocalTimeoutSeconds
    bool supportsTools = true;           // false: requests with tools are refused before sending
    bool supportsStructuredOutput = true;// false: requests with an output schema are refused before sending
    // MG-1254, both off by default and stored only while on. The first is the person's statement about the server; it is
    // dropped when the address changes. The second asks for constrained plans; without the first, plan requests are refused.
    bool supportsGrammar = false;
    bool constrainPlans = false;
};
// Codes: local.context, local.timeout (context must exceed the output limit when set). For a context length that a person or a
// detected model sets now. Stored values are kept also when an output limit that does not fit is stored later (MG-4430).
Result<LocalModelSettings> validateLocalModelSettings(const LocalModelSettings& l, int maxOutputTokens);

struct ProviderSettings {
    int version = kProviderSettingsVersion;
    ProviderChoice provider = ProviderChoice::Offline;
    QString claudeModel;     // user-entered; empty blocks requests
    QString claudeEndpoint;  // empty = official API origin
    QString workspaceId;     // optional, validated (validateWorkspaceId)
    QString localModel;
    QString localEndpoint;
    ProviderLimits limits;
    bool streaming = false;  // MG-175: Claude server-sent-event streaming (off by default)
    bool cachePrompts = false;  // MG-1330: cache the repeated part of Claude requests (off by default)
    bool batchOptIn = false;    // MG-1330: the person's opt-in to the batch route (off by default)
    LocalModelSettings local;  // MG-178
    // MG-169/MG-172 amendment (owner decision 2026-11-30): optional, git-ignored key file (empty = not used) and the
    // explicitly selected account: a key-file e-mail or mg::ai::kCredentialManagerAccount; empty = automatic (the
    // first key-file account, else the Credential Manager key). Never a key.
    QString keyFilePath;
    QString selectedAccount;
    // MG-486: explicit consent policy for servers on this computer (default exempt, the MG-171 rule; "require" asks
    // before contacting loopback endpoints too). Persisted as providers/consent/loopback.
    mg::ai::LoopbackConsent loopbackConsent = mg::ai::LoopbackConsent::Exempt;
    // MG-588: the Claude reasoning effort (low|medium|high|xhigh|max) derived from the model or set in Advanced; empty = not
    // sent (the model's default). Persisted as providers/claude/effort; invalid stored values load as empty.
    QString claudeEffort;
    // Fix 2026-12-03: a pinned Claude model id. Empty (the default) = connect selects the newest Opus available to the
    // key; otherwise connect selects exactly this listed model or fails without falling back. Persisted as
    // providers/claude/pinnedModel; an invalid stored id loads as empty.
    QString claudePinnedModel;
    // MG-1329: the key-ring label the connect takes its key from. Empty (the default, and older settings) = the key file
    // and Credential Manager precedence. Persisted as providers/claude/keyRingLabel. A stored text that is no label is
    // loaded as it is, so that the connect refuses it (connect.ring_label_invalid) instead of using another key.
    QString keyRingLabel;
    // MG-2576: the provider's model list kept at the last connect (providers/claude/keptModelList, JSON). false/empty for
    // settings written before MG-2576: the reopen check then takes the old route. Never holds key or account text.
    bool claudeHasKeptList = false;
    std::vector<mg::ai::ListedClaudeModel> claudeKeptModels;
};
inline constexpr int kMaxKeyFilePathLength = 1024;
// Trimmed path, at most 1024 characters and free of key-like text; otherwise empty.
QString sanitizeKeyFilePath(const QString& path);
// A plausible e-mail address or "credential-manager"; otherwise empty (a key can never be stored here).
QString sanitizeAccountSelection(const QString& selection);

// 1..128 chars, first [A-Za-z0-9], rest [A-Za-z0-9._:/@-]; returns the trimmed id. Codes: model.empty,
// model.too_long, model.bad_chars.
Result<QString> validateModelId(const QString& id);
// Codes: limits.tokens, limits.timeout, limits.requests.
Result<ProviderLimits> validateLimits(const ProviderLimits& l);

// Invalid or wrong-typed stored values load as defaults; an unknown provider kind or a future version loads offline.
ProviderSettings loadProviderSettings(QSettings& s);
void saveProviderSettings(QSettings& s, const ProviderSettings& p);  // never writes secrets

struct ProviderMigrationReport {
    int fromVersion = -1;  // -1: nothing stored, 0: legacy (unversioned) layout, n: stored version
    bool changed = false;
    bool unsupported = false;  // a newer version than this build understands: nothing was written
    int secretsErased = 0;
    int secretsMoved = 0;
    int secretsKept = 0;  // MG-4962: a usable key that stays in the file, because the store could not be read, holds an unusable value or did not take it
    QStringList keptNames;  // MG-4962: the settings in which those keys stand
    bool storeRefused = false;  // MG-4962: the store said "nothing stored" and then did not take a key
    QStringList actions;  // key names and verbs only, never values
};
// Idempotent. Maps legacy llm/endpoint, llm/model, claude/model; erases every key-like value from llm/*, claude/*
// and providers/* (key name containing key/token/secret/password, or a value redactSecrets() recognises); a valid
// one is first written to `store` under `target` when the store has no key there yet. MG-4962: when the store can't say, holds a
// value that it can't read out or that isn't a usable key, or refuses the write, a valid key stays in the file until a later start, and nothing is overwritten.
// It stays under its name: an old model id or address setting that holds a key is not mapped, and loadProviderSettings reads no key as one.
ProviderMigrationReport migrateProviderSettings(QSettings& s, CredentialStore* store, const QString& target);
// MG-4962: false once the person has entered something else into every setting that held a kept key.
bool keptKeyInFile(const QSettings& s, const ProviderMigrationReport& rep);

// MG-2576: the saved Claude connection the reopen check and the next AI step read (model, pin, kept list).
mg::ai::SavedConnection savedConnectionOf(const ProviderSettings& p);
// MG-2576 (T011): empty when the next Claude step may use the saved model; otherwise the hold text and its reason
// (connect.saved_model_retired) while the kept list marks the saved model retired. Offline and local settings: empty.
QString savedModelHold(const ProviderSettings& p);
// The same with the reason as its code and the hold text alone; empty when the model may be used.
std::optional<mg::Error> savedModelRefusal(const ProviderSettings& p);
// The time (UTC seconds) the two checks above compare retirement dates with; tests set a later one.
std::int64_t savedModelClock();
void setSavedModelClockForTests(std::optional<std::int64_t> epochSeconds);
// Replaces only the kept model list (a check of the key read a new one). The saved model and every other setting stay.
void saveKeptModelList(QSettings& s, const std::vector<mg::ai::ListedClaudeModel>& models);

mg::ai::ProviderCapabilities capabilitiesFor(const ProviderSettings& p);
QString describeCapabilities(const mg::ai::ProviderCapabilities& c);  // human-readable summary
// MG-4430: for the person, when the output limit does not fit the context length of the chosen local model; else empty.
QString localLimitProblem(const ProviderSettings& p);

ClaudeConfig claudeConfigFrom(const ProviderSettings& p, const NetworkSettings& net, CredentialSource credential, ConsentCheck consent);
// MG-178: context length, timeout (local override up to 15 min) and capability flags from `p.local`; the optional
// bearer token source (e.g. makeCompatibleTokenSource) is read on demand by the adapter, never stored.
LlmEndpointConfig localConfigFrom(const ProviderSettings& p, const NetworkSettings& net, ConsentCheck consent, SecretSource apiToken = {});
// MG-4316: which Claude account sent an open batch: its name as in `selectedAccount`, never a key, kept on this computer only
// and never in the song. One entry per batch record, at most kMaxBatchAccounts; the oldest leaves first.
inline constexpr int kMaxBatchAccounts = 200;
// False when the entry could not be written, or when record key, time (UTC, as in the record) or account is not usable.
bool rememberBatchAccount(QSettings& s, const QString& recordKey, const QString& created, const QString& account);
QString batchAccount(QSettings& s, const QString& recordKey);  // "" when not known
void forgetBatchAccount(QSettings& s, const QString& recordKey);

// Consent request for the selected remote provider (destination, model and the configured limits).
ConsentRequest consentRequestFor(const ProviderSettings& p);

}  // namespace mg::qt
