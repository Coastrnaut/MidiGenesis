# Contract: local model detection (MG-589)

```cpp
namespace mg::qt {
inline constexpr int kLmStudioDefaultPort = 1234;
inline constexpr int kDetectRequestTimeoutMs = 1500;
enum class ProbeTrigger { PlainLaunch, AiAccepted, AiSettingsOpened };
using AiAcceptanceGate = std::function<bool()>;                                   // MG-585 seam
bool probeAllowed(ProbeTrigger t, const AiAcceptanceGate& accepted);
using LocalParameterDeriver = std::function<DerivedLocalParameters(const LocalModelFacts&)>;  // MG-588 seam
DerivedLocalParameters interimDeriveLocalParameters(const LocalModelFacts& m);
std::vector<int> detectPorts(const QString& configuredEndpoint);                  // {1234, loopback port if other}
Result<std::vector<LocalModelFacts>> parseNativeV1Models(const QByteArray& body, const QString& baseUrl);
Result<std::vector<LocalModelFacts>> parseNativeV0Models(const QByteArray& body, const QString& baseUrl);
Result<std::vector<LocalModelFacts>> parseCompatibleModels(const QByteArray& body, const QString& baseUrl);
std::optional<LocalModelOffer> chooseOffer(const std::vector<LocalModelFacts>& models, const LocalParameterDeriver& d);
LocalDetectResult detectLocalModels(const LocalDetectOptions& o, const std::atomic<bool>& cancel);  // blocking
ProviderSettings applyLocalOffer(ProviderSettings base, const LocalModelOffer& offer);              // no I/O
class LocalDetectService : public QObject { /* start(options) -> finished(result); cancel(); running() */ };
}
```

Guarantees:
1. `detectLocalModels` with a disallowed trigger returns `not_allowed` with `requests == 0`.
2. Every request URL has host `127.0.0.1`; `LocalDetectOptions::ports` (test override) never changes the host.
3. A loaded chat model with context N yields an offer whose `params.contextTokens == N` and whose limits validate.
4. Embedding and decision models never form an offer.
5. `applyLocalOffer` sets provider `local-compatible`, model, endpoint, output limit, context, timeout and tool flags,
   and leaves Claude settings, key file and account selection unchanged.
6. Error texts pass through `redactSecrets` with the token.
