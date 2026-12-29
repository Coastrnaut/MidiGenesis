#pragma once
// Plan editing (MG-452). Contract: specs/452-mg-452-plan-editing/contracts/plan-editing.md.
// Before any song session or task exists, the person edits a plan draft: the structured musical brief (prompt, genre,
// mood, key, tempo, metre, target duration, instruments, constraints), the ordered song sections (label, length in bars)
// and which kinds of work run song-wide and per section. Validation reports every problem as a field diagnostic;
// the preview derives - without storing anything - the section bar ranges, the duration estimate and exactly the MG-358
// task graph a session would receive (the default song plan filtered by the enabled kinds, remaining tasks inheriting
// the prerequisites of removed ones transitively). Plans are durable in the workspace store as an append-only history:
// canonical drafts in content-addressed brief blobs plus plan.revision / plan.decision events whose subject is the
// workspace id (no schema migration). Only the person saves (stale-checked against the head revision inside the write
// transaction), rejects, creates alternatives or starts a plan; starting creates one MG-359 session with the previewed
// graph. Nothing here sends, queues or dispatches provider work. Part of mg_core: no Qt, no network.
#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/orchestration/task_dag.h"
#include "midigenesis/orchestration/task_lifecycle.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

inline constexpr const char* kPlanDraftSchema = "mg.plan.draft/1";
inline constexpr const char* kPlanEventSchema = "mg.plan.event/1";
inline constexpr const char* kPlanRevisionEvent = "plan.revision";
inline constexpr const char* kPlanDecisionEvent = "plan.decision";
inline constexpr std::size_t kMaxPlanNameBytes = 64;
inline constexpr std::size_t kMaxPlanFieldBytes = 64;      // genre, mood, key
inline constexpr std::size_t kMaxPlanListItems = 32;       // instruments, constraints
inline constexpr std::size_t kMaxPlanConstraintBytes = 500;
inline constexpr std::size_t kMaxPlanRationaleBytes = 2000;
inline constexpr int kMinSongLayers = 2, kMaxSongLayers = 32;  // MG-3538
inline constexpr int kMinPlanTempo = 20;
inline constexpr int kMaxPlanTempo = 300;
inline constexpr int kMaxPlanTargetSeconds = 3600;
inline constexpr double kPlanDurationWarnRatio = 0.25;

struct PlanBrief {
    std::string prompt;  // <= kMaxBriefBytes
    std::string genre, mood, key;
    int tempoBpm = 120;
    int meterNumerator = 4, meterDenominator = 4;
    int targetSeconds = 0;  // 0 = unspecified
    std::vector<std::string> instruments;
    std::vector<std::string> constraints;
    int layers = 0;  // MG-3538: the number of TRACKs the person chose; 0 = none chosen (not written to the stored draft)
    std::string tuning;  // MG-3538: theory::lowTunings() id; "" = standard (not written)
    bool operator==(const PlanBrief&) const = default;
};

struct PlanSection {
    std::string label;
    int bars = 4;
    // MG-3986: the name this section has in the AI's plan, set only when the person renamed it (stored only then), so the section
    // keeps its type, energy, harmony and tracks. "" = matched by its label.
    std::string from = {};
    bool operator==(const PlanSection&) const = default;
};

// MG-1982: true for a value that nobody chose, so that it is the program's own. It is known only while a draft is made from a
// brief: it is not stored, and two drafts with the same values are equal.
struct PlanDefaults {
    bool tempo = false, metre = false, sections = false;
    // MG-1280 amendment 001: such a tempo or metre takes the plan's value. false = the rule before (the program's value stays and
    // the difference is shown); only the client of the registered runs uses it.
    bool planDecides = true;
    // MG-3948: the ai::RequestReading of the brief's text while a draft is made from it (planDraftFromBrief); the offline
    // plan reads the text with it. Not stored and not compared, as the marks above.
    int reading = 1;
    // MG-4136: the bars of a song length the brief's text states (planDraftFromBrief), 0 when none; the plan report names it.
    int statedBars = 0;
    bool operator==(const PlanDefaults&) const { return true; }
};

struct PlanDraft {
    std::string name = "Plan";
    PlanBrief brief;
    std::vector<PlanSection> sections;
    std::vector<TaskKind> songKinds;     // subset of form, harmony, motif, review (stored in that order)
    std::vector<TaskKind> sectionKinds;  // subset of bass, rhythm, orchestration, expression
    PlanDefaults defaults;
    bool operator==(const PlanDraft&) const = default;
};
// intro 4 / verse 8 / chorus 8, 120 BPM 4/4, every kind enabled, empty prompt.
PlanDraft defaultPlanDraft();
bool isSongKind(TaskKind k);  // form, harmony, motif, review

enum class PlanSeverity { Error, Warning };
struct PlanDiagnostic {
    std::string code;   // plan.<field>
    std::string field;  // e.g. "brief.tempoBpm", "sections[2].label"
    std::string message;
    PlanSeverity severity = PlanSeverity::Error;
    bool operator==(const PlanDiagnostic&) const = default;
};
std::vector<PlanDiagnostic> validatePlanDraft(const PlanDraft& draft);
bool hasPlanErrors(const std::vector<PlanDiagnostic>& diagnostics);
// Only text-shape problems (lengths, control characters, list sizes); a draft may be saved while musically incomplete.
std::vector<PlanDiagnostic> planTextProblems(const PlanDraft& draft);

struct PlanRange {
    std::string label;
    int fromBar = 1, toBar = 1;
};
struct PlanPreview {
    bool valid = false;
    std::vector<PlanDiagnostic> diagnostics;
    std::vector<PlanRange> ranges;
    int totalBars = 0;
    double estimatedSeconds = 0.0;  // estimate from the plan, not a measurement of music
    TaskGraph graph;                // empty when invalid
    std::string text;               // plain-language description
};
PlanPreview previewPlan(const PlanDraft& draft);
// MG-3986: the whole text read as one key: a note with any mode of theory::builtinScales ("D minor", "D:minor", "E minor
// pentatonic") or any form ai::statedKeysInPrompt reads ("F#m", "B-flat"); a note alone is major. Error composer.flow.key; its
// message repeats the text and gives examples, the caller puts the name of its field before it.
Result<mgl::KeySpec> planKeyFromText(std::string_view text);
// The graph a start would create. Error orch.plan.invalid (first error in the message).
Result<TaskGraph> planGraphFor(const PlanDraft& draft);
// Estimated seconds = bars x numerator x 4 / denominator x 60 / tempo.
double estimatePlanSeconds(int totalBars, int tempoBpm, int numerator, int denominator);
// The brief text a started session stores (prompt plus the structured fields, one per line). MG-1288: the Tempo and
// Metre lines are left out when nobody chose them (defaults.tempo / defaults.metre) and defaults.planDecides is set.
std::string planBriefText(const PlanDraft& draft);
// MG-2222: which of tempo, metre and key the person stated (the stated marks of the request record). tempo/metre =
// !defaults.tempo/metre, so while defaults.planDecides is set a mark is true exactly when planBriefText sends that line;
// key = the draft carries a key or the prose states one (ai::statedKeysInPrompt, current grammar). A prose key is sent
// only in the prose: no Key line is added. Derived, never stored; it changes no request bytes.
struct PlanStatedValues {
    bool tempo = false, metre = false, key = false;
    bool operator==(const PlanStatedValues&) const = default;
};
PlanStatedValues planStatedValues(const PlanDraft& draft);

Json planDraftToJson(const PlanDraft& draft);
Result<PlanDraft> planDraftFromJson(const Json& j);  // orch.plan.record
std::string planDraftHash(const PlanDraft& draft);   // content hash (brief kind) of the canonical bytes

enum class PlanStatus { Draft, Rejected, Started, Damaged };
std::string_view planStatusName(PlanStatus s);  // draft | rejected | started | damaged

struct PlanRevisionInfo {
    int number = 1;
    std::string hash;
    std::optional<std::string> parent;
    std::string name;
    ws::EventId event;
    ws::UtcTime at;
};
struct PlanDecisionInfo {
    std::string choice;  // reject | start
    std::string revisionHash;
    std::string rationale;
    std::optional<ws::SessionId> session;
    ws::EventId event;
    ws::UtcTime at;
};
struct PlanRecord {
    std::string id;  // event id of the first revision
    std::string name;
    PlanStatus status = PlanStatus::Draft;
    std::string headHash;
    std::vector<PlanRevisionInfo> revisions;  // oldest first
    std::vector<PlanDecisionInfo> decisions;  // oldest first
    std::optional<std::string> sourcePlan, sourceHash;  // alternatives only
    std::string aiPlan;  // MG-3985: id of the AI plan (planning attempt) it was made from; empty = none or not known
    std::optional<ws::SessionId> session;              // started only
    std::string damage;                                // damaged only
};
struct LoadedPlan {
    PlanRecord record;
    PlanDraft draft;  // head revision, hash verified
};
struct PlanStart {
    PlanRecord record;
    SessionView session;
};

class PlanEditor {
public:
    using Clock = std::function<ws::UtcTime()>;
    // The service (and its store) must outlive the editor.
    explicit PlanEditor(ws::WorkspaceService& song, ws::IdGenerator& ids = ws::processIdGenerator(), Clock clock = {});

    // MG-4169: every operation below reads the whole plan history (all records of the workspace's subject); when that
    // read fails it returns orch.plan.history_unreadable (the message names the store's reason) and writes nothing.

    // New plan when `plan` is empty (then `expectedHead` must be empty). Errors: orch.plan.not_permitted,
    // orch.plan.invalid_text, orch.plan.unknown, orch.plan.stale, orch.plan.started, orch.plan.damaged,
    // ws.service.read_only, ws.store.*.
    // MG-3985: `aiPlan` is stored with a new plan (its first revision) and ignored for a plan that exists.
    Result<PlanRecord> save(std::string_view plan, const PlanDraft& draft, std::string_view expectedHead, const TaskActor& actor,
                            std::string_view aiPlan = {});
    // Errors: orch.plan.not_permitted, orch.plan.rationale, orch.plan.unknown, orch.plan.stale, orch.plan.started,
    // orch.plan.rejected (already rejected), ws.service.read_only, ws.store.*.
    Result<PlanRecord> reject(std::string_view plan, std::string_view expectedHead, std::string rationale, const TaskActor& actor);
    // A new plan whose first revision is the head content of `plan` under `name`, linked to its source.
    Result<PlanRecord> createAlternative(std::string_view plan, std::string name, const TaskActor& actor);
    Result<std::vector<PlanRecord>> list();
    // Errors: orch.plan.unknown, orch.plan.damaged.
    Result<LoadedPlan> load(std::string_view plan);
    // Errors: orch.plan.not_permitted, orch.plan.unknown, orch.plan.stale, orch.plan.started, orch.plan.rejected,
    // orch.plan.invalid, orch.plan.damaged, SessionService::create errors, orch.plan.start_record (the session was
    // created but the decision could not be recorded; the message names the session).
    Result<PlanStart> start(std::string_view plan, std::string_view expectedHead, DurableSessionConfig config, SessionService& sessions,
                            const TaskActor& actor);

    // MG-4871: the writes of save (a new plan) and of start's decision, inside a transaction the caller owns and commits,
    // so a person's approval of a proposed plan stores the plan, its session and its start together or not at all.
    struct SavedIn {
        std::string plan;      // the new plan's id
        std::string headHash;  // the hash of its first revision
    };
    // Errors: orch.plan.not_permitted, ws.service.read_only, orch.plan.invalid_text, orch.plan.history_unreadable, ws.store.*.
    Result<SavedIn> saveIn(ws::StoreTransaction& tx, const PlanDraft& draft, const TaskActor& actor);
    // Records the plan's start decision naming `session`. Errors: orch.plan.unknown, orch.plan.stale, orch.plan.started,
    // orch.plan.rejected, orch.plan.damaged, ws.store.*.
    Status recordStartIn(ws::StoreTransaction& tx, std::string_view plan, std::string_view expectedHead, const ws::SessionId& session);

private:
    ws::UtcTime now() const;
    ws::WorkspaceService* song_;
    ws::IdGenerator* ids_;
    Clock clock_;
};

}  // namespace mg::orch
