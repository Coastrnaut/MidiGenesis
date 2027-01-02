#include "midigenesis/workspace/made_from.h"

#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <tuple>

#include "midigenesis/composer/album.h"
#include "midigenesis/core/text.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/workspace/changed_since_draft.h"
#include "midigenesis/workspace/older_version.h"

namespace mg::ws {

namespace {

constexpr std::size_t kMaxHistory = 1000;    // the service's own limit
constexpr std::size_t kMaxNamedBytes = 1500;  // of what would be lost, per sentence

// "the score was made on <madeOn> and the song is now at <now>, so storing it would undo what changed since. Nothing was changed. <goOn>".
Error madeFromOlderVersion(std::string_view what, std::string_view madeOn, std::string_view now, std::string_view action, std::string_view goOn) {
    std::string text(what);
    text.append(" was made on ").append(madeOn).append(" and the song is now at ").append(now).append(", so ").append(action);
    text.append(" would undo what changed since. Nothing was changed. ").append(goOn);
    return Error{"ws.service.stale", std::move(text)};
}

// "a, b, c"; a long list ends with "and 12 more".
std::string listed(const std::vector<std::string>& names, const char* between) {
    std::string out;
    for (std::size_t i = 0; i < names.size(); ++i) {
        const std::string name = text::oneLine(names[i]);
        if (i && out.size() + name.size() > kMaxNamedBytes) return out + " and " + std::to_string(names.size() - i) + " more";
        out += (i ? between : "") + name;
    }
    return out;
}

std::string newerNotes(const Composition& older, const Composition& now, const Composition& after) {
    std::vector<std::string> parts;
    for (const NotesGone& part : newerNotesGone(older, now, after)) parts.push_back(describeNotesGone({part}));
    return listed(parts, "; ");
}

// The notes of `older` that the song has no longer and that `sent` would bring back.
std::string notesBroughtBack(const Composition& older, const Composition& now, const Composition& sent) {
    std::set<std::tuple<StableId, int, Tick, Tick, int>> has;
    for (const Track& t : sent.tracks)
        for (const Note& n : t.notes) has.insert({t.id, n.pitch, n.start, n.duration, n.velocity});
    Composition back = older;
    for (Track& t : back.tracks)
        std::erase_if(t.notes, [&](const Note& n) { return !has.count({t.id, n.pitch, n.start, n.duration, n.velocity}); });
    return newerNotes(now, back, {});
}

// "tempo, chords, locks": what changed in the song besides its notes and what `sent` has not.
std::string otherChanges(const Composition& older, const Composition& now, const Composition& sent) {
    std::vector<std::string> out;
    const auto look = [&](const char* name, const auto& of) {
        const auto newest = of(now);
        if (of(older) != newest && of(sent) != newest) out.push_back(name);
    };
    look("tempo", [](const Composition& c) {
        std::vector<std::pair<Tick, std::uint32_t>> v;
        for (const auto& t : c.timeMap.tempos()) v.push_back({t.tick, t.microsPerQuarter});
        return v;
    });
    look("metre", [](const Composition& c) {
        std::vector<std::tuple<int, int, int>> v;
        for (const auto& m : c.timeMap.meters()) v.push_back({m.bar, m.numerator, m.denominator});
        return v;
    });
    look("key", [](const Composition& c) {
        std::vector<KeyChange> v = c.keyChanges;
        v.push_back({-1, c.key});
        return v;
    });
    look("chords", [](const Composition& c) {
        std::vector<ChordEvent> v = c.chords;
        for (auto& chord : v) chord.locked = false;  // locks have a name of their own
        return v;
    });
    look("sections", [](const Composition& c) {
        std::vector<Section> v = c.sections;
        for (auto& section : v) section.locked = false;
        return v;
    });
    look("locks", [](const Composition& c) {
        const orch::LockSummary l = orch::lockSummaryOf(c);
        return std::tuple(l.tracks, l.notes, l.chords, l.sections, l.regions);
    });
    return listed(out, ", ");
}

Status unknownVersion(const char* code, std::string_view named, const std::string& of, const char* comesWith) {
    return Status::fail(code, "'" + text::oneLine(named.substr(0, 160)) + "' is not " + of + "; give the revision token that came with " +
                                  comesWith + ". Nothing was changed.");
}

// "track intro (added)", "title", "order of the tracks": what differs between two versions of an album.
std::vector<std::string> albumChanges(const album::Album& before, const album::Album& now) {
    const auto partsOf = [](const album::Album& a) {
        std::map<std::string, std::string> out;
        const Json all = album::albumToJson(a);
        for (const auto& [key, value] : all.asObject()) {
            if (key != "tracks") {
                std::string name = key;
                std::replace(name.begin(), name.end(), '_', ' ');
                out[name] = value.dump();
                continue;
            }
            for (const Json& track : value.asArray()) out["track " + track["id"].asString()] = track.dump();
        }
        return out;
    };
    const auto a = partsOf(before), b = partsOf(now);
    std::vector<std::string> out;
    for (const auto& [name, value] : a) {
        const auto it = b.find(name);
        if (it == b.end()) out.push_back(name + " (removed)");
        else if (it->second != value) out.push_back(name);
    }
    for (const auto& [name, value] : b)
        if (!a.count(name)) out.push_back(name + " (added)");
    if (out.empty()) out.push_back("order of the tracks");
    std::sort(out.begin(), out.end());
    return out;
}

}  // namespace

Status checkMadeFrom(WorkspaceService& service, const Snapshot& head, std::string_view madeFrom, const Composition* score) {
    if (madeFrom == head.token.str() || madeFrom == head.revision.id.str()) return okStatus();
    const auto versions = service.history(head.branch.name, kMaxHistory);
    if (!versions.ok()) return versions.error();
    const auto named = std::find_if(versions->begin(), versions->end(),
                                    [&](const RevisionSummary& v) { return madeFrom == v.token.str() || madeFrom == v.record.id.str(); });
    if (named == versions->end())
        return unknownVersion("ws.service.revision", madeFrom, "among the last " + std::to_string(kMaxHistory) + " versions of this song's branch " + head.branch.name, score ? "the score" : "the plan");
    if (named->record.envelopeHash == head.revision.envelopeHash) return okStatus();  // an undo brought it back

    std::string goOn;
    if (const auto older = service.snapshotAt(named->record.id.str()); !older.ok()) {
        goOn = "What changed since could not be read. ";
    } else if (score) {
        if (const std::string notes = newerNotes(older->envelope.score, head.envelope.score, *score); !notes.empty())
            goOn = "Newer notes that it does not have: " + notes + ". ";
        if (const std::string notes = notesBroughtBack(older->envelope.score, head.envelope.score, *score); !notes.empty())
            goOn += "Notes removed or changed since that it would bring back: " + notes + ". ";
        if (const std::string rest = otherChanges(older->envelope.score, head.envelope.score, *score); !rest.empty())
            goOn += "What else it would undo: " + rest + ". ";
        if (goOn.empty()) goOn = "What changed since is not in the notes. ";
    } else {
        if (const std::string plan = listed(planChangesBetween(older->envelope, head.envelope), ", "); !plan.empty())
            goOn = "The song's plan has changed since: " + plan + ". ";
        if (const std::string notes = newerNotes(older->envelope.score, head.envelope.score, {}); !notes.empty())
            goOn += "Newer notes of the song: " + notes + ". ";
    }
    goOn += "Read the song again, make the change on it and name its version.";
    return madeFromOlderVersion(score ? "the score" : "the plan", named->token.str(), head.token.str(), score ? "storing it" : "applying it", goOn);
}

Status checkAlbumMadeFrom(const std::vector<AlbumRevision>& revisions, std::string_view madeFrom) {
    if (revisions.empty()) return Status::fail("ws.album.none", "the workspace has no album yet, so no album file can be made from a version of it. Nothing was changed.");
    const AlbumRevision& now = revisions.back();
    const auto named = std::find_if(revisions.begin(), revisions.end(), [&](const AlbumRevision& r) { return madeFrom == r.token(); });
    if (named == revisions.end()) return unknownVersion("ws.album.token", madeFrom, "a version of this album", "the album file");
    if (named->hash == now.hash) return okStatus();
    return Status::fail("ws.album.stale", "the album file was made on " + named->token() + " and the album is now at " + now.token() +
                                              ", so storing it would undo what changed since. Nothing was changed. Changed since: " +
                                              listed(albumChanges(named->album, now.album), ", ") +
                                              ". Read the album again, make the change on it and name its version.");
}

}  // namespace mg::ws
