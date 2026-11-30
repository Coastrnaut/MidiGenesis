# Contract: local compatible server API (`include/midigenesis/qt/localserver.h`)

```cpp
namespace mg::qt {
inline constexpr int kLocalDefaultTimeoutMs = 300000;
inline constexpr int kMinEndpointTimeoutMs = 1000;
inline constexpr int kMaxEndpointTimeoutMs = 900000;
inline constexpr int kMaxListedModels = 500;
inline constexpr int kModelListTimeoutMs = 30000;

struct LocalServerPreset { QString name, baseUrl; int timeoutMs = kLocalDefaultTimeoutMs; QString notes; };
LocalServerPreset lmStudioPreset();
LlmEndpointConfig configFromPreset(const LocalServerPreset& p);   // network mode LocalOnly, model empty
Result<bool> validateEndpointConfig(const LlmEndpointConfig& c);  // endpoint.timeout | endpoint.max_tokens | endpoint.context

struct ModelListResult { bool ok = false; std::vector<QString> models; bool truncated = false; mg::ai::ProviderFailure failure; qint64 elapsedMs = 0; };
ModelListResult listCompatibleModels(const LlmEndpointConfig& c, const std::atomic<bool>& cancel);

QString compatibleTokenTarget(const QString& baseUrl);            // MidiGenesis/compatible-token/<host>:<port>
SecretSource makeCompatibleTokenSource(std::shared_ptr<CredentialStore> store, QString target);
}
// llm.h additions
struct GuardedHttpRequest { ...; QByteArray method = "POST"; };     // "GET" supported (no body)
using SecretSource = std::function<std::optional<QString>()>;
struct LlmEndpointConfig { ...existing...; int contextTokens = 0; bool supportsTools = true; bool supportsStructuredOutput = true;
                           SecretSource apiToken; HostResolver resolver; };
```

## Failure codes (new)

| Code | Kind | When |
|---|---|---|
| `compatible.model_missing` | invalid_request | no request or configured model |
| `compatible.timeout_range` | invalid_request | timeout > 900 000 ms at send |
| `context.exceeds_configured` | context_exhausted | estimate + maxTokens > contextTokens |
| `request.unsupported` | unsupported | tools/schema with the support flag off (existing validator) |
| `models.malformed` | malformed_response | model list not in the expected shape |
