# Contract: independent critic API (MG-216)

Header `include/midigenesis/orchestration/independent_critic.h`, namespace `mg::orch`, mg_core (Qt-free).

```cpp
inline constexpr const char* kIndependentCriticRole = "independent_critic";
inline constexpr std::size_t kMaxCriticFindings = 64, kMaxCriticContext = 8, kMaxCriticContextBytes = 2000;

CriticInput criticInputFrom(const Snapshot&);        // score + intent constraints only
bool claimsListening(const std::string& text);
std::vector<std::string> defaultCriticMetrics();     // = evo::defaultOfflineCriticMetrics()
CriticReport critique(const CriticInput&, const CriticOptions& = {}, const RoleContext& = {});
Json criticReportToJson(const CriticReport&);
evo::Critique toCritique(const CriticReport&);       // MG-281 midigenesis.critique v1, source offline
```

Errors: `orch.critic.bad_options`, `orch.critic.empty_score`.

Guarantees: deterministic; read-only; findings only from registered metrics; unknown metrics reported; no output claims
listening; explicit context never changes findings; no change is proposed.
