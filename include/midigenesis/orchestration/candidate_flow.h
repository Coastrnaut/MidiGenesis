#pragma once
// MG-3590: the one path from a proposed change to the song. Every change an AI verb (MG-3589), Use variant, a generate tool
// or an autonomous run proposes is kept here as an MG-3578 candidate record before it can reach the song, saved with the
// project in the existing workspace candidate storage (blob kind candidate, schema mg.candidate/2; MG-363's
// mg.candidate/1 records are still listed, read-only, as legacy). Applying is the person's action: reserve, one workspace
// commit of the exact stored result with the person's approval (the approval record is written in the same transaction),
// then confirm; a failed commit releases the reservation and the song is unchanged. Reservations are never saved. Part of
// mg_core: no Qt, no network, no provider calls. Contract: specs/3590-mg-3590-candidate-store-wiring/contracts/candidate-flow.md.
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/generators/candidate_record.h"
#include "midigenesis/workspace/approval_author.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

inline constexpr const char* kCandidateRecordSchemaV2 = "mg.candidate/2";
inline constexpr const char* kCandidateFlowEventSchema = "mg.candidate.event/2";
inline constexpr const char* kCandidateKeptEvent = "candidate.kept";
inline constexpr const char* kCandidateApprovedEvent = "candidate.approved";
inline constexpr const char* kCandidateUndoneEvent = "candidate.undone";
inline constexpr const char* kCandidateDiscardedEvent = "candidate.discarded";

enum class CandidateSource { AiVerb, Variant, Tool, Autonomy };
const char* candidateSourceName(CandidateSource s);  // ai_verb | variant | tool | autonomy
std::optional<CandidateSource> candidateSourceFromName(std::string_view name);

enum class CandidateState { Open, Reserved, Approved, Orphan, Legacy };
const char* candidateStateName(CandidateState s);  // open | reserved | approved | orphan | legacy

// MG-4428: a person's edit of a model's candidate: whose candidate it was, and the notes of the child (ascending) that the
// person wrote or changed, in this edit or in an earlier one.
struct CandidateEdit {
    std::string model;  // by ws::modelLabel
    std::vector<StableId> personNotes;
};

// One saved candidate: the MG-3578 record (approval included) plus where it came from and what it was made on.
struct FlowCandidate {
    edit::CandidateRecord record;  // record.id is the candidate id (the record hash); legacy: the MG-363 record hash
    CandidateSource source = CandidateSource::Tool;
    std::string branch;          // branch id the candidate was made for
    std::string baseRevision;    // "rev_..." of the base ("" when it was not found: orphan)
    std::int64_t createdAt = 0;  // Unix ms
    std::vector<StableId> extraProtected;
    std::string note;            // shown in the preview, e.g. "theme cloned for Lead/chorus"
    CandidateState state = CandidateState::Open;
    bool legacy = false;
    std::string blobHash;        // the saved record blob
    std::optional<CandidateEdit> edit;  // MG-4428: optional field editedBy; records without it read as before
};

// mg.candidate/2 bytes: the record fields, source, branch, base revision, time, protected notes, note, and the exact base
// and result scores. Never prompts, transcripts or credentials (the parameters are the caller's, filtered by keep()).
Json flowCandidateToJson(const FlowCandidate& c, const Composition& base, const Composition& result);
struct ParsedFlowCandidate {
    FlowCandidate candidate;
    Composition base, result;
};
Result<ParsedFlowCandidate> flowCandidateFromJson(const Json& j);  // candidate.record

// MG-4186: a kept record of the branch that cannot be read or restored. It stays stored as it is; it is not usable (apply
// and discard refuse it as candidate.unknown). number = its 1-based place among the branch's kept records in keeping order.
// code: the store's code (fetch), candidate.record (not a readable record), candidate.altered (names another id or no longer
// matches its scores) or the restore's own code. reason: fixed words, never the record's bytes.
struct DamagedCandidate {
    int number = 0;
    std::string id;
    std::string code;
    std::string reason;
};

// MG-3012: the proposal screen's question before Apply. When not applicable, `code` is the code Apply would refuse with
// (the first failing check, in Apply's order) and `reason` its plain words; both are empty when applicable.
struct ApplyAnswer {
    bool applicable = false;
    std::string code;
    std::string reason;
};

class CandidateFlow {
public:
    using Clock = std::function<std::int64_t()>;
    // Reads every saved candidate of `branch` (name or id); none is applied. FR-014: a candidate without a saved approval
    // whose result is the head's notes and whose id the head's change label names is recorded as approved (the stop
    // between commit and confirmation); otherwise it stays open.
    static Result<CandidateFlow> open(ws::WorkspaceService& service, std::string branch, ws::IdGenerator& ids = ws::processIdGenerator(),
                                      Clock clock = {});

    // Keeps a proposal (scope and lock checked by its maker) and saves it before returning. Parameters whose name or value
    // looks like a credential, prompt or transcript are refused (candidate.parameters). Refusals: candidate.unchanged,
    // candidate.duplicate, candidate.parameters, ws.store.*.
    Result<std::string> keep(const edit::ScopedProposal& proposal, edit::CandidateDetails details, CandidateSource source,
                             std::string note = {});
    // A child of a kept candidate (the person's edit of it): as edit::CandidateStore::edit, saved like keep(). MG-4428: when
    // the parent is a model's work, or an edit of one, the child records the model and the person's notes.
    Result<std::string> keepEdit(const std::string& parentId, const Composition& result, edit::CandidateDetails details,
                                 CandidateSource source, std::string note = {});
    // Oldest first, legacy (mg.candidate/1) records after the others.
    std::vector<FlowCandidate> list() const;
    const FlowCandidate* find(const std::string& id) const;
    const Composition* baseOf(const std::string& id) const;
    const Composition* resultOf(const std::string& id) const;

    // The person's Apply. Refusals (song unchanged): candidate.person_only (an agent or the system), candidate.legacy,
    // candidate.orphan, and those of reserve (candidate.unknown, candidate.altered, candidate.applied, candidate.reserved,
    // candidate.sibling_approved, candidate.stale); a failed commit releases the reservation and returns its error.
    Result<ws::CommitResult> apply(const std::string& id, const ws::Actor& person, const std::string& label);
    // MG-3012: whether `actor` can apply candidate `id` now, without applying it: Apply's checks in Apply's order
    // (candidate.person_only, re-read, candidate.unknown, candidate.legacy, candidate.orphan, the chart patch rechecks,
    // then the store's checks against the head). Nothing is stored or held. An error only when the store cannot be read.
    Result<ApplyAnswer> applyCheck(const std::string& id, const ws::Actor& actor);
    // candidate.unknown, candidate.approved, candidate.legacy.
    Status discard(const std::string& id);
    // Restores the exact base as a new version and clears the approval: candidate.person_only, candidate.unknown,
    // candidate.stale (not applied, or the song is not at its result), candidate.orphan.
    Result<ws::CommitResult> undo(const std::string& id, const ws::Actor& person);
    // Re-reads the saved candidates (another window may have applied one). MG-4186: a kept record that cannot be read or
    // restored is set aside in damaged() and the reading goes on; only a failure of the store as a whole fails it.
    Status reload();
    // MG-5284 (FR-002): the discarded candidates of the branch whose records can still be read, in keep order. Their records stay
    // stored; a stored answer that one of them names is in the song already. Not usable (apply and discard refuse them).
    const std::vector<FlowCandidate>& discarded() const { return discarded_; }
    // MG-4186: the damaged kept records of the last reading, in number order.
    const std::vector<DamagedCandidate>& damaged() const { return damaged_; }
    // MG-4186: the kept record's number (see DamagedCandidate), 0 when the id was not kept on this branch.
    int keptNumber(const std::string& id) const;

    // MG-4428: the edit recorded with a kept candidate of the branch, also a discarded one (its versions stay in the
    // history); nullptr when there is none or the record is damaged.
    const CandidateEdit* editOf(const std::string& id) const;

    const edit::CandidateStore& store() const { return store_; }

private:
    CandidateFlow(ws::WorkspaceService& service, std::string branch, ws::IdGenerator& ids, Clock clock)
        : service_(&service), branch_(std::move(branch)), ids_(&ids), clock_(std::move(clock)) {}
    Result<std::string> save(const std::string& id, CandidateSource source, std::string note, std::optional<CandidateEdit> edit = {});
    // MG-3012: Apply's flow-level checks in order (person_only, re-read, unknown, legacy, orphan, chart patch rechecks),
    // shared by apply() and applyCheck(). The outer error is a store failure; the inner one is the refusal.
    Result<std::optional<Error>> flowRefusal(const std::string& id, const ws::Actor& actor);
    Status appendEvent(ws::StoreTransaction& tx, const char* kind, const std::string& id, const std::string& extra);
    Result<ws::EventRecord> makeEvent(const char* kind, const std::string& id, const std::string& extra);
    std::optional<std::string> revisionOfToken(const std::string& token);
    ws::WorkspaceService* service_;
    std::string branch_;
    std::string branchId_;
    ws::IdGenerator* ids_;
    Clock clock_;
    edit::CandidateStore store_;
    std::vector<FlowCandidate> entries_;  // in keep order, mirrors store_ (approval state follows it)
    std::vector<FlowCandidate> legacy_;
    std::vector<FlowCandidate> discarded_;  // MG-5284
    std::vector<DamagedCandidate> damaged_;    // MG-4186
    std::map<std::string, int> keptNumbers_;   // MG-4186: id -> number
    std::map<std::string, CandidateEdit> edits_;  // MG-4428: id -> edit, discarded candidates included
};

// The label written with an applied candidate's version: "<label> [candidate <id>]" (FR-014 reads it back).
std::string candidateChangeLabel(const std::string& label, const std::string& id);

// MG-4146: the model label of a candidate that is a model's work (its parameters name a provider, or its source is
// ai_verb), reduced by ws::modelLabel (ws::kUnknownModel when none is named); nullopt for the person's or an offline
// engine's work. Apply stores it as the approval's provider {"candidate.<source>", label}. MG-4428: for a person's edit of
// a model's candidate the recorded model; Apply stores {"candidate.edited", label}.
std::optional<std::string> candidateModel(const FlowCandidate& c);
// MG-4146 (AC-5): the lookup for approvals stored before the model was named: an approval without a provider whose reason
// ends "[candidate <id>]" is the model's work when the candidate kept on its branch is (candidateModel), the person's when
// it is not, and of unknown author when the candidate or the branch's candidates cannot be read. MG-4428: for an edited
// candidate the model's, with the person's notes named; unknown when its record cannot be read. Reads only; opens each
// branch's candidates once, when first asked. `service` must outlive the lookup.
ws::ApprovalAuthorLookup approvalAuthorLookup(ws::WorkspaceService& service);

}  // namespace mg::orch
