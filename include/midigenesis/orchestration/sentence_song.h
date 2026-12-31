#pragma once
// MG-3602 (proof E): one sentence to a kept song, Qt-free (mg_core). A run works on a draft branch "brief/<run>" of the
// person's project: the interpreter send (sentence -> brief, optional), the writer send (approved brief -> MG Chart song,
// MG-3589 Create request with a BRIEF section), the chart imported there as AI-written notes, chart check (F1, MG-3593),
// the F2 repair loop (MG-3596/MG-3597) on errors, and the kept chart. The run never sends by itself: each step is
// prepared (text, bytes, cost) for the window's preview, and sent only through the transport the caller passes after the
// person confirms. Every send is recorded on the draft branch with the F2 run events (sent before, outcome after), so
// F2's open-send rule covers brief, write and repair sends alike: an uncertain or cancelled send is never resent and
// blocks the next send until the person closes it. One run uses one backend. The main line is never written here; the
// person's Apply (slice 2) commits the kept chart.
// Contract: specs/3602-mg-3602-proof-e-sentence-to-song-core/contracts/proof-e.md.
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/brief.h"
#include "midigenesis/ai/brief_personal.h"
#include "midigenesis/ai/verbs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/candidate_flow.h"
#include "midigenesis/orchestration/chart_patch.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch::sentence {

inline constexpr const char* kRunSchema = "mg.proof_e.run/1";
// MG-5256: the owner's words for a brief or a Write that was stopped after its request had left. The window shows them alone;
// without kSendMayBeCharged where the note of the call names the charge already.
inline constexpr const char* kSendCancelled = "Cancelled. The request had already been sent, so it may still be charged. It is never sent again. Press \"Close the open send\" when you have checked it.";
inline constexpr const char* kSendMayBeCharged = "The request had already been sent, so it may still be charged.";
inline constexpr int kMaxSends = 4;  // 1 brief, 1 write, 2 repairs (spec SC-001)
inline constexpr const char* kBriefEvent = "proof_e.brief";  // the brief a run writes from (draft branch)
// MG-1365 FR-003: the local reading of the sentence, written before the brief send (counts only, no words).
inline constexpr const char* kLocalShareEvent = "proof_e.local_share";
inline constexpr const char* kLocalShareSchema = "mg.local_share/1";

using Transport = chartpatch::RepairTransport;  // one request -> one Dispatch; called at most once per prepared send

struct Run {
    std::string id;      // "pe_<16 hex>"
    std::string branch;  // "brief/<id>"
    std::string backend;  // the announced backend label; the same for every send of the run
    bool mock = false;    // a mock backend: never reported as a real model
    std::optional<ai::brief::Brief> brief;  // the approved brief (after the writer send) or the interpreter's
    Json steps = Json::array();             // one row per send: step, attempt, request/reply sha256 and bytes, status
    int sends = 0;
    std::string chart;      // the kept chart text ("" until kept)
    std::string candidate;  // the kept repair candidate on the draft branch ("" when the chart needed no repair)
    chart::Dialect dialect = chart::Dialect::Funk;
    Json check;       // chart check of the written chart (mg.chart.check/1)
    Json repair;      // the F2 record (mg.chart.repair/1), null when no repair ran
    Json comparison;  // ai::brief::Comparison::toJson of the kept chart
    std::string outcome = "open";  // open | kept | refused | declined | failed | uncertain | cancelled | cut_off (MG-4619)
    std::string code;              // the refusal or failure code
    std::string mainToken;         // MG-3603: main's head when the result was kept (Apply is stale after it moves)
    bool repairMayBeCharged = false;  // MG-4784: a repair was cancelled after its request had gone out
    std::string lockInTheWay;      // MG-4740: why the last repair request was not sent (code proof_e.locked), else empty
    bool songOnDraft = false;      // MG-4260: the draft branch holds the writer's song, whatever the check found
    bool briefStored = false;      // MG-4260: the draft branch holds the brief's text, not only its hash
    // MG-3450: the sha256 values (Review::sentenceSha256) the person kept after seeing their personal details (this run only).
    std::vector<std::string> personalKept;
};

struct PreparedSend {
    std::string step;  // brief | write
    std::string text;
    std::string sha256;
    std::size_t bytes = 0;
    std::string briefHash;  // write: the approved brief's hash (a later edit makes the preview stale)
    std::string cost;       // shown before the send: calls, bytes, backend
    // MG-3450: the personal details of what this send carries (brief: the sentence; write: every free text of the approved
    // brief, MG-5360); a flagged one is sent only after a Keep.
    ai::personal::Review personal;
    // MG-1365 FR-003, brief sends: how much of the brief the local reading found itself (explicit fields out of all brief
    // fields) and the sentence length. Set by prepareBrief; a brief send without it is refused (proof_e.no_local_read).
    struct LocalShare {
        int explicitFields = 0, totalFields = 0;
        std::size_t sentenceChars = 0;
        double share = 0.0;  // explicitFields / totalFields, 3 decimals
    };
    std::optional<LocalShare> localShare;
};

// Creates the draft branch from main and marks it as this run's own line (MG-4447: only the person's run may). Errors: the
// workspace's (ws.service.*), proof_e.locked.
// MG-4740: proof_e.locked, here and in every function below that prepares or sends: the open song or the draft holds a lock, so it
// could not take a new song. Nothing is sent and no sent event is recorded. A repair request is held back in the same way; the run then
// ends "declined" with this code and Run::lockInTheWay, and the song already written stays on the draft.
// MG-4447: ws.service.read_only in the same way, and for the AI brief and Write every reason for which the run's draft line could not take a whole new
// song (specs/4447-mg-4447-write-in-an-ai-song/contracts/own-run-line.md).
Result<Run> startRun(ws::WorkspaceService& service, std::string backend, bool mock, const ws::Actor& person);
// The same question for the last moment before a request leaves (StructuredRequest::lastCheck). A window asks it in its own thread.
// The error names the lock and doesn't say what was sent. A transport that is refused by it answers DispatchStatus::NotSent: the
// attempt is recorded as not_sent, and the run ends with the code.
Status lockBeforeSend(ws::WorkspaceService& service, const Run& run);

// The interpreter send for `sentence`. Errors: brief.sentence, proof_e.open_send, proof_e.step_done, proof_e.send_limit.
Result<PreparedSend> prepareBrief(ws::WorkspaceService& service, const Run& run, std::string_view sentence);
// Sends it once through `transport` (sent and outcome events around it) and reads the reply. Errors: proof_e.backend
// (another backend), proof_e.open_send, proof_e.send_uncertain, proof_e.send_cancelled, proof_e.send_failed,
// the transport's own code when it gives one (another model answered), brief.reply_invalid. The brief returned is the interpreter's; the person edits and approves it.
Result<ai::brief::Brief> sendBrief(ws::WorkspaceService& service, Run& run, const PreparedSend& send, const std::string& backend,
                                   const Transport& transport);

// The writer send for the approved brief. Errors: brief.unresolved (Write refused while the brief has unresolved values),
// proof_e.open_send, proof_e.step_done, proof_e.send_limit, ai.verb.context_overflow.
Result<PreparedSend> prepareWrite(ws::WorkspaceService& service, const Run& run, const ai::brief::Brief& approved);
// Sends it once, imports the reply's chart on the draft branch as AI-written notes, runs chart check and, on errors, the
// F2 repair loop through `repairTransport` (the same backend). Each repair request goes to `confirmRepair` first (the
// window's preview); false = declined: nothing is sent, the run ends "declined" and nothing is kept. Returns the run
// record; a run whose errors remain returns its record too (outcome refused or declined, no chart kept).
// Errors as sendBrief, plus proof_e.stale_brief (the brief changed after the preview), proof_e.no_chart (a decline or a
// reply without a whole chart), and the import's codes.
Result<Json> sendWrite(ws::WorkspaceService& service, CandidateFlow& flow, Run& run, const PreparedSend& send, const ai::brief::Brief& approved,
                       const std::string& backend, const Transport& transport, const Transport& repairTransport,
                       const std::function<bool(const std::string& request)>& confirmRepair);

// The run record (mg.proof_e.run/1): id, branch, backend, mock, brief and profile hashes, steps, check, repair,
// comparison, outcome.
Json runRecord(const Run& run);

// The open sends of the run's draft branch ("run/attempt"), brief, write and repair alike (F2's rule).
Result<std::vector<std::string>> openRunSends(ws::WorkspaceService& service, const Run& run);

// MG-3603 (M1): the open sends of every proof run of the song (every brief/* branch): an uncertain or cancelled send
// blocks the next run too, until the person closes it. startRun refuses proof_e.open_send while one is listed.
struct OpenSend {
    std::string branch;  // "brief/<run>"
    std::string run;
    std::string key;     // "<run>/<attempt>"
    bool requestLeft = false;  // MG-4784: it is recorded that the request had gone out when it was cancelled
};
Result<std::vector<OpenSend>> openSongSends(ws::WorkspaceService& service, Status* whole = nullptr);  // MG-5313: `whole`: was everything read to its end?
// The person's close of an open send (chartpatch::closeOpenSend: uncertain_closed, never resent). Errors:
// candidate.person_only, chart.repair.not_open.
Result<Json> closeSend(ws::WorkspaceService& service, const OpenSend& send, const ws::Actor& person);
// MG-5256: what the window says after `closed` sends were closed; of `left` of them it is known that the request had gone out.
std::string closedSendsText(int closed, int left);

// MG-3603: the person's Apply of a kept run. Imports the kept chart onto `main` byte for byte as the person (writer =
// the run's backend, so the notes stay AI-written) and records a proof_e.apply event on main with the brief, its hash,
// the chart check, the comparison and the run record. `current` is the brief the window shows now.
// Errors: candidate.person_only (caller is not the person), proof_e.not_kept (no kept chart), candidate.stale (main
// moved after the result was shown, or `current` differs from the brief the run wrote from); nothing is written then.
inline constexpr const char* kApplyEvent = "proof_e.apply";
Result<ws::CommitResult> applyKept(ws::WorkspaceService& service, const Run& run, const ai::brief::Brief& current, const ws::Actor& caller);

// MG-4260: the brief the run wrote from, as an event on `main` of another song (the new-song window stores the song there).
Status recordBrief(ws::WorkspaceService& service, const Run& run);

// MG-3603: Cancel of a run: main gets nothing; the draft branch keeps the send records. Marks the run cancelled.
void cancelRun(Run& run);

}  // namespace mg::orch::sentence
