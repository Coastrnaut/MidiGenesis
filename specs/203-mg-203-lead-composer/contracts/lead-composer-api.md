# Contract: role contract and lead composer (MG-203)

Headers `include/midigenesis/orchestration/role.h` and `lead_composer.h`, namespace `mg::orch`, mg_core.

## role.h

```cpp
struct RoleProfile { std::string id, title; std::vector<std::string> responsibilities, outputs; bool proposesChanges, mayUseProvider; };
const std::vector<RoleProfile>& builtinRoleProfiles();   // lead_composer, music_theorist, melody_specialist
const RoleProfile* findRoleProfile(std::string_view id);
struct ProviderBudget { int maxCalls = 1; int maxOutputTokens = 1024; std::size_t maxPromptBytes = 8192; std::int64_t maxMillis = 60000; };
struct RoleContext { SnapshotPtr snapshot; ai::ModelProvider* provider = nullptr; ProviderBudget budget; std::uint64_t seed = 1; };
enum class ProvenanceSource { Offline, Mock, Model };
struct Provenance { std::string role; ProvenanceSource source; std::string provider, model; int calls; ai::TokenUsage usage;
                    std::string fallbackReason; std::string label() const; };
Json provenanceToJson(const Provenance&);
std::optional<std::string> promptMinimizationViolation(const ai::StructuredRequest&, const ProviderBudget&);
struct ProviderAnswer { bool ok; Json data; std::string failure; };
ProviderAnswer askProvider(ai::ModelProvider&, ai::StructuredRequest, const ProviderBudget&, Provenance&);
```

`askProvider` refuses before sending when the call budget is spent or the request violates minimization. It caps
`maxTokens`, sends once, measures elapsed time and rejects over-budget answers, failed responses, refusals and
non-object JSON. On success it sets the provenance source to Mock (if the provider or response is a mock) or Model.
It never logs prompt contents.

Labels: "offline algorithmic (no model)", "mock provider '<name>' (protocol test, not a real model)",
"model '<model>' via provider '<name>'", the last two followed by "; fallback: <reason>" when used.

## lead_composer.h

```cpp
LeadResult planComposition(const CompositionBrief& brief, const RoleContext& ctx = {});
ChangeRequest leadProposal(const LeadPlan& plan, const Snapshot& base);            // plan_revision by lead_composer + lead constraints
ChangeRequest briefConstraintRequest(const LeadPlan& plan, const Snapshot& base);  // constraint_update by user
std::vector<ConstraintCheck> checkIntent(const mgl::Document& plan, const std::vector<IntentConstraint>& constraints,
                                         const std::string& genreId = {});
```

Guarantees: deterministic; the plan passes `mgl::validateSemantics`; sections are contiguous from bar 0 with
4-bar multiples (4..32) and at most 64 sections; with no provider no call is made.
