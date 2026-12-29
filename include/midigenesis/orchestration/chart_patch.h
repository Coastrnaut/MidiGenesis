#pragma once
// MG-3596 (design v2 F3 with F2): chart_patch and the two-attempt repair loop. A patch replaces exactly one PAT or SECTION
// block of a chart song's kept MG Chart source (MG-3573). It is checked against what it says it changes and kept as one
// MG-3590 kept candidate; only the person's Apply changes the song, and Apply checks everything again. The repair loop
// sends F1's errors (MG-3593) and the blocks they sit in through an injected transport, reads one block back and stages
// it through the same path: at most 2 attempts, never a resend, never another transport. Part of mg_core: no Qt, no
// files, no network, no provider of its own. Contract: specs/3596-mg-3596-chart-patch/contracts/chart-patch.md.
#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/orchestration/candidate_flow.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch::chartpatch {

inline constexpr const char* kPatchSchema = "mg.chart.patch/1";
inline constexpr const char* kRepairSchema = "mg.chart.repair/1";
inline constexpr std::size_t kDefaultReplyLimit = 64u * 1024u;  // the repair reply size limit (FR-010)
inline constexpr int kMaxRepairAttempts = 2;                    // FR-011

// ---------------- blocks of the source text ----------------
struct BlockRef {
    std::string kind;  // PAT | SECTION
    std::string name;  // the pattern name, or the section name without quotes
    bool operator==(const BlockRef&) const = default;
};
// One block: the header line and the lines after it up to the line before the next header line of the dialect (a
// section's own TEMPO / METRE / SWING lines do not end it) or END OF SONG, without trailing blank and comment lines.
struct BlockSpan {
    BlockRef ref;
    int firstLine = 0, lastLine = 0;  // from 1, inclusive
    std::size_t begin = 0, end = 0;   // byte offsets in the text; [begin, end) covers the lines and their line ends but
                                      // the last line's end
};
// Every block of the text, in order. Lines outside any block (song header, comments) are not listed.
std::vector<BlockSpan> blocksOf(std::string_view text, chart::Dialect dialect);
// chart.patch.block_missing / chart.patch.block_ambiguous.
Result<BlockSpan> findBlock(std::string_view text, chart::Dialect dialect, const BlockRef& ref);
std::string blockText(std::string_view text, const BlockSpan& b);
// The text with the block replaced; `newBlock`'s own line ends are changed to the line end the text uses.
std::string spliceBlock(std::string_view text, const BlockSpan& b, std::string_view newBlock);
// Ok when `fragment` (a new block, or a repair reply after one code fence is removed) is exactly one block of `ref`'s kind
// and name, with nothing else but blank and comment lines and no END OF SONG; else chart.patch.block_shape.
Result<BlockSpan> singleBlock(std::string_view fragment, chart::Dialect dialect, const BlockRef* ref);

// ---------------- the request ----------------
struct PatchScope {
    std::vector<StableId> lanes;  // MG-3580 stable lane (track) ids, at least one
    Tick begin = 0, end = 0;      // [begin, end), begin < end
    std::string placement;        // "s<i>.l<j>.p<k>", with iteration
    std::optional<int> iteration; // the pass from 0, with placement
};
struct ChartPatch {
    std::string branch = "main";
    std::string baseRevision;  // rev_...
    std::string sourceSha256;
    BlockRef block;
    std::string oldBlockSha256;
    std::string newBlock;
    PatchScope scope;
    std::vector<std::string> fields;  // pitch start length velocity articulation notes controls
};
// chart.patch.request for a malformed request (missing field, unknown kind or field, no lanes, no fields, begin >= end,
// placement without iteration or the other way round).
Result<ChartPatch> patchFromJson(const Json& j);

// ---------------- staging and Apply ----------------
struct PatchResult {
    std::string verdict = "refused";  // staged | refused
    std::vector<Error> refusals;
    std::string candidate;  // the kept candidate id when staged
    Json block, scope, check, changes, preview;
};
Json toJson(const PatchResult& r);  // the mg.chart.patch/1 result object every surface returns

// Stages `patch` on its branch's head. Never commits a version. Staged: exactly one candidate is kept in `flow` (whose
// branch must be the patch's branch), with source `source` (ai_verb for MCP and the repair loop, tool for the studio).
// Refused: nothing is kept.
PatchResult stagePatch(ws::WorkspaceService& service, CandidateFlow& flow, const ChartPatch& patch, CandidateSource source);

// The person's Apply of a staged chart patch or repair candidate (FR-009). candidate.person_only for any other caller;
// chart.patch.stale_base, chart.patch.source_mismatch, chart.patch.block_changed, chart.patch.locked or
// chart.patch.not_reproduced when the head or the stored candidate no longer match; the flow's refusals; the song is
// unchanged on any refusal.
Result<ws::CommitResult> applyPatch(ws::WorkspaceService& service, CandidateFlow& flow, const std::string& candidateId,
                                    const ws::Actor& person);
// A candidate this feature kept (tool chart.patch or chart.repair).
bool isChartPatchCandidate(const FlowCandidate& c);
// The FR-009 rechecks of one chart candidate against its branch head, without applying: ok, or chart.patch.locked,
// chart.patch.stale_base, chart.patch.source_mismatch, chart.patch.block_changed or chart.patch.not_reproduced.
// CandidateFlow::apply runs it for every chart candidate, so every surface (the panel, the studio, applyPatch) applies
// through the same checks.
Status recheckApply(ws::WorkspaceService& service, const CandidateFlow& flow, const std::string& candidateId);

// ---------------- the repair loop (F2) ----------------
// NotSent (MG-4740): the last question before the send refused it (a lock, for example); nothing left this computer.
enum class DispatchStatus { Ok, Uncertain, Failed, Cancelled, NotSent };
const char* dispatchStatusName(DispatchStatus s);  // ok | uncertain | failed | cancelled | not_sent
struct Dispatch {
    DispatchStatus status = DispatchStatus::Ok;
    std::string reply;  // the reply text when ok; NotSent: why, without a full stop
    bool stopReported = true;  // MG-4619: false when the reply came with no stop reason
    std::string code = {};     // NotSent: the code of the refusal
    bool requestLeft = false;  // MG-4784: Cancelled: the request had gone out; kept in the outcome event as request_left
    std::string failureCode = {};  // MG-4374: Failed: why, for the send's entry only; the person's words don't change with it
};
// Sends one request and says what became of it; the loop calls it at most twice and never with the same request twice.
using RepairTransport = std::function<Dispatch(const std::string& request)>;
// MG-3597 (design v2 F2): a revision is the person's instruction for 1..4 named blocks, sent on the same path.
inline constexpr std::size_t kMaxRevisionChars = 4000;
inline constexpr std::size_t kMaxRevisionBlocks = 4;
inline constexpr std::size_t kDefaultMaxRequestBytes = 400000;  // one run's request bytes (the MG-3588 route limit)
inline constexpr const char* kRepairEventSchema = "mg.chart.repair.event/1";
inline constexpr const char* kRepairSentEvent = "chart.repair.sent";
inline constexpr const char* kRepairOutcomeEvent = "chart.repair.outcome";
inline constexpr const char* kRepairEndedEvent = "chart.repair.ended";
struct Revision {
    std::string instruction;
    std::vector<BlockRef> blocks;
};
struct RepairOptions {
    std::string branch = "main";
    std::size_t replyLimit = kDefaultReplyLimit;
    std::function<bool()> cancelled;  // asked before each attempt
    // MG-3597 FR-004: one byte budget per run; 0 = the default (kDefaultMaxRequestBytes, 2 x replyLimit).
    std::size_t maxRequestBytes = 0;
    std::size_t maxReplyBytes = 0;
    std::optional<Revision> revision;  // MG-3597 FR-006..FR-009: a revision instead of a repair
    // MG-3602 (proof E): asked with each request text after its budget is reserved and before its sent event; false =
    // the person declined this send: nothing is sent or recorded as sent, the attempt is "declined" and the run ends
    // "declined". Unset = every send goes ahead (MG-3597).
    std::function<bool(const std::string& request)> confirm;
};
// Runs the loop on the branch head and returns the mg.chart.repair/1 record. The last valid candidate stays kept in
// `flow`; an earlier one is discarded when a later one is staged. Never applies.
Json repairChart(ws::WorkspaceService& service, CandidateFlow& flow, const RepairTransport& transport, const RepairOptions& options = {});
// MG-3597 FR-002/FR-003: the run events of the branch are written before each send (sent), after it (outcome) and at the
// end (ended); a run refuses chart.repair.open_send while a sent event has no outcome. openRepairSends lists the open
// ones as "run/attempt"; closeOpenSend (the person only) records uncertain_closed and the end for `run`, never sends.
Result<std::vector<std::string>> openRepairSends(ws::WorkspaceService& service, const std::string& branch,
                                                 std::vector<std::string>* requestLeft = nullptr,  // MG-4784: those that are known to have left
                                                 Status* whole = nullptr);  // MG-5313: was everything read to its end? The side that sends asks
Result<Json> closeOpenSend(ws::WorkspaceService& service, const std::string& branch, const std::string& run, const ws::Actor& person);
// The request text of revision attempt 1: the instruction, the named blocks and the lane table, no errors.
std::string revisionRequestText(std::string_view text, chart::Dialect dialect, const Composition& score, const Revision& revision);
// The request text of one attempt (exposed for tests and the record's hash).
std::string repairRequestText(std::string_view text, chart::Dialect dialect, const Composition& score, int attempt,
                              const std::vector<chart::Diagnostic>& errors, std::vector<BlockRef>* sentBlocks = nullptr);

}  // namespace mg::orch::chartpatch
