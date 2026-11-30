# Contract: credentials API (MG-169)

```cpp
namespace mg::qt {
inline constexpr const char* kClaudeCredentialTarget = "MidiGenesis/claude-api-key";
inline constexpr const char* kDevKeyEnvironmentVariable = "MIDIGENESIS_DEV_ANTHROPIC_API_KEY";
Result<QString> validateApiKey(const QString& key);
class CredentialStore { read / write / remove / backendName };
class WindowsCredentialStore : public CredentialStore;
struct CredentialPolicy { QString target; bool allowDevEnvironmentOverride = false; };
enum class CredentialOrigin { None, CredentialManager, DevEnvironment };
CredentialSource makeCredentialSource(std::shared_ptr<CredentialStore>, CredentialPolicy, CredentialOrigin* origin = nullptr);
QString redactSecrets(const QString& text, const QStringList& secrets = {});
inline constexpr const char* kRedactionMarker = "[REDACTED]";
}
```

Guarantees: errors never contain the key; the source re-reads on every call (deletion takes effect
immediately); invalid stored or environment values are treated as missing; `ClaudeMessagesProvider`
failure messages are passed through `redactSecrets(..., {key})`.
