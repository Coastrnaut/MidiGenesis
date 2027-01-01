#pragma once
// MG-3578: candidate records. Every staged change carries where it came from (parents, tool, version, parameters, seed),
// what it was made on (base token and event hash), what it holds (result event hash, scope, the notes it adds and
// removes) and whether the person approved it. The store keeps, edits and discards candidates by hash, approves each at
// most once (one approved child per parent) and undoes exactly. It never writes the song: reserve returns the exact result
// for the caller to commit through the existing approval path, then confirm records it (MG-3579 F2: two steps). Part of mg_core: no Qt, no I/O, no provider calls.
// Contract: specs/3578-mg-3578-candidate-records/contracts/candidate-store.md.
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/generators/edit.h"

namespace mg::edit {

struct CandidateDetails {
    std::vector<std::string> parentIds;           // empty for a root candidate
    std::string tool;                             // e.g. "generator.apply"
    int toolVersion = 1;                          // >= 1
    std::map<std::string, std::string> parameters;  // sorted by name; no credentials, prompts or transcripts
    std::uint64_t seed = 0;
};

struct CandidateApproval {
    bool approved = false;
    std::string approver;  // label of who approved (the person)
    std::string label;     // the change label written with it
};

struct CandidateRecord {
    std::string id;  // recordHash of the fields below except the approval
    CandidateDetails details;
    std::string baseToken;
    std::string baseHash;    // canonicalEventHash(base)
    std::string resultHash;  // canonicalEventHash(result)
    RegenScope scope;
    std::vector<StableId> added, removed;  // note ids in the scope tracks, ascending
    // MG-4132/4133: songContentHash(result), set only when the result differs from its base in something besides notes
    // (controllers, tempo, sections, locks, ...); empty otherwise, so notes-only records and every record kept before keep
    // their record text, id and hashes.
    std::string resultContent;
    // MG-5404: the proposal's rule for early first notes (0 = start tick, as in every record kept before); its children are checked by it.
    // Not in the record text, so ids stay; it is stored beside it only when it is not 0.
    int earlyNotes = 0;
    CandidateApproval approval;
};

std::string recordText(const CandidateRecord& r);  // fixed field order, the approval left out
std::string recordHash(const CandidateRecord& r);  // SHA-256 hex of recordText

// MG-4132: what differs between two versions of a song, in the fixed order notes, articulation, controllers, tempo or
// metre, key, sections, chords, tracks, locks, other. The id counter (nextId) is left out; empty when nothing else differs.
// Bends are controller events. A difference no other kind explains is "other", so nothing is missed.
std::vector<std::string> songChanges(const Composition& from, const Composition& to);
std::string songChangeText(const std::vector<std::string>& kinds);  // the kinds joined by ", "
std::string songContentHash(const Composition& c);                  // SHA-256 hex of the canonical JSON without nextId

class CandidateStore {
public:
    // candidate.unchanged (the result equals the base in everything but the id counter, MG-4133), candidate.duplicate.
    Result<std::string> keep(const ScopedProposal& proposal, CandidateDetails details);
    // A child of `parentId` with the parent's base, base token, scope and protected notes; parentIds = {parentId}.
    // candidate.unknown, the scope and lock check of makeScopedProposal against the parent's scope
    // (regen.outside_scope, regen.lock_violation), candidate.unchanged, candidate.duplicate.
    Result<std::string> edit(const std::string& parentId, const Composition& result, CandidateDetails details);
    // candidate.unknown, candidate.approved (approved or reserved).
    Status discard(const std::string& id);
    // MG-3579 (second read F2): approval is two steps. reserve() returns the exact stored result and holds the candidate;
    // the caller commits it to the song and then calls confirm(), or release() when the commit failed. Checks in order:
    // candidate.unknown, candidate.altered (record, result or base no longer match their hashes), candidate.applied,
    // candidate.reserved (already held), candidate.sibling_approved (another child of a parent is approved or held),
    // candidate.stale (the token differs, or `current` differs from the base in anything, MG-4132: the reason names what).
    Result<Composition> reserve(const std::string& id, const Composition& current, const std::string& currentToken,
                                const std::string& approver, const std::string& label);
    // MG-3012: reserve's checks, in the same order and with the same codes, holding nothing (the proposal screen's
    // question before Apply).
    Status check(const std::string& id, const Composition& current, const std::string& currentToken) const;
    // Records the approval of a reserved candidate; candidate.unknown, candidate.not_reserved.
    Status confirm(const std::string& id);
    // Drops a reservation (the commit failed); candidate.unknown, candidate.not_reserved.
    Status release(const std::string& id);
    // The exact base when the candidate is approved and `current` is at its result in everything but the id counter
    // (MG-4132), and the approval is cleared so the candidate and its siblings can be used again; candidate.unknown,
    // candidate.stale (the reason names what changed after Apply).
    Result<Composition> undo(const std::string& id, const Composition& current);
    // A candidate brought in from outside, stored as given (not re-hashed). The scope and lock check of
    // makeScopedProposal against the record's scope (regen.outside_scope, regen.lock_violation), candidate.duplicate.
    Status adopt(CandidateRecord record, Composition base, Composition result);
    // MG-3590: a record read back from the project's saved candidates, approval included. Refused unless the record still
    // hashes to its id and the base and result still match their hashes (candidate.altered); candidate.duplicate. No
    // scope check is run again: it ran when the candidate was kept, and the record hash covers the scope.
    Status restore(CandidateRecord record, Composition base, Composition result, std::vector<StableId> extraProtected = {});
    const CandidateRecord* find(const std::string& id) const;
    const Composition* baseOf(const std::string& id) const;    // nullptr when unknown (MG-3590 previews)
    const Composition* resultOf(const std::string& id) const;  // nullptr when unknown
    const std::vector<StableId>* extraProtectedOf(const std::string& id) const;
    bool isReserved(const std::string& id) const;
    std::vector<std::string> ids() const;  // ascending
    std::size_t size() const { return entries_.size(); }

private:
    struct Entry {
        CandidateRecord record;
        Composition base, result;
        std::vector<StableId> extraProtected;  // the proposal's protected notes (not part of the record)
        bool reserved = false;
        CandidateApproval pending;  // who and what label, until confirm()
    };
    Result<std::string> store(CandidateRecord record, const Composition& base, const Composition& result,
                              std::vector<StableId> extraProtected);
    std::map<std::string, Entry> entries_;
};

}  // namespace mg::edit
