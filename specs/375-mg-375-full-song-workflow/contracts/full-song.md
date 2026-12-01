# Contract: full song workflow (`midigenesis/orchestration/full_song_workflow.h`, namespace `mg::orch`)

```cpp
enum class WorkflowVariant { Offline, PlanOnly, ToolUse };
std::string_view workflowVariantName(WorkflowVariant);  // offline | plan_only | tool_use
inline constexpr int kStudyWindowBars = 8;
inline constexpr const char* kRealRunStatus = "pending owner approval (MG-375 real gate)";

ComposeRequest referenceStudyRequest();               // MG-060 five-minute reference request
Result<Composition> offlineReference();               // composeSong(referenceStudyRequest())
Composition studySkeleton(const Composition& reference);  // no notes; tempo, key, meter, sections, chords, tracks kept

struct StudyWindow { std::string key, track, role; TaskKind kind; int section = 0; int fromBar = 1, toBar = 1; };  // 1-based, inclusive
std::vector<StudyWindow> studyWindows(const Composition& reference, int windowBars = kStudyWindowBars);
Result<TaskGraph> studyPlan(const std::vector<StudyWindow>& windows);
// The window's notes (onset inside the window) with durations clipped at the section end; `clipped` counts clips.
NotePatch windowPatch(const Composition& reference, const StudyWindow& w, int* clipped = nullptr);
IngestScope windowScope(const Composition& reference, const StudyWindow& w);  // window start .. last bar touched

using ProviderFactory = std::function<std::unique_ptr<ai::ModelProvider>()>;
struct FullSongOptions {
    WorkflowVariant variant = WorkflowVariant::Offline;
    ProviderFactory providers;          // PlanOnly / ToolUse: one provider per job (tests: scripted mocks)
    bool providersAreMocks = true;      // carried into the report; real providers need an approved budget (not here)
    SharedBudgetLimits budget;          // shared across all workers and stages
    int workers = kDefaultParallelWorkers;
    int maxRepairs = 2;                 // 0..4
    int critiqueRounds = 1;             // 0..3 (0 = no review stage)
    std::int64_t inputTokenEstimate = 2000;
    int maxOutputTokens = 4096;
};
struct StageReport { std::string name; std::size_t jobs = 0, merged = 0, conflicts = 0, quarantined = 0, failed = 0, budgetExhausted = 0, cancelled = 0;
                     std::string draftBranch, draftHash; };
struct FullSongReport {
    WorkflowVariant variant; bool mock = true; std::string realRun = kRealRunStatus;
    std::vector<StageReport> stages;
    std::string finalBranch, finalRevision, finalHash, critiqueStop;
    std::size_t tracks = 0; int bars = 0; double seconds = 0; std::vector<int> sectionBars;
    std::size_t notesOutsideWindow = 0, clippedNotes = 0;
    std::int64_t calls = 0, toolCalls = 0, repairTurns = 0, tokens = 0, costEstimateMicros = 0;
    std::map<std::string, double> metrics;  // known MG-281 symbolic metrics of the final draft
    Json toJson() const;
};
// Errors: orch.fullsong.options, orch.fullsong.provider (variant needs a factory), MG-373/374/ws errors.
Result<FullSongReport> runFullSongWorkflow(ws::WorkspaceService& service, const FullSongOptions& options);
Json compareReports(const FullSongReport& a, const FullSongReport& b);  // metric deltas + calls/tools/repairs/tokens/cost
```

Requests (PlanOnly/ToolUse): user turn = canonical JSON `{"task","track","role","from_bar","to_bar","section",
"instruction"}`; a repair turn adds `{"repair": <attempt>, "issues": [codes]}`. Answer text = mg.role.result/1.
