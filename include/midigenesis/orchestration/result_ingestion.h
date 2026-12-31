#pragma once
// Structured result ingestion (MG-362, amended by the owner amendment of 2026-12-01). Contract:
// specs/362-mg-362-structured-result-ingestion/contracts/result-ingestion.md.
// The trust boundary between a role's provider output and the song. A role result (mg.role.result/1: summary,
// bar-linked findings and an exact note patch by stable id) is checked in layers - MG-489 response isolation (bounds,
// encoding, injection, offered tools), MG-173 parsing and schema validation, then musical semantics in code: MIDI
// ranges, existing tracks and note ids, no conflicting entries, every touched note inside the task scope (before and
// after a move), the MG-206 coordinator footprint inside the scope, and the MG-202 independent lock invariant. The
// result is all-or-nothing: accepted (a candidate score = base + exactly the patch, with its footprint and a SHA-256
// result hash), summarized (no musical change; cleaned findings) or quarantined (issues with code, path and a fixed
// message; never model text). Tool runs are checked the same way: every tool call and tool result recorded in the
// transcript goes through the same isolation function with the request's offered tools as the allowlist, and every
// staged candidate a propose tool stored (MG-329/MG-331) is loaded and hash-verified, must sit on a draft branch with
// the task base as first parent and base token, and must pass the same semantic checks. Any issue quarantines the whole
// run and withholds every candidate. Ingestion never executes model content, never writes a branch, never approves:
// tool-produced changes stay staged proposals that only the person approves through compare-and-commit. Outcomes can be
// recorded as one append-only task.result event (codes, counts, hashes, ids only). Part of mg_core: no Qt, no network.
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/ai/response_isolation.h"
#include "midigenesis/ai/structured.h"
#include "midigenesis/core/early_note.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/orchestration/footprint.h"
#include "midigenesis/orchestration/task_assignment.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

namespace mg::orch {

inline constexpr const char* kRoleResultSchemaId = "mg.role.result/1";
// MG-2216: the /1 fields plus optional claims; /1 keeps its bytes.
inline constexpr const char* kRoleResultSchemaIdV2 = "mg.role.result/2";
inline constexpr const char* kTaskResultEventSchema = "mg.task.result/1";
inline constexpr const char* kTaskResultEventKind = "task.result";
inline constexpr std::size_t kMaxPatchOps = 512;
inline constexpr std::size_t kMaxFindings = 64;
inline constexpr std::size_t kMaxClaims = 64;  // MG-2216
inline constexpr std::size_t kMaxSummaryBytes = 2000;
inline constexpr std::size_t kMaxFindingBytes = 500;
inline constexpr std::size_t kMaxIngestTrackNameBytes = 64;
inline constexpr std::size_t kMaxIngestIssues = 64;
inline constexpr int kWholeSongMarginBars = 16;
inline constexpr Tick kMaxPatchTick = 1'000'000'000;

// The published role result schema (closed objects, every list and string bounded). Ranges are re-checked in code
// because provider-constrained decoding may drop numeric bounds.
Json roleResultSchema();
// MG-2216: mg.role.result/2, the /1 schema plus an optional closed `claims` array of {text, evidence, bar?, track?}.
Json roleResultSchemaV2();

struct NoteAdd {
    std::string track;
    int pitch = 60;
    Tick start = 0;
    Tick duration = 0;
    int velocity = 90;
    bool operator==(const NoteAdd&) const = default;
};
struct NoteModify {
    StableId id = 0;
    std::optional<int> pitch;
    std::optional<Tick> start, duration;
    std::optional<int> velocity;
    bool operator==(const NoteModify&) const = default;
};
struct NotePatch {
    std::vector<NoteAdd> add;        // input order
    std::vector<StableId> remove;    // ascending (canonical)
    std::vector<NoteModify> modify;  // by id (canonical)
    bool empty() const { return add.empty() && remove.empty() && modify.empty(); }
    std::size_t size() const { return add.size() + remove.size() + modify.size(); }
    bool operator==(const NotePatch&) const = default;
};
// Canonical JSON {"add":[...],"modify":[...],"remove":[...]} and its SHA-256 hex.
Json notePatchToJson(const NotePatch& p);
std::string notePatchHash(const NotePatch& p);
// Inverse of notePatchToJson (shape only; semantics are checked by ingestion). Error ingest.schema.
Result<NotePatch> notePatchFromJson(const Json& j);

struct Finding {
    std::string track;  // may be empty
    int bar = 1;        // 1-based
    std::string message;
    bool operator==(const Finding&) const = default;
};

// MG-2216: a statement a role makes about its own result and the evidence it cites (mg.role.result/2 only).
struct Claim {
    std::string text;
    std::string evidence;
    std::optional<int> bar;  // 1-based, inside the task scope when present
    std::string track;       // may be empty
    bool operator==(const Claim&) const = default;
};

struct IngestScope {
    std::string role;
    bool wholeSong = true;
    int fromBar = 0, toBar = 0;       // section scope: 1-based inclusive
    std::vector<std::string> tracks;  // empty = every track
    // MG-5403: how many ticks before `fromBar` a note may start and still belong to it (startsEarlyFor); 0 = none. Set for the
    // first part of a section in the whole-song composer and, with MG-5404, for the bars that a role or a person has made again.
    Tick earlyTicks = 0;
    static IngestScope song(std::string role) { return IngestScope{std::move(role), true, 0, 0, {}, 0}; }
    static IngestScope bars(std::string role, int from, int to, std::vector<std::string> tracks = {}) {
        return IngestScope{std::move(role), false, from, to, std::move(tracks), 0};
    }
    // MG-5404: the same bars with the early first note of the first one: bars made again take it with them (core/owned_bars.h).
    static IngestScope ownedBars(std::string role, int from, int to, std::vector<std::string> tracks = {}) {
        return IngestScope{std::move(role), false, from, to, std::move(tracks), kMaxEarlyTicks};
    }
};

// The ingestion scope of an MG-360 task assignment (role, whole song or section bars, scope tracks).
IngestScope ingestScopeOf(const TaskAssignment& assignment);

enum class IngestOutcome { Accepted, Summarized, Quarantined };
std::string_view ingestOutcomeName(IngestOutcome o);  // accepted | summarized | quarantined

struct IngestIssue {
    std::string code;     // ingest.*
    std::string path;     // JSON pointer, "tool:<n>", "result:<n>" or "proposal:<rev>"
    std::string message;  // fixed text, never model text
    std::optional<Tick> at{};  // MG-4131: where in the song, when the path names no single entry (a doubled note)
    bool operator==(const IngestIssue&) const = default;
};

struct IngestOptions {
    ai::IsolationLimits isolation;
    ai::StructuredOptions structured;
};

struct IngestResult {
    IngestOutcome outcome = IngestOutcome::Quarantined;
    std::vector<IngestIssue> issues;
    std::string summary;            // cleaned; accepted or summarized only
    std::vector<Finding> findings;  // cleaned; accepted or summarized only
    std::vector<Claim> claims;      // MG-2216: cleaned, input order; /2 accepted or summarized only
    NotePatch patch;
    std::optional<Composition> candidate;  // accepted only
    Footprint footprint;
    std::string resultHash;  // notePatchHash(patch) when accepted
    bool ok() const { return outcome != IngestOutcome::Quarantined; }
};

// Full pipeline on one provider response to a request for a role result.
IngestResult ingestRoleResult(const Composition& base, const IngestScope& scope, const ai::StructuredRequest& request,
                              const ai::StructuredResponse& response, const IngestOptions& options = {});
// Schema and semantic layers on an already parsed value.
IngestResult ingestRoleResultJson(const Composition& base, const IngestScope& scope, const Json& value);
// Semantic checks of a patch alone (ranges, tracks, ids, scope, footprint, locks); fills candidate/footprint on success.
IngestResult checkNotePatch(const Composition& base, const IngestScope& scope, const NotePatch& patch);
// The same rules as an MG-173 semantic validator ("<code> <path>", never model text); for requestStructured repairs.
ai::SemanticValidator roleResultValidator(Composition base, IngestScope scope);

// MG-1144 (FS-D, D1): the issue text of the fullsong window check. Each line is `<code> <path>: <message>`; the lines are
// stably sorted by code, then path, then message (byte order) and cut to the first kIssueLineLimit. A draft that is not
// JSON has the single line formatUnparsableDraftLine(). issueTextFormatSha256() is the lower-case SHA-256 of the lines of a
// fixed built-in canonical issue set joined with '\n' (its expected value is frozen in fullsong.fsd_formatter).
inline constexpr std::size_t kIssueLineLimit = 20;
std::vector<std::string> formatIngestIssueLines(const std::vector<IngestIssue>& issues);
// MG-3820: the same lines (sorted and cut first) with the position in the checked draft at the end, for example
// " (counted from 0: added note 1, section 0; track Piano; counted from 1: bar 3, beat 2)". This is the one formatter of the
// route, the P+ feedback turn and window_check_draft. The privacy layer replaces the JSON path of a line with [path], so
// without the position the model cannot tell which note is wrong.
std::vector<std::string> formatIssueLinesWithPositions(const Composition& song, const Json& draft, const std::vector<IngestIssue>& issues);
// The text inside the parentheses; "" when the issue is not about one entry of the draft. Read from the draft only: a part
// the draft does not give is left out, never guessed, and a track name the song does not have is not repeated.
std::string issuePosition(const Composition& song, const Json& draft, const IngestIssue& issue);
std::string issueTextWithPositionsSha256();  // as issueTextFormatSha256(), for the lines with positions
// MG-3817: the lines of the repair turn between two attempts of a window (only with FullSongOptions::repairTurnLocation): every
// issue, sorted but not cut, each with a section, a track, a bar and a beat. Where the entry does not give all four, the
// place of the window is added and named as the window's. An empty issue list means that the draft was not JSON.
struct WindowPlace {
    int section = 0;             // from 0
    std::string track;           // as in the song; for the caller's records only, never written into a line (MG-4717)
    int fromBar = 1, toBar = 1;  // from 1, inclusive
    StableId trackId = 0;        // MG-4717: the window's track; 0 = unknown, gives "the window's track"
};
// MG-4717: the words a model reads for the window's track. The sent name (MG-3551) when the track with `trackId` is in `base`,
// its name matches exactly one track there, the sent name has at least 3 characters and the track has no private part
// (MG-4303; marks that can't be read count as private); else "track at position <i> (counted from 0)" when the track is in
// `base`; else "the window's track". Never the window's name string.
std::string windowTrackWords(const Composition& base, const WindowPlace& window);
std::vector<std::string> formatRepairIssueLines(const Composition& song, const Json& draft, const std::vector<IngestIssue>& issues, const WindowPlace& window);
std::string repairIssueTextSha256();  // as issueTextFormatSha256(), for the lines of the repair turn
// The number after `prefix` in an issue path ("/patch/add/3/pitch" with "/patch/add/" gives 3).
std::optional<std::size_t> issueEntryNumber(const std::string& path, std::string_view prefix);
std::string formatUnparsableDraftLine();
std::string issueTextFormatSha256();

// Exact note patch from `base` to `candidate` by stable id (additions in candidate track then note order).
NotePatch patchBetween(const Composition& base, const Composition& candidate);

// ---------------- tool runs ----------------
struct StagedCandidateRef {
    std::string tool;       // MCP tool name, e.g. song.propose
    std::string revision;   // rev_...
    std::string branch;     // draft branch name
    std::string hash;       // stored candidate envelope hash
    std::string baseToken;  // revision token the proposal was prepared against
};
struct StagedCandidateCheck {
    StagedCandidateRef ref;
    NotePatch patch;         // derived base -> candidate
    std::string resultHash;  // notePatchHash(patch)
    Footprint footprint;
    bool valid = false;
};
struct ToolRunVerdict {
    IngestOutcome outcome = IngestOutcome::Quarantined;
    std::vector<IngestIssue> issues;
    std::size_t callsChecked = 0, resultsChecked = 0;
    std::vector<StagedCandidateCheck> staged;    // verified; empty when quarantined
    std::vector<StagedCandidateCheck> withheld;  // every candidate of a quarantined run
    bool ok() const { return outcome != IngestOutcome::Quarantined; }
};
// `base` is the task's base version (its revision and token). `transcript` is every turn of the tool loop in order.
ToolRunVerdict ingestToolRun(ws::WorkspaceService& song, const ws::Snapshot& base, const IngestScope& scope,
                             const std::vector<ai::ToolDefinition>& offered, const std::vector<ai::ChatTurn>& transcript,
                             const std::vector<StagedCandidateRef>& staged, const IngestOptions& options = {});

// ---------------- recording ----------------
// One append-only task.result event (subject = task) per outcome; payload {"schema","outcome","issueCount","issues":
// [{"code","path"}],"resultHash","footprint":[...],"staged":[...],"withheld":[...],"calls","results"}. Never model text.
Json ingestionEventPayload(const IngestResult& r);
Json toolRunEventPayload(const ToolRunVerdict& v);
Status recordIngestion(ws::WorkspaceStore& store, ws::IdGenerator& ids, const ws::TaskId& task, const IngestResult& r, ws::UtcTime at);
Status recordToolRun(ws::WorkspaceStore& store, ws::IdGenerator& ids, const ws::TaskId& task, const ToolRunVerdict& v, ws::UtcTime at);

}  // namespace mg::orch
