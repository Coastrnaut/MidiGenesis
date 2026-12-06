# Contract: AutonomyLoop (MG-758, R6-091)

Header `include/midigenesis/orchestration/autonomy_loop.h`, namespace `mg::orch`, mg_core (Qt-free, network-free).

## API

```cpp
inline constexpr const char* kAutoLoopSchema = "mg.auto.loop/1";
inline constexpr const char* kAutoMockScriptSchema = "mg.auto.mock_script/1";
inline constexpr int kDefaultLoopIterations = 8;
inline constexpr int kMaxLoopIterations = 64;

enum class LoopArm { LocatedRepair, Resample };       // located_repair | resample

struct LoopCheck   { id, family ("brief"|"chord_fit"|"located"), satisfied, distance, repairable, track, fromBar, toBar, detail };
struct LoopEvaluation { revision, checks (sorted by id), satisfiedHard, hardTotal, failedDistance,
                        recurrenceKnown, recurrence, guardFlagged, seams (Json); Json toJson() const; };
struct LocatedFault { checkId, track, fromBar, toBar, target ("engine") };
struct LoopCandidate { mgl::Project project; LoopEvaluation evaluation; std::string source; std::uint64_t seed; };
struct LoopProgress { int iteration; int evaluations; int providerRequests; const LoopEvaluation* best; };

class FaultLocator      { virtual std::string name() const = 0;
                          virtual std::optional<LocatedFault> locate(const LoopEvaluation&) = 0; };
class CandidateSelector { virtual std::string name() const = 0;
                          // index into pool, or -1 to keep current; reason filled
                          virtual int select(const LoopCandidate& current, const std::vector<LoopCandidate>& pool, std::string& reason) = 0; };
class StopPolicy        { virtual std::string name() const = 0;
                          // a rule name ends the run with that outcome; nullopt continues
                          virtual std::optional<std::string> stop(const LoopProgress&) = 0; };
// defaults
class FirstFailedLocator; class GreedySelector; class FixedIterationsStop;
bool betterLexicographic(const LoopEvaluation& a, const LoopEvaluation& b);  // a strictly better than b

struct LoopOptions {
    std::string planText;                             // frozen MGL plan; empty when the provider plans
    std::optional<analysis::AdherenceTargets> brief;  // empty: the plan's declarations
    std::vector<LocatedConstraint> located;           // MG-682 kinds
    std::uint64_t seed = 1;
    LoopArm arm = LoopArm::LocatedRepair;
    int maxIterations = kDefaultLoopIterations;       // 1..64
    std::optional<double> recurrenceCeiling;          // 0..1
    std::vector<std::string> excludedTracks;
    ai::ModelProvider* provider = nullptr;            // mock only (isMock()); never another provider
    bool providerRepairs = false;                     // repairs are the provider's revised plans
    FaultLocator* locator = nullptr; CandidateSelector* selector = nullptr; StopPolicy* stop = nullptr;
    std::function<void(mgl::Project&)> candidateHook; // tests only
};

struct LoopStep { int index, iteration; std::string kind; std::string revisionIn, revisionOut;
                  Json evaluation, fault; std::string action; std::uint64_t seed; std::string reason, code; Json toJson() const; };
struct LoopRun  { std::string outcome; int iterations, evaluations, providerRequests;
                  std::vector<LoopStep> steps; std::vector<std::string> staged; std::string finalRevision;
                  std::string mainBefore, mainAfter; std::string providerLabel;  // offline | mock
                  LoopEvaluation final; Json toJson() const; std::vector<std::string> sequence() const; };

Result<LoopEvaluation> evaluateLoopSong(const mgl::Project&, const analysis::AdherenceTargets&,
                                        const std::vector<LocatedConstraint>&, std::optional<double> ceiling);

class AutonomyLoop {
public:
    AutonomyLoop(ws::WorkspaceService& song, SessionService& sessions, AutonomousMode& autonomy);
    Result<LoopRun> run(const ws::SessionId& session, const LoopOptions& options);
};

struct MockScript { std::string id, description; std::vector<ai::StructuredResponse> responses; bool providerRepairs;
                    std::string planText; std::optional<analysis::AdherenceTargets> brief;
                    std::vector<LocatedConstraint> located; AutonomyLimits limits; std::uint64_t seed; int maxIterations;
                    std::optional<double> recurrenceCeiling;
                    std::string expectOutcome; std::vector<std::string> expectSteps; };
Result<MockScript> mockScriptFromJson(const Json&);   // errors orch.auto.script
```

## Errors (Result failures; nothing written)

| code | when |
|---|---|
| `orch.auto.mode` | session not autonomous |
| `orch.auto.not_started` | no start record of the person |
| `orch.auto.limit` | the current start version is already stopped |
| `orch.session.closed` / `orch.session.paused` | session not active |
| `orch.auto.loop.not_draft` | the session branch is not a draft branch |
| `orch.auto.loop.options` | iterations outside 1..64, ceiling outside 0..1, no plan source or both, non-mock provider, providerRepairs without provider |
| `orch.auto.loop.brief` | the brief or located constraints refuse (bad constraint) |
| `ws.*` | store or stale-head errors while staging |

## Outcomes (`LoopRun::outcome`, never an error)

`satisfied`, `plan_faults_only`, `max_iterations`, `plan_refused`, `plan_malformed`, `no_candidate`, `not_admitted`
(later features add stop-rule names).

## Step kinds and refusal codes

Kinds: `plan`, `realise`, `check`, `stage`, `locate`, `repair`, `recheck`, `select`, `stop`.
Codes: `lock`, `excluded`, `span_leak`, `repair_refused:<tx code>`, `orch.recheck.broken`, `orch.auto.loop.recurrence`,
`not_better`, `plan_refused:<failure kind>`, `plan_malformed:<diagnostic code>`, `not_admitted:<code>`.

## Mock script JSON (`mg.auto.mock_script/1`)

```json
{"schema":"mg.auto.mock_script/1","id":"good_plan","description":"...","seed":1,"max_iterations":8,
 "limits":{"requests":10,"seconds":3600,"cost_micros":0},"provider_repairs":false,
 "brief":{ ...midigenesis.r6.brief_targets.v1 or midigenesis.brief/1... },
 "located":[{"track":"LEAD","from":5,"to":12,"kind":"max_pitch","bound":79}],
 "recurrence_ceiling":null,
 "responses":[{"kind":"plan","mgl":"MGL 1 ..."},{"kind":"refusal"},{"kind":"repair","mgl":"..."},{"kind":"malformed","text":"..."}],
 "expect":{"outcome":"satisfied","steps":["plan","realise","check","stage","stop"]}}
```

`plan`/`repair`/`malformed` become successful mock replies with that text; `refusal` a failed reply of kind refusal.
