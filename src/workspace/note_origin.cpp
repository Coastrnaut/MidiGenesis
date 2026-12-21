#include "midigenesis/workspace/note_origin.h"

#include <algorithm>
#include <map>
#include <optional>
#include <string_view>
#include <tuple>

#include "midigenesis/workspace/merge_numbers.h"

namespace mg::ws {
namespace {

struct Placed {
    Note note;
    StableId track = 0;
};

struct Version {
    std::string problem;  // not empty: cannot be read
    std::map<StableId, Placed> notes;
    std::vector<std::string> parents;
    std::string author, scope, contentHash;
    std::string target;  // of an undo, redo or restore
    RememberedNumbers numbers;
};

// The music of a note. A lock and the name of its motif do not count.
auto music(const Placed& p) {
    return std::tuple(p.track, p.note.start, p.note.duration, p.note.pitch, p.note.velocity, p.note.articulation, p.note.releaseVelocity);
}

// The number that an item of version `v` has in the version `other`, which was merged or taken into `v`.
StableId numberThere(const Version& v, const std::string& other, StableId id) {
    const auto known = v.numbers.find(other);
    if (known == v.numbers.end()) return id;
    for (const auto& [there, here] : known->second)
        if (here == id) return there;
    return id;
}

// "<word> rev_... rest" -> "rev_...", else empty.
std::string namedIn(const std::string& scope, std::string_view word) {
    if (scope.rfind(word, 0) != 0) return {};
    return scope.substr(word.size(), scope.find(' ', word.size()) - word.size());
}

class Walk {
public:
    explicit Walk(WorkspaceService& service) : service_(service) {}

    void origin(NoteOrigin& out, std::string revision, StableId id) {
        for (;;) {
            const Version& v = at(revision);
            if (!v.problem.empty()) return unknown(out, revision, v.problem);
            const Placed here = v.notes.at(id);
            // Undo, redo and restore bring back an older version: the note comes from there.
            if (!v.target.empty()) {
                const Version& t = at(v.target);
                if (!t.problem.empty()) return unknown(out, v.target, t.problem);
                if (sameIn(t, id, here)) {
                    revision = v.target;
                    continue;
                }
            }
            if (const std::string candidate = namedIn(v.scope, "promote "); !candidate.empty() && !inFirstParent(v, id, here)) {
                if (accepted(out, revision, v, candidate, id, here) || !out.unknown.empty()) return;
            }
            bool found = false;
            for (std::size_t i = 0; i < v.parents.size() && !found; ++i) {
                const Version& p = at(v.parents[i]);
                if (!p.problem.empty()) return unknown(out, v.parents[i], p.problem);
                const StableId there = i == 0 ? id : numberThere(v, v.parents[i], id);
                Placed want = here;
                if (i > 0) want.track = numberThere(v, v.parents[i], here.track);
                if (!sameIn(p, there, want)) continue;
                revision = v.parents[i];
                id = there;
                found = true;
            }
            if (found) continue;
            // This version wrote the note.
            if (const std::string candidate = namedIn(v.scope, "partial "); !candidate.empty())
                if (accepted(out, revision, v, candidate, id, here) || !out.unknown.empty()) return;
            if (out.version.empty()) {
                out.version = revision;
                out.author = v.author;
            }
            // An earlier form of it may have been accepted.
            if (v.parents.empty() || !at(v.parents[0]).notes.count(id)) return;
            revision = v.parents[0];
        }
    }

private:
    static bool sameIn(const Version& v, StableId id, const Placed& want) {
        const auto it = v.notes.find(id);
        return it != v.notes.end() && music(it->second) == music(want);
    }
    bool inFirstParent(const Version& v, StableId id, const Placed& want) { return !v.parents.empty() && sameIn(at(v.parents[0]), id, want); }

    // Records the acceptance when the candidate holds the note.
    bool accepted(NoteOrigin& out, const std::string& revision, const Version& v, const std::string& candidate, StableId id, Placed here) {
        const Version& c = at(candidate);
        if (!c.problem.empty()) {
            unknown(out, candidate, c.problem);
            return false;
        }
        here.track = numberThere(v, candidate, here.track);
        if (!sameIn(c, numberThere(v, candidate, id), here)) return false;
        out.candidate = candidate;
        out.candidateHash = c.contentHash;
        out.acceptedIn = revision;
        out.changedSince = !out.version.empty();
        if (out.version.empty()) {
            out.version = revision;
            out.author = v.author;
        }
        return true;
    }

    static void unknown(NoteOrigin& out, const std::string& revision, const std::string& why) {
        out.version.clear();
        out.author.clear();
        out.unknown = revision + ": " + why;
    }

    const Version& at(const std::string& revision) {
        const auto found = seen_.find(revision);
        return found != seen_.end() ? found->second : seen_.emplace(revision, read(revision)).first->second;
    }
    Version read(const std::string& revision) {
        Version v;
        const auto snap = service_.snapshotAt(revision);  // checks the content against its recorded hash
        const auto meta = snap.ok() ? service_.revisionMetadata(revision) : Result<RevisionMetadata>(snap.error());
        if (!meta.ok()) {
            v.problem = meta.error().code;
            return v;
        }
        for (const Track& t : snap->envelope.score.tracks)
            for (const Note& n : t.notes) v.notes[n.id] = {n, t.id};
        for (const RevisionId& p : snap->revision.parents) v.parents.push_back(p.str());
        v.author = meta->author;
        v.scope = snap->revision.scope;
        v.contentHash = snap->revision.envelopeHash;
        if (meta->target) v.target = meta->target->str();
        v.numbers = rememberedNumbers(snap->envelope.score);
        return v;
    }

    WorkspaceService& service_;
    std::map<std::string, Version> seen_;
};

}  // namespace

Result<std::vector<NoteOrigin>> noteOrigins(WorkspaceService& service, const Snapshot& shown, StableId track, int firstBar, int lastBar) {
    using R = Result<std::vector<NoteOrigin>>;
    const Composition& song = shown.envelope.score;
    const auto part = std::find_if(song.tracks.begin(), song.tracks.end(), [&](const Track& t) { return t.id == track; });
    if (part == song.tracks.end()) return R::fail("ws.lineage.track", "the song has no track " + std::to_string(track));
    if (firstBar < 1 || lastBar < firstBar || lastBar > song.totalBars())
        return R::fail("ws.lineage.bars", "the bars must be inside the song (1-" + std::to_string(song.totalBars()) + ")");
    const Tick from = song.timeMap.barToTick(firstBar - 1), to = song.timeMap.barToTick(lastBar);
    Walk walk(service);
    std::vector<NoteOrigin> out;
    for (const Note& n : part->notes) {
        if (n.start < from || n.start >= to) continue;
        NoteOrigin o;
        o.note = n.id;
        o.start = n.start;
        o.bar = song.timeMap.tickToBar(n.start).bar + 1;
        o.pitch = n.pitch;
        walk.origin(o, shown.revision.id.str(), n.id);
        out.push_back(std::move(o));
    }
    std::sort(out.begin(), out.end(),
              [](const NoteOrigin& a, const NoteOrigin& b) { return std::tuple(a.start, a.pitch, a.note) < std::tuple(b.start, b.pitch, b.note); });
    return out;
}

Json noteOriginsJson(const std::vector<NoteOrigin>& origins) {
    Json out = Json::array();
    for (const NoteOrigin& o : origins) {
        Json j = Json::object();
        j["note"] = Json(static_cast<std::int64_t>(o.note));
        j["start"] = Json(static_cast<std::int64_t>(o.start));
        j["bar"] = Json(o.bar);
        j["pitch"] = Json(o.pitch);
        j["version"] = Json(o.version);
        j["author"] = Json(o.author);
        j["candidate"] = Json(o.candidate);
        j["candidate_hash"] = Json(o.candidateHash);
        j["accepted_in"] = Json(o.acceptedIn);
        j["changed_since"] = Json(o.changedSince);
        j["unknown"] = Json(o.unknown);
        out.push(std::move(j));
    }
    return out;
}

}  // namespace mg::ws
