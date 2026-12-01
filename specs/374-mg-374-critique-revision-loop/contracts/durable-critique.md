# Contract: durable critique loop (`midigenesis/orchestration/durable_critique.h`, namespace `mg::orch`)

```cpp
inline constexpr const char* kCritiqueRoundEvent = "critique.round";     // payload mg.critique.round/1
inline constexpr const char* kCritiqueStoppedEvent = "critique.stopped"; // payload mg.critique.stopped/1
inline constexpr const char* kMeasurementBasis = "Symbolic measurements of registered metrics; not a judgement of musical quality or taste.";

struct CritiqueCitation { std::string tool, metric, kind, track; int bar = 1, bars = 1; double value = 0, typical = 0, deviation = 0; };
struct CritiqueRoundRecord {
    std::string loop; int round = 0; std::uint64_t seed = 0; std::string baseToken;
    bool kept = false; std::string reason;
    std::string findingId; CritiqueCitation citation;
    double loadBefore = 0, loadAfter = 0; std::size_t findingsBefore = 0, findingsAfter = 0;
    double deviationBefore = 0, deviationAfter = 0;           // target delta
    std::map<std::string, double> objectiveDelta;              // MG-219 objective after - before
    int notesAdded = 0, notesRemoved = 0, notesModified = 0;
    std::string patchHash;                                     // blob (kind patch) of the MG-202 transaction JSON
    std::optional<std::string> candidateRecordHash;            // kept rounds only
};
struct CritiqueStopRecord { std::string loop; std::string stop, detail; int rounds = 0, kept = 0; double finalLoad = 0; std::size_t finalFindings = 0; };
struct CritiqueLoopState { std::vector<CritiqueRoundRecord> rounds; std::optional<CritiqueStopRecord> stop; };

struct CritiqueLoopConfig {
    std::string loop;      // [a-z0-9][a-z0-9_.:@-]{0,95}
    ws::TaskId task;
    ws::Snapshot base;     // the version the loop revises (never main is written)
    std::optional<mgl::Document> plan;  // MGL plan for MG-202 transactions (score-only when absent)
    IterationOptions options;           // maxRounds, margin, patience, critic, revision, seed
};
class DurableCritiqueLoop {
public:
    DurableCritiqueLoop(ws::WorkspaceService& service, ws::IdGenerator& ids = ws::processIdGenerator());
    // Errors: orch.critique.loop (bad id), orch.critique.options, orch.critique.base (loop recorded with another base),
    // orch.critique.stale (the base branch head moved), ws.service.read_only, ws.*, cand.*.
    Result<CritiqueLoopState> run(const CritiqueLoopConfig& config, int maxNewRounds = kMaxIterationRounds,
                                  const std::atomic<bool>* cancel = nullptr);  // MG-219 cancellation: stop "cancelled"
    Result<CritiqueLoopState> state(const ws::TaskId& task, const std::string& loop);
};
// Recomputes the MG-216 critique on `score` and requires a finding equal on metric, kind, track, bar, bars, value,
// typical and deviation. Errors: orch.critique.citation (field named in the message).
Status verifyFindingCitation(const Composition& score, const CritiqueCitation& c, const CriticOptions& options = {});
// Recomputes MG-272 localizeMetric(metric) and requires a slice of that kind, bar range (and track) with equal value and deviation.
Status verifyToolCitation(const Composition& score, const CritiqueCitation& c);

struct CritiqueToolContext { const Composition* current = nullptr; const Composition* previous = nullptr; };
// evaluate_metrics, evaluate_diagnose, evaluate_compare: strict, read-only; results JSON with aesthetic_judgement=false.
std::vector<ai::ClientTool> critiqueClientTools(const CritiqueToolContext& context);
```
