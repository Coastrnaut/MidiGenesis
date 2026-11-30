# Contract: provider settings API (mg_qtsupport) and Models panel

```cpp
namespace mg::qt {
// claude.h
Result<QString> validateWorkspaceId(const QString& id);   // workspace.invalid; returns trimmed id
struct ClaudeConfig { ...; QString workspaceId; };          // empty -> no header

// providersettings.h
enum class ProviderChoice { Offline, LocalCompatible, Claude };
QString providerChoiceName(ProviderChoice);                 // offline | local-compatible | claude
struct ProviderLimits { int maxOutputTokens = 1024; int timeoutSeconds = 60; int maxRequestsPerSession = 0; };
struct ProviderSettings { int version = 1; ProviderChoice provider = ProviderChoice::Offline;
    QString claudeModel, claudeEndpoint, workspaceId, localModel, localEndpoint; ProviderLimits limits; };
inline constexpr int kProviderSettingsVersion = 1;
Result<QString> validateModelId(const QString&);            // model.empty | model.too_long | model.bad_chars
Result<ProviderLimits> validateLimits(const ProviderLimits&);  // limits.tokens | limits.timeout | limits.requests
ProviderSettings loadProviderSettings(QSettings&);
void saveProviderSettings(QSettings&, const ProviderSettings&);   // never writes secrets
struct ProviderMigrationReport { int fromVersion; bool changed; bool unsupported; int secretsErased; int secretsMoved; QStringList actions; };
ProviderMigrationReport migrateProviderSettings(QSettings&, CredentialStore* store, const QString& target);
mg::ai::ProviderCapabilities capabilitiesFor(const ProviderSettings&);
QString describeCapabilities(const mg::ai::ProviderCapabilities&);
ClaudeConfig claudeConfigFrom(const ProviderSettings&, const NetworkSettings&, CredentialSource, ConsentCheck);
LlmEndpointConfig localConfigFrom(const ProviderSettings&, const NetworkSettings&, ConsentCheck);
ConsentRequest consentRequestFor(const ProviderSettings&);
}
```

## Models panel (object names; every button has an accessible name)

| Object | Widget | Purpose |
|---|---|---|
| `providerKind` | QComboBox | Offline / Local compatible / Claude |
| `providerModel` | QLineEdit | model id (validated on edit finish) |
| `providerEndpoint` | QLineEdit | endpoint for the selected provider |
| `providerMaxTokens`, `providerTimeout`, `providerMaxRequests` | QSpinBox | limits |
| `providerCapabilities` | QLabel | capability summary |
| `providerStatus` | QLabel | gate reason / validation feedback |
| `claudeWorkspaceId` | QLineEdit | optional workspace id |
| `apiKeyField` | QLineEdit (Password echo) | key entry, cleared after save |
| `saveApiKey`, `removeApiKey` | QPushButton | credential store write/delete |
| `apiKeyStatus` | QLabel | "API key stored" / "No API key stored" |
| `localProfileHost`, `localProfilePort`, `addLocalProfile`, `removeLocalProfile`, `localProfiles` | inputs/buttons/list | MG-170 approvals |

ModelManager API: `setProvider`, `setProviderModel` (bool), `setProviderEndpoint`, `setLimits` (bool),
`setWorkspaceId` (bool), `setCredentialStore(shared_ptr, target)`, `saveApiKey(QString)` (bool),
`removeApiKey()`, `hasApiKey()`, `addLocalProfile(host, port, label)` (bool), `removeLocalProfile(int)`,
`providerSettings()`, `providerGateReason()` (empty = usable), `claudeConfig(ConsentCheck)` (optional),
`migrationReport()`.

MainWindow API: `using ConsentPrompter = std::function<qt::ConsentScope(const qt::ConsentRequest&)>;`
`setConsentPrompter(ConsentPrompter)`, `consentStore()`, `composeWithProvider(prompt, seed, title)` -> job
id or -1 (no job, no network object).
