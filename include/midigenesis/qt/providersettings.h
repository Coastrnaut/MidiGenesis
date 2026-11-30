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
};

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
    QStringList actions;  // key names and verbs only, never values
};
// Idempotent. Maps legacy llm/endpoint, llm/model, claude/model; erases every key-like value from llm/*, claude/*
// and providers/* (key name containing key/token/secret/password, or a value redactSecrets() recognises); a valid
// one is first written to `store` under `target` when the store has no key there yet.
ProviderMigrationReport migrateProviderSettings(QSettings& s, CredentialStore* store, const QString& target);

mg::ai::ProviderCapabilities capabilitiesFor(const ProviderSettings& p);
QString describeCapabilities(const mg::ai::ProviderCapabilities& c);  // human-readable summary

ClaudeConfig claudeConfigFrom(const ProviderSettings& p, const NetworkSettings& net, CredentialSource credential, ConsentCheck consent);
LlmEndpointConfig localConfigFrom(const ProviderSettings& p, const NetworkSettings& net, ConsentCheck consent);
// Consent request for the selected remote provider (destination, model and the configured limits).
ConsentRequest consentRequestFor(const ProviderSettings& p);

}  // namespace mg::qt
