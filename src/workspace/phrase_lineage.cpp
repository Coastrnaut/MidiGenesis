#include "midigenesis/workspace/phrase_lineage.h"

#include <algorithm>
#include <deque>
#include <map>
#include <set>
#include <tuple>

#include "midigenesis/workspace/revision_graph.h"
#include "midigenesis/workspace/utc_time.h"

namespace mg::ws {

namespace {

// A note as it sounds. Its number is left out: a merge may give a note another number while the music stays.
using Sound = std::tuple<Tick, int, Tick, int, int>;  // start, pitch, length, velocity, articulation
using Sounds = std::vector<Sound>;                    // sorted

struct Part {
    StableId id = 0;
    std::string name;
    Sounds sounds;  // in the phrase's bars
};

struct Version {
    bool readable = false;
    std::string problem;
    std::vector<Part> parts;
    std::vector<std::string> parents;
    LineageStep step;  // everything but the counts
};

const Part* findPart(const Version& v, StableId id, const std::string& name) {
    const Part* byId = nullptr;
    for (const Part& p : v.parts)
        if (p.id == id) byId = &p;
    if (byId && byId->name == name) return byId;
    for (const Part& p : v.parts)  // a merge gave the track another number
        if (p.name == name) return &p;
    return byId;  // renamed
}

int missingIn(const Sounds& from, const Sounds& in) {
    Sounds rest;
    std::set_difference(from.begin(), from.end(), in.begin(), in.end(), std::back_inserter(rest));
    return static_cast<int>(rest.size());
}

class Reader {
public:
    Reader(WorkspaceService& service, Tick from, Tick to) : service_(service), from_(from), to_(to) {}

    const Version& at(const std::string& revision) {
        const auto found = seen_.find(revision);
        return found != seen_.end() ? found->second : seen_.emplace(revision, read(revision)).first->second;
    }

private:
    Version read(const std::string& revision) {
        Version v;
        const auto snap = service_.snapshotAt(revision);  // checks the content against its recorded hash
        const auto meta = snap.ok() ? service_.revisionMetadata(revision) : Result<RevisionMetadata>(snap.error());
        if (!meta.ok()) {
            v.problem = meta.error().code;
            return v;
        }
        v.readable = true;
        for (const Track& t : snap->envelope.score.tracks) {
            Part p{t.id, t.name, {}};
            for (const Note& n : t.notes)
                if (n.start >= from_ && n.start < to_) p.sounds.emplace_back(n.start, n.pitch, n.duration, n.velocity, static_cast<int>(n.articulation));
            std::sort(p.sounds.begin(), p.sounds.end());
            v.parts.push_back(std::move(p));
        }
        for (const RevisionId& p : snap->revision.parents) v.parents.push_back(p.str());
        v.step.revision = revision;
        v.step.sequence = snap->revision.sequence;
        v.step.author = meta->author;
        v.step.authorType = meta->authorType == ActorKind::User ? "user" : meta->authorType == ActorKind::System ? "system" : "agent";
        v.step.role = meta->role;
        v.step.model = meta->provider ? meta->provider->model : meta->planOrigin ? meta->planOrigin->model : std::string();
        v.step.operation = meta->operation;
        v.step.reason = snap->revision.reason;
        v.step.createdAt = formatUtc(snap->revision.createdAt);
        v.step.parents = v.parents;
        return v;
    }

    WorkspaceService& service_;
    Tick from_, to_;
    std::map<std::string, Version> seen_;
};

const Sounds kSilent;
const Sounds& soundsOf(const Part* p) { return p ? p->sounds : kSilent; }

}  // namespace

Result<PhraseLineage> phraseLineage(WorkspaceService& service, const Snapshot& shown, StableId track, int firstBar, int lastBar) {
    using R = Result<PhraseLineage>;
    const Composition& song = shown.envelope.score;
    const auto part = std::find_if(song.tracks.begin(), song.tracks.end(), [&](const Track& t) { return t.id == track; });
    if (part == song.tracks.end()) return R::fail("ws.lineage.track", "the song has no track " + std::to_string(track));
    if (firstBar < 1 || lastBar < firstBar || lastBar > song.totalBars())
        return R::fail("ws.lineage.bars", "the bars must be inside the song (1-" + std::to_string(song.totalBars()) + ")");
    PhraseLineage out;
    out.revision = shown.revision.id.str();
    out.token = shown.token.str();
    out.track = track;
    out.trackName = part->name;
    out.firstBar = firstBar;
    out.lastBar = lastBar;
    auto declared = licenceDeclarationsOf(song);
    if (!declared.ok()) return R(declared.error());
    out.references = std::move(declared).take();

    Reader reader(service, song.timeMap.barToTick(firstBar - 1), song.timeMap.barToTick(lastBar));
    struct Next {
        std::string revision;
        StableId track;
        std::string name;
    };
    std::deque<Next> next{{out.revision, track, part->name}};
    std::set<std::string> known{out.revision};
    out.closed = true;
    while (!next.empty()) {
        const Next n = next.front();
        next.pop_front();
        const Version& v = reader.at(n.revision);
        if (!v.readable) {
            if (out.closed) {
                out.closed = false;
                out.openAt = n.revision;
                out.problem = v.problem;
            }
            continue;
        }
        ++out.walked;
        const Part* now = findPart(v, n.track, n.name);
        const Sounds& sounds = soundsOf(now);
        if (n.revision == out.revision) out.notes = static_cast<int>(sounds.size());
        const StableId id = now ? now->id : n.track;
        const std::string name = now ? now->name : n.name;
        bool changed = !v.parents.empty() || !sounds.empty();
        for (std::size_t i = 0; i < v.parents.size(); ++i) {
            const Version& p = reader.at(v.parents[i]);
            // After a version that cannot be read nobody knows whether the phrase changed: no step is claimed.
            if (!p.readable || soundsOf(findPart(p, id, name)) == sounds) changed = false;
            if (known.insert(v.parents[i]).second) next.push_back({v.parents[i], id, name});
        }
        if (!changed) continue;
        LineageStep step = v.step;
        const Sounds& before = v.parents.empty() ? kSilent : soundsOf(findPart(reader.at(v.parents[0]), id, name));
        step.notesAdded = missingIn(sounds, before);
        step.notesRemoved = missingIn(before, sounds);
        out.steps.push_back(std::move(step));
    }
    std::sort(out.steps.begin(), out.steps.end(), [](const LineageStep& a, const LineageStep& b) { return a.sequence < b.sequence; });
    out.authors = phraseAuthorsOf(out.steps);  // MG-1628
    return out;
}

PhraseAuthors phraseAuthorsOf(const std::vector<LineageStep>& steps) {
    PhraseAuthors a;
    for (const LineageStep& s : steps) {
        if (s.authorType == "agent") {
            if (!s.role.empty() && std::find(a.roles.begin(), a.roles.end(), s.role) == a.roles.end()) a.roles.push_back(s.role);
        } else if (s.authorType == "system") {
            a.system = true;
        } else if (s.author == "import") {
            a.imported = true;
        } else {
            a.person = true;
        }
    }
    return a;
}

Status verifyPhraseLineage(WorkspaceService& service, const PhraseLineage& record) {
    const auto shown = service.snapshotAt(record.revision);
    if (!shown.ok()) return Status::fail("lineage.phrase", "version " + record.revision + " cannot be read (" + shown.error().code + ")");
    const auto fresh = phraseLineage(service, shown.value(), record.track, record.firstBar, record.lastBar);
    if (!fresh.ok()) return Status::fail("lineage.phrase", fresh.error().message);
    if (record.token != fresh->token || record.trackName != fresh->trackName || record.notes != fresh->notes)
        return Status::fail("lineage.phrase", "the phrase of version " + record.revision + " is not the one in the record");
    // The way back, taken from the version graph and not from the walk above.
    const auto graph = service.graph();
    if (!graph.ok()) return Status::fail("lineage.closed", "the history cannot be read (" + graph.error().code + ")");
    int leading = 0;
    for (const RevisionRecord& r : graph->records())
        if (graph->isAncestor(r.id, shown->revision.id)) ++leading;
    if (record.closed && (!fresh->closed || record.walked != leading))
        return Status::fail("lineage.closed", "the record says that its history is complete, but " +
                                                  (fresh->closed ? "it lists " + std::to_string(record.walked) + " of " + std::to_string(leading) + " versions"
                                                                 : "version " + fresh->openAt + " cannot be read (" + fresh->problem + ")"));
    if (record.closed != fresh->closed || record.openAt != fresh->openAt || record.problem != fresh->problem || record.walked != fresh->walked)
        return Status::fail("lineage.closed", "the record does not say correctly how far back its history could be read");
    for (const LineageStep& want : fresh->steps) {
        const auto got = std::find_if(record.steps.begin(), record.steps.end(), [&](const LineageStep& s) { return s.revision == want.revision; });
        if (got == record.steps.end()) return Status::fail("lineage.step", "version " + want.revision + " changed the phrase and is missing from the record");
        if (got->notesAdded != want.notesAdded || got->notesRemoved != want.notesRemoved)
            return Status::fail("lineage.count", "version " + want.revision + " added " + std::to_string(want.notesAdded) + " and removed " +
                                                     std::to_string(want.notesRemoved) + " notes, which is not what the record says");
        if (!(*got == want)) return Status::fail("lineage.step", "version " + want.revision + " is not described as it is stored");
    }
    for (const LineageStep& s : record.steps)
        if (std::none_of(fresh->steps.begin(), fresh->steps.end(), [&](const LineageStep& w) { return w.revision == s.revision; }))
            return Status::fail("lineage.step", "version " + s.revision + " did not change the phrase, but the record lists it");
    if (record.steps != fresh->steps) return Status::fail("lineage.step", "the versions are not listed once each, oldest first");
    if (record.authors != phraseAuthorsOf(record.steps)) return Status::fail("lineage.roles", "the roles are not the ones of the listed versions");
    if (record.references != fresh->references) return Status::fail("lineage.references", "the references are not the ones declared for version " + record.revision);
    return okStatus();
}

Json phraseLineageJson(const PhraseLineage& record) {
    Json phrase = Json::object();
    phrase["track"] = Json(static_cast<std::int64_t>(record.track));
    phrase["track_name"] = Json(record.trackName);
    phrase["first_bar"] = Json(record.firstBar);
    phrase["last_bar"] = Json(record.lastBar);
    phrase["notes"] = Json(record.notes);
    Json steps = Json::array();
    for (const LineageStep& s : record.steps) {
        Json j = Json::object();
        j["revision"] = Json(s.revision);
        j["sequence"] = Json(s.sequence);
        j["author"] = Json(s.author);
        j["author_type"] = Json(s.authorType);
        j["role"] = Json(s.role);
        j["model"] = Json(s.model);
        j["operation"] = Json(s.operation);
        j["reason"] = Json(s.reason);
        j["created_at"] = Json(s.createdAt);
        Json parents = Json::array();
        for (const std::string& p : s.parents) parents.push(Json(p));
        j["parents"] = parents;
        j["notes_added"] = Json(s.notesAdded);
        j["notes_removed"] = Json(s.notesRemoved);
        steps.push(j);
    }
    Json authors = Json::object();  // MG-1628
    Json roles = Json::array();
    for (const std::string& r : record.authors.roles) roles.push(Json(r));
    authors["roles"] = roles;
    authors["person"] = Json(record.authors.person);
    authors["import"] = Json(record.authors.imported);
    authors["system"] = Json(record.authors.system);
    Json declared = Json::array();
    for (const LicenceDeclaration& d : record.references) {
        Json j = Json::object();
        j["reference"] = Json(d.reference);
        j["licence"] = Json(d.licence);
        j["declared_by"] = Json(d.declaredBy);
        j["url"] = Json(d.url);
        j["date"] = Json(d.date);
        declared.push(j);
    }
    Json references = Json::object();
    references["declared"] = declared;
    references["status"] = Json(record.references.empty() ? "none_declared" : "declared");
    references["note"] = Json("References are declared for the whole song by a person. They are not detected, so an empty list does not prove that nothing outside was used.");
    Json history = Json::object();
    history["walked"] = Json(record.walked);
    history["status"] = Json(record.closed ? "closed" : "open");
    history["open_at"] = Json(record.openAt);
    history["problem"] = Json(record.problem);
    Json out = Json::object();
    out["schema"] = Json("mg.studio.phrase_lineage/1");
    out["revision"] = Json(record.revision);
    out["token"] = Json(record.token);
    out["phrase"] = phrase;
    out["steps"] = steps;
    out["authors"] = authors;  // MG-1628
    out["references"] = references;
    out["history"] = history;
    return out;
}

}  // namespace mg::ws
