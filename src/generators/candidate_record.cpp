// MG-3578: candidate records and their store (see candidate_record.h).
#include "midigenesis/generators/candidate_record.h"

#include <algorithm>
#include <set>

#include "midigenesis/core/project.h"

namespace mg::edit {
namespace {

std::string joinIds(const std::vector<StableId>& ids) {
    std::string s;
    for (std::size_t i = 0; i < ids.size(); ++i) s += (i ? "," : "") + std::to_string(ids[i]);
    return s;
}

const Track* trackById(const Composition& c, StableId id) {
    for (const auto& t : c.tracks)
        if (t.id == id) return &t;
    return nullptr;
}

bool hasNote(const std::vector<Note>& notes, const Note& n) { return std::find(notes.begin(), notes.end(), n) != notes.end(); }

// Notes of the scope tracks the result adds and removes against the base (ascending ids, each once).
void changesOf(const Composition& base, const Composition& result, const RegenScope& scope, std::vector<StableId>& added,
               std::vector<StableId>& removed) {
    std::set<StableId> a, r;
    for (StableId tid : scope.tracks) {
        const Track* bt = trackById(base, tid);
        const Track* rt = trackById(result, tid);
        const std::vector<Note> none;
        const auto& bn = bt ? bt->notes : none;
        const auto& rn = rt ? rt->notes : none;
        for (const auto& n : rn)
            if (!hasNote(bn, n)) a.insert(n.id);
        for (const auto& n : bn)
            if (!hasNote(rn, n)) r.insert(n.id);
    }
    added.assign(a.begin(), a.end());
    removed.assign(r.begin(), r.end());
}

Error refusal(std::string code, const std::string& what) { return Error{std::move(code), what + "; nothing was changed"}; }

}  // namespace

std::string recordText(const CandidateRecord& r) {
    std::string t = "candidate-record 1\n";
    t += "parents " + std::to_string(r.details.parentIds.size());
    for (const auto& p : r.details.parentIds) t += " " + p;
    t += "\ntool " + r.details.tool + "\ntool-version " + std::to_string(r.details.toolVersion) + "\n";
    for (const auto& [k, v] : r.details.parameters)
        t += "param " + std::to_string(k.size()) + ":" + k + "=" + std::to_string(v.size()) + ":" + v + "\n";
    t += "seed " + std::to_string(r.details.seed) + "\n";
    t += "base-token " + r.baseToken + "\nbase-hash " + r.baseHash + "\nresult-hash " + r.resultHash + "\n";
    t += "scope " + regenScopeText(r.scope) + "\n";
    t += "added " + joinIds(r.added) + "\nremoved " + joinIds(r.removed) + "\n";
    return t;
}

std::string recordHash(const CandidateRecord& r) { return sha256Hex(recordText(r)); }

Result<std::string> CandidateStore::store(CandidateRecord record, const Composition& base, const Composition& result) {
    record.baseHash = canonicalEventHash(base);
    record.resultHash = canonicalEventHash(result);
    if (record.baseHash == record.resultHash) return refusal("candidate.unchanged", "this candidate changes no note of the song");
    changesOf(base, result, record.scope, record.added, record.removed);
    record.approval = CandidateApproval{};
    record.id = recordHash(record);
    if (entries_.count(record.id)) return refusal("candidate.duplicate", "this candidate is already kept");
    const std::string id = record.id;
    entries_.emplace(id, Entry{std::move(record), base, result});
    return id;
}

Result<std::string> CandidateStore::keep(const ScopedProposal& proposal, CandidateDetails details) {
    CandidateRecord r;
    r.details = std::move(details);
    r.baseToken = proposal.baseToken;
    r.scope = proposal.scope;
    return store(std::move(r), proposal.base, proposal.result);
}

Result<std::string> CandidateStore::edit(const std::string& parentId, const Composition& result, CandidateDetails details) {
    auto it = entries_.find(parentId);
    if (it == entries_.end()) return refusal("candidate.unknown", "there is no candidate " + parentId);
    CandidateRecord r;
    r.details = std::move(details);
    r.details.parentIds = {parentId};
    r.baseToken = it->second.record.baseToken;
    r.scope = it->second.record.scope;
    const Composition base = it->second.base;  // copy: store() may rehash the map
    return store(std::move(r), base, result);
}

Status CandidateStore::discard(const std::string& id) {
    auto it = entries_.find(id);
    if (it == entries_.end()) return refusal("candidate.unknown", "there is no candidate " + id);
    if (it->second.record.approval.approved) return refusal("candidate.approved", "an approved candidate is kept with the song's history");
    entries_.erase(it);
    return okStatus();
}

Result<Composition> CandidateStore::approve(const std::string& id, const Composition& current, const std::string& currentToken,
                                            const std::string& approver, const std::string& label) {
    auto it = entries_.find(id);
    if (it == entries_.end()) return refusal("candidate.unknown", "there is no candidate " + id);
    Entry& e = it->second;
    if (recordHash(e.record) != id || e.record.id != id || canonicalEventHash(e.result) != e.record.resultHash ||
        canonicalEventHash(e.base) != e.record.baseHash)
        return refusal("candidate.altered", "this candidate no longer matches its record");
    if (e.record.approval.approved) return refusal("candidate.applied", "this candidate was already applied");
    const auto& parents = e.record.details.parentIds;
    for (const auto& [otherId, other] : entries_) {
        if (otherId == id || !other.record.approval.approved) continue;
        for (const auto& p : other.record.details.parentIds)
            if (std::find(parents.begin(), parents.end(), p) != parents.end())
                return refusal("candidate.sibling_approved", "another version of " + p + " was already approved");
    }
    if (currentToken != e.record.baseToken || canonicalEventHash(current) != e.record.baseHash)
        return refusal("candidate.stale", "the song changed after this candidate was made");
    e.record.approval = CandidateApproval{true, approver, label};
    return e.result;
}

Result<Composition> CandidateStore::undo(const std::string& id, const Composition& current) const {
    auto it = entries_.find(id);
    if (it == entries_.end()) return refusal("candidate.unknown", "there is no candidate " + id);
    const Entry& e = it->second;
    if (!e.record.approval.approved || canonicalEventHash(current) != e.record.resultHash)
        return refusal("candidate.stale", "the song is not at this candidate's result");
    return e.base;
}

Status CandidateStore::adopt(CandidateRecord record, Composition base, Composition result) {
    if (entries_.count(record.id)) return refusal("candidate.duplicate", "this candidate is already kept");
    const std::string id = record.id;
    entries_.emplace(id, Entry{std::move(record), std::move(base), std::move(result)});
    return okStatus();
}

const CandidateRecord* CandidateStore::find(const std::string& id) const {
    auto it = entries_.find(id);
    return it == entries_.end() ? nullptr : &it->second.record;
}

}  // namespace mg::edit
