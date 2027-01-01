// MG-3578: candidate records and their store (see candidate_record.h).
#include "midigenesis/generators/candidate_record.h"

#include <algorithm>
#include <map>
#include <set>

#include "midigenesis/core/project.h"
#include "midigenesis/core/region_locks.h"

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

// MG-4132: the song as stored, with the id counter left out (it moves when ids are handed out and is not content).
Json canonicalSong(const Composition& c) {
    Composition x = c;
    x.nextId = 0;
    return toJson(x);
}

// A copy without lock flags, so a lock change is named "locks" and not also "sections" or "chords".
template <class T>
std::vector<T> unlocked(std::vector<T> v) {
    for (auto& e : v) e.locked = false;
    return v;
}

template <class T>
bool lockFlagsDiffer(const std::vector<T>& a, const std::vector<T>& b) {
    if (a.size() != b.size()) return false;  // a list of another length is a change of its own kind
    for (std::size_t i = 0; i < a.size(); ++i)
        if (a[i].locked != b[i].locked) return true;
    return false;
}

std::string metaValue(const Composition& c, const char* key) {
    auto it = c.metadata.find(key);
    return it == c.metadata.end() ? std::string() : it->second;
}

// MG-4133 FR-002: the chart's stored text and its hashes ("mgchart." keys); a difference there is a change besides notes.
bool chartTextDiffers(const Composition& a, const Composition& b) {
    auto chartText = [](const Composition& c) {
        auto m = c.metadata;
        std::erase_if(m, [](const auto& kv) { return kv.first.rfind("mgchart.", 0) != 0; });
        return m;
    };
    return chartText(a) != chartText(b);
}

}  // namespace

std::vector<std::string> songChanges(const Composition& from, const Composition& to) {
    static const char* const kKinds[] = {"notes", "articulation", "controllers", "tempo or metre", "key",
                                         "sections", "chords", "tracks", "locks", "other"};
    const Json a = canonicalSong(from), b = canonicalSong(to);
    if (a == b) return {};
    std::set<std::string> k;
    if (canonicalEventHash(from) != canonicalEventHash(to)) k.insert("notes");
    std::map<StableId, const Track*> other;
    for (const auto& t : to.tracks) other[t.id] = &t;
    std::vector<StableId> orderFrom, orderTo;
    for (const auto& t : from.tracks) orderFrom.push_back(t.id);
    for (const auto& t : to.tracks) orderTo.push_back(t.id);
    if (orderFrom != orderTo) k.insert("tracks");
    auto shell = [](const Track& t) {
        Track s = t;
        s.notes.clear();
        s.controls.clear();
        s.locked = false;
        return s;
    };
    for (const auto& x : from.tracks) {
        auto it = other.find(x.id);
        if (it == other.end()) continue;  // a removed track is named by the order check above
        const Track& y = *it->second;
        if (!(shell(x) == shell(y))) k.insert("tracks");
        if (x.controls != y.controls) k.insert("controllers");
        if (x.locked != y.locked) k.insert("locks");
        std::map<StableId, const Note*> notes;
        for (const auto& n : x.notes) notes[n.id] = &n;
        for (const auto& n : y.notes) {
            auto f = notes.find(n.id);
            if (f == notes.end()) continue;
            const Note& m = *f->second;
            if (m.locked != n.locked) k.insert("locks");
            if (m.start == n.start && m.duration == n.duration && m.pitch == n.pitch && m.velocity == n.velocity &&
                (m.articulation != n.articulation || m.releaseVelocity != n.releaseVelocity || m.motifId != n.motifId))
                k.insert("articulation");
        }
    }
    if (!(a["time"] == b["time"]) || from.tempoDeclared != to.tempoDeclared) k.insert("tempo or metre");
    if (!(from.key == to.key) || from.keyChanges != to.keyChanges || from.keyDeclared != to.keyDeclared) k.insert("key");
    if (unlocked(from.sections) != unlocked(to.sections)) k.insert("sections");
    if (unlocked(from.chords) != unlocked(to.chords)) k.insert("chords");
    if (lockFlagsDiffer(from.sections, to.sections) || lockFlagsDiffer(from.chords, to.chords) ||
        metaValue(from, kRegionLocksKey) != metaValue(to, kRegionLocksKey))
        k.insert("locks");
    // The chart's stored text and its hashes ("mgchart." keys) follow every chart edit; they are named "other" only when
    // nothing else differs (the fallback below), so a chart edit of controllers reads "controllers", not "controllers, other".
    auto restMeta = [](const Composition& c) {
        auto m = c.metadata;
        m.erase(kRegionLocksKey);
        std::erase_if(m, [](const auto& kv) { return kv.first.rfind("mgchart.", 0) == 0; });
        return m;
    };
    if (restMeta(from) != restMeta(to) || from.motifs != to.motifs || from.title != to.title || from.seed != to.seed ||
        from.schemaVersion != to.schemaVersion)
        k.insert("other");
    if (k.empty()) k.insert("other");  // a difference no kind explains is still a difference
    std::vector<std::string> out;
    for (const char* kind : kKinds)
        if (k.count(kind)) out.push_back(kind);
    return out;
}

std::string songChangeText(const std::vector<std::string>& kinds) {
    std::string t;
    for (std::size_t i = 0; i < kinds.size(); ++i) t += (i ? ", " : "") + kinds[i];
    return t;
}

std::string songContentHash(const Composition& c) { return sha256Hex(canonicalSong(c).dump()); }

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
    if (!r.resultContent.empty()) t += "result-content " + r.resultContent + "\n";  // MG-4133: absent in older records
    return t;
}

std::string recordHash(const CandidateRecord& r) { return sha256Hex(recordText(r)); }

Result<std::string> CandidateStore::store(CandidateRecord record, const Composition& base, const Composition& result,
                                          std::vector<StableId> extraProtected) {
    record.baseHash = canonicalEventHash(base);
    record.resultHash = canonicalEventHash(result);
    // MG-4133: unchanged only when nothing but the id counter differs; a change besides notes carries a whole-result hash.
    const auto kinds = songChanges(base, result);
    if (kinds.empty()) return refusal("candidate.unchanged", "this candidate changes nothing in the song");
    // The kinds' wording folds the chart text into the musical kinds; the hash does not (two chart edits with equal notes
    // and different chart text are two candidates).
    const bool notesOnly = kinds == std::vector<std::string>{"notes"} && !chartTextDiffers(base, result);
    record.resultContent = notesOnly ? std::string() : songContentHash(result);
    changesOf(base, result, record.scope, record.added, record.removed);
    record.approval = CandidateApproval{};
    record.id = recordHash(record);
    if (entries_.count(record.id)) return refusal("candidate.duplicate", "this candidate is already kept");
    const std::string id = record.id;
    Entry e;
    e.record = std::move(record);
    e.base = base;
    e.result = result;
    e.extraProtected = std::move(extraProtected);
    entries_.emplace(id, std::move(e));
    return id;
}

Result<std::string> CandidateStore::keep(const ScopedProposal& proposal, CandidateDetails details) {
    CandidateRecord r;
    r.details = std::move(details);
    r.baseToken = proposal.baseToken;
    r.scope = proposal.scope;
    r.earlyNotes = proposal.earlyNotes;
    return store(std::move(r), proposal.base, proposal.result, proposal.extraProtected);
}

Result<std::string> CandidateStore::edit(const std::string& parentId, const Composition& result, CandidateDetails details) {
    auto it = entries_.find(parentId);
    if (it == entries_.end()) return refusal("candidate.unknown", "there is no candidate " + parentId);
    CandidateRecord r;
    r.details = std::move(details);
    r.details.parentIds = {parentId};
    r.baseToken = it->second.record.baseToken;
    r.scope = it->second.record.scope;
    r.earlyNotes = it->second.record.earlyNotes;
    // F3b: the same scope and lock check as makeScopedProposal, against the parent's scope and protected notes.
    // MG-4145: a kept AI edit may change more than notes (controllers, bends, its chart text; MG-4133), and its child keeps
    // that. So the child is checked against the song's notes with everything else as the parent has it.
    Composition before = it->second.result;
    for (auto& t : before.tracks)
        if (const auto b = std::find_if(it->second.base.tracks.begin(), it->second.base.tracks.end(), [&](const Track& x) { return x.id == t.id; });
            b != it->second.base.tracks.end())
            t.notes = b->notes;
    if (auto ok = checkScopedResult(before, result, r.scope, it->second.extraProtected, r.earlyNotes); !ok) return ok.error();
    // std::map keeps references valid when store() inserts the child, so the parent's base is passed as is.
    return store(std::move(r), it->second.base, result, it->second.extraProtected);
}

Status CandidateStore::discard(const std::string& id) {
    auto it = entries_.find(id);
    if (it == entries_.end()) return refusal("candidate.unknown", "there is no candidate " + id);
    if (it->second.record.approval.approved || it->second.reserved)
        return refusal("candidate.approved", "an approved candidate is kept with the song's history");
    entries_.erase(it);
    return okStatus();
}

Status CandidateStore::check(const std::string& id, const Composition& current, const std::string& currentToken) const {
    auto it = entries_.find(id);
    if (it == entries_.end()) return refusal("candidate.unknown", "there is no candidate " + id);
    const Entry& e = it->second;
    if (recordHash(e.record) != id || e.record.id != id || canonicalEventHash(e.result) != e.record.resultHash ||
        canonicalEventHash(e.base) != e.record.baseHash ||
        (!e.record.resultContent.empty() && songContentHash(e.result) != e.record.resultContent))
        return refusal("candidate.altered", "this candidate no longer matches its record");
    if (e.record.approval.approved) return refusal("candidate.applied", "this candidate was already applied");
    if (e.reserved) return refusal("candidate.reserved", "this candidate is already being applied");
    const auto& parents = e.record.details.parentIds;
    for (const auto& [otherId, other] : entries_) {
        if (otherId == id || (!other.record.approval.approved && !other.reserved)) continue;
        for (const auto& p : other.record.details.parentIds)
            if (std::find(parents.begin(), parents.end(), p) != parents.end())
                return refusal("candidate.sibling_approved", "another version of " + p + " was already approved");
    }
    // MG-4132: the whole song is compared with the base, not only its notes, and the reason names what changed.
    if (const auto changed = songChanges(e.base, current); !changed.empty())
        return refusal("candidate.stale", "the song changed after this candidate was made (" + songChangeText(changed) + ")");
    if (currentToken != e.record.baseToken) return refusal("candidate.stale", "the song changed after this candidate was made");
    return okStatus();
}

Result<Composition> CandidateStore::reserve(const std::string& id, const Composition& current, const std::string& currentToken,
                                            const std::string& approver, const std::string& label) {
    if (auto st = check(id, current, currentToken); !st.ok()) return st.error();  // MG-3012: one list of checks
    Entry& e = entries_.find(id)->second;
    e.reserved = true;
    e.pending = CandidateApproval{true, approver, label};
    return e.result;
}

Status CandidateStore::confirm(const std::string& id) {
    auto it = entries_.find(id);
    if (it == entries_.end()) return refusal("candidate.unknown", "there is no candidate " + id);
    if (!it->second.reserved) return refusal("candidate.not_reserved", "this candidate is not being applied");
    it->second.record.approval = it->second.pending;
    it->second.reserved = false;
    it->second.pending = CandidateApproval{};
    return okStatus();
}

Status CandidateStore::release(const std::string& id) {
    auto it = entries_.find(id);
    if (it == entries_.end()) return refusal("candidate.unknown", "there is no candidate " + id);
    if (!it->second.reserved) return refusal("candidate.not_reserved", "this candidate is not being applied");
    it->second.reserved = false;
    it->second.pending = CandidateApproval{};
    return okStatus();
}

Result<Composition> CandidateStore::undo(const std::string& id, const Composition& current) {
    auto it = entries_.find(id);
    if (it == entries_.end()) return refusal("candidate.unknown", "there is no candidate " + id);
    Entry& e = it->second;
    if (!e.record.approval.approved) return refusal("candidate.stale", "the song is not at this candidate's result");
    // MG-4132: a later change of anything (tempo, controllers, articulation, sections, locks, ...) would be dropped by
    // restoring the base, so Undo is refused and names what changed after Apply.
    if (const auto changed = songChanges(e.result, current); !changed.empty())
        return refusal("candidate.stale", "the song changed after Apply (" + songChangeText(changed) + ")");
    e.record.approval = CandidateApproval{};  // F2: the candidate and its siblings can be used again
    return e.base;
}

Status CandidateStore::adopt(CandidateRecord record, Composition base, Composition result) {
    if (entries_.count(record.id)) return refusal("candidate.duplicate", "this candidate is already kept");
    // F3b: the same scope and lock check as makeScopedProposal, against the record's scope.
    if (auto ok = checkScopedResult(base, result, record.scope, {}, record.earlyNotes); !ok) return ok;
    const std::string id = record.id;
    Entry e;
    e.record = std::move(record);
    e.base = std::move(base);
    e.result = std::move(result);
    entries_.emplace(id, std::move(e));
    return okStatus();
}

Status CandidateStore::restore(CandidateRecord record, Composition base, Composition result, std::vector<StableId> extraProtected) {
    if (recordHash(record) != record.id || canonicalEventHash(base) != record.baseHash || canonicalEventHash(result) != record.resultHash ||
        (!record.resultContent.empty() && songContentHash(result) != record.resultContent))
        return refusal("candidate.altered", "a saved candidate no longer matches its record");
    if (entries_.count(record.id)) return refusal("candidate.duplicate", "this candidate is already kept");
    const std::string id = record.id;
    Entry e;
    e.record = std::move(record);
    e.base = std::move(base);
    e.result = std::move(result);
    e.extraProtected = std::move(extraProtected);
    entries_.emplace(id, std::move(e));
    return okStatus();
}

const Composition* CandidateStore::baseOf(const std::string& id) const {
    auto it = entries_.find(id);
    return it == entries_.end() ? nullptr : &it->second.base;
}

const Composition* CandidateStore::resultOf(const std::string& id) const {
    auto it = entries_.find(id);
    return it == entries_.end() ? nullptr : &it->second.result;
}

const std::vector<StableId>* CandidateStore::extraProtectedOf(const std::string& id) const {
    auto it = entries_.find(id);
    return it == entries_.end() ? nullptr : &it->second.extraProtected;
}

bool CandidateStore::isReserved(const std::string& id) const {
    auto it = entries_.find(id);
    return it != entries_.end() && it->second.reserved;
}

std::vector<std::string> CandidateStore::ids() const {
    std::vector<std::string> out;
    for (const auto& [id, e] : entries_) out.push_back(id);
    return out;
}

const CandidateRecord* CandidateStore::find(const std::string& id) const {
    auto it = entries_.find(id);
    return it == entries_.end() ? nullptr : &it->second.record;
}

}  // namespace mg::edit
