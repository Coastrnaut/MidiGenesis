#pragma once
// MG-3578: candidate records. Every staged change carries where it came from (parents, tool, version, parameters, seed),
// what it was made on (base token and event hash), what it holds (result event hash, scope, the notes it adds and
// removes) and whether the person approved it. The store keeps, edits and discards candidates by hash, approves each at
// most once (one approved child per parent) and undoes exactly. It never writes the song: approve returns the exact result
// for the caller to commit through the existing approval path. Part of mg_core: no Qt, no I/O, no provider calls.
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
    CandidateApproval approval;
};

std::string recordText(const CandidateRecord& r);  // fixed field order, the approval left out
std::string recordHash(const CandidateRecord& r);  // SHA-256 hex of recordText

class CandidateStore {
public:
    // candidate.unchanged (the result equals the base), candidate.duplicate.
    Result<std::string> keep(const ScopedProposal& proposal, CandidateDetails details);
    // A child of `parentId` with the parent's base, base token and scope; parentIds = {parentId}.
    // candidate.unknown, candidate.unchanged, candidate.duplicate.
    Result<std::string> edit(const std::string& parentId, const Composition& result, CandidateDetails details);
    // candidate.unknown, candidate.approved.
    Status discard(const std::string& id);
    // The exact stored result, once. Checks in order: candidate.unknown, candidate.altered (record, result or base no
    // longer match their hashes), candidate.applied, candidate.sibling_approved, candidate.stale (token or event hash of
    // `current` differ from the base).
    Result<Composition> approve(const std::string& id, const Composition& current, const std::string& currentToken,
                                const std::string& approver, const std::string& label);
    // The exact base when the candidate is approved and `current` is at its result; candidate.unknown, candidate.stale.
    Result<Composition> undo(const std::string& id, const Composition& current) const;
    // A candidate brought in from outside, stored as given (not re-hashed); candidate.duplicate.
    Status adopt(CandidateRecord record, Composition base, Composition result);
    const CandidateRecord* find(const std::string& id) const;
    std::size_t size() const { return entries_.size(); }

private:
    struct Entry {
        CandidateRecord record;
        Composition base, result;
    };
    Result<std::string> store(CandidateRecord record, const Composition& base, const Composition& result);
    std::map<std::string, Entry> entries_;
};

}  // namespace mg::edit
