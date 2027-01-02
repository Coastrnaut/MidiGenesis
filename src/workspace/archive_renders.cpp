// Data-only renders of a portable archive (MG-676). See include/midigenesis/workspace/archive_renders.h.
#include "midigenesis/workspace/archive_renders.h"

#include <algorithm>
#include <deque>
#include <map>
#include <string_view>

#include "midigenesis/core/json.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/workspace/archive_check.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/store.h"

namespace mg::ws {

namespace {

bool endsWith(std::string_view s, std::string_view suffix) {
    return s.size() >= suffix.size() && s.substr(s.size() - suffix.size()) == suffix;
}

std::string midiEntry(const std::string& rev) { return std::string(kArchiveRendersPrefix) + rev + ".mid"; }
std::string notesEntry(const std::string& rev) { return std::string(kArchiveRendersPrefix) + rev + ".notes.json"; }

struct PairedNote {
    Tick start = 0, end = 0;
    int pitch = 0, velocity = 0;
};

// Note on/off pairing of one written SMF track: first in, first out per key (the order the writer emits them).
std::vector<PairedNote> pairNotes(const midi::RawTrack& track) {
    std::vector<PairedNote> out;
    std::map<int, std::deque<std::size_t>> open;
    for (const auto& e : track.events) {
        if (e.isMeta() || e.isSysEx() || e.data.size() < 2) continue;
        const int key = e.data[0] & 0x7F;
        const bool on = e.kind() == 0x90 && e.data[1] != 0;
        const bool off = e.kind() == 0x80 || (e.kind() == 0x90 && e.data[1] == 0);
        if (on) {
            open[key].push_back(out.size());
            out.push_back({e.tick, e.tick, key, e.data[1]});
        } else if (off) {
            auto& q = open[key];
            if (q.empty()) continue;
            out[q.front()].end = e.tick;
            q.pop_front();
        }
    }
    std::stable_sort(out.begin(), out.end(), [](const PairedNote& a, const PairedNote& b) {
        return a.start != b.start ? a.start < b.start : a.pitch < b.pitch;
    });
    return out;
}

}  // namespace

bool validArchiveRenderName(const std::string& name) {
    if (name == kArchiveRenderIndexEntry) return true;
    const std::string_view prefix = kArchiveRendersPrefix;
    if (name.size() <= prefix.size() || std::string_view(name).substr(0, prefix.size()) != prefix) return false;
    std::string_view rest = std::string_view(name).substr(prefix.size());
    std::string_view stem;
    if (endsWith(rest, ".notes.json")) stem = rest.substr(0, rest.size() - std::string_view(".notes.json").size());
    else if (endsWith(rest, ".mid")) stem = rest.substr(0, rest.size() - std::string_view(".mid").size());
    else return false;
    auto id = RevisionId::parse(stem);
    return id.ok() && id->str() == stem;
}

std::uint64_t ArchiveRenderSet::bytes() const {
    std::uint64_t n = 0;
    for (const auto& f : files) n += f.bytes.size();
    return n;
}

ScoreRender renderScore(const Composition& score, const std::string& revisionId, const std::string& scoreHash) {
    midi::SmfExportReport report;
    const midi::SmfFile smf = midi::compositionToSmf(score, midi::SmfExportVersion::V3, &report);
    const auto bytes = midi::writeSmf(smf);
    ScoreRender r;
    r.midi.assign(bytes.begin(), bytes.end());
    r.overlapRewrites = report.rewrites.size();
    Json j = Json::object();
    j["schema"] = Json(kArchiveNotesSchema);
    j["revision"] = Json(revisionId);
    j["score_hash"] = Json(scoreHash);
    j["smf_export_version"] = Json(midi::kSmfExportVersion);
    j["ticks_per_quarter"] = Json(smf.division);
    j["overlap_rewrites"] = Json(static_cast<std::uint64_t>(report.rewrites.size()));
    Json tempos = Json::array();
    for (const auto& t : score.timeMap.tempos()) {
        Json o = Json::object();
        o["tick"] = Json(static_cast<std::int64_t>(t.tick));
        o["micros_per_quarter"] = Json(static_cast<std::int64_t>(t.microsPerQuarter));
        o["bpm"] = Json(t.bpm());
        tempos.push(o);
    }
    j["tempos"] = tempos;
    // SMF track 0 is the conductor track; score track i is SMF track i + 1 (compositionToSmf).
    Json tracks = Json::array();
    for (std::size_t i = 0; i < score.tracks.size(); ++i) {
        const auto& t = score.tracks[i];
        Json o = Json::object();
        o["index"] = Json(static_cast<std::uint64_t>(i));
        o["name"] = Json(t.name);
        o["channel"] = Json(t.channel & 0x0F);
        o["program"] = Json(t.program);
        Json notes = Json::array();
        if (i + 1 < smf.tracks.size()) {
            for (const auto& n : pairNotes(smf.tracks[i + 1])) {
                Json no = Json::object();
                no["pitch"] = Json(n.pitch);
                no["start"] = Json(static_cast<std::int64_t>(n.start));
                no["duration"] = Json(static_cast<std::int64_t>(n.end - n.start));
                no["velocity"] = Json(n.velocity);
                notes.push(no);
                ++r.notes;
            }
        }
        o["notes"] = notes;
        tracks.push(o);
    }
    j["tracks"] = tracks;
    r.notesJson = j.dump(2) + "\n";
    return r;
}

std::string branchNamesText(const std::vector<std::string>& names) {
    constexpr std::size_t kNamed = 10;
    std::string text;
    for (std::size_t i = 0; i < std::min(names.size(), kNamed); ++i) text += (i ? ", '" : "'") + names[i] + "'";
    if (names.size() > kNamed) text += " and " + std::to_string(names.size() - kNamed) + " more";
    return text;
}

std::vector<std::string> headsWithoutCopyLines(const std::vector<HeadWithoutCopy>& heads) {
    std::vector<std::string> lines;
    for (const bool room : {true, false}) {
        std::vector<std::string> names;
        for (const auto& h : heads)
            if ((h.reason == "room") == room) names.push_back(h.branch);
        if (names.empty()) continue;
        const bool one = names.size() == 1;
        lines.push_back("the readable copies (MIDI file and list of notes) of " + std::to_string(names.size()) + (one ? " branch" : " branches") + ", because " +
                        (room ? "an archive has room for " + std::to_string(kMaxRenderedHeads)
                              : "a file would be larger than " + std::to_string(kMaxRenderEntryBytes / (1024u * 1024u)) + " MiB") +
                        ": " + branchNamesText(names) + "; a restore returns " + (one ? "this branch" : "these branches") + " with every version");
    }
    return lines;
}

Json headsWithoutCopyJson(const std::vector<HeadWithoutCopy>& heads) {
    Json out = Json::array();
    for (const auto& h : heads) {
        Json o = Json::object();
        o["branch"] = Json(h.branch);
        o["revision"] = Json(h.revision);
        o["reason"] = Json(h.reason);
        out.push(o);
    }
    return out;
}

Result<ArchiveRenderSet> renderHeads(StoreReader& reader, std::size_t maxHeads, std::uint64_t maxFileBytes) {
    using R = Result<ArchiveRenderSet>;
    auto branches = reader.branches();
    if (!branches.ok()) return branches.error();
    std::vector<BranchRecord> withHead;
    for (const auto& b : branches.value())
        if (b.head) withHead.push_back(b);
    ArchiveRenderSet set;
    set.headCount = withHead.size();
    // main first, then the newest branches, when not every head can have files.
    std::vector<BranchRecord> byAge = withHead;
    std::stable_sort(byAge.begin(), byAge.end(), [](const BranchRecord& a, const BranchRecord& b) {
        if ((a.kind == BranchKind::Main) != (b.kind == BranchKind::Main)) return a.kind == BranchKind::Main;  // MG-4921
        return a.createdAt != b.createdAt ? b.createdAt < a.createdAt : b.id.str() < a.id.str();
    });
    std::map<std::string, std::string> without;  // rev -> reason
    std::map<std::string, Json> takes;           // by rev
    std::map<std::string, std::pair<std::string, std::string>> rendered;  // rev -> (score hash, notes entry)
    for (const auto& b : byAge) {
        const std::string rev = b.head->str();
        if (rendered.count(rev) || without.count(rev)) continue;
        if (rendered.size() >= maxHeads) {
            without[rev] = "room";
            continue;
        }
        auto id = RevisionId::parse(rev);
        if (!id.ok()) return R::fail("ws.archive.render", "a branch head has an invalid revision id");
        auto rec = reader.revision(id.value());
        if (!rec.ok()) return rec.error();
        if (!rec.value()) return R::fail("ws.archive.render", "a branch head revision is missing");
        const std::string scoreHash = rec.value()->scoreHash;
        auto blob = reader.blobs().get(scoreHash, BlobKind::Score);
        if (!blob.ok()) return R::fail("ws.archive.render", "a head score cannot be read");
        auto sj = Json::parse(blob.value(), Json::ownTextLimits(kMaxBlobBytes));  // MG-4922
        if (!sj.ok()) return R::fail("ws.archive.render", "a head score is not JSON");
        auto score = compositionFromJson(sj.value());
        if (!score.ok()) return R::fail("ws.archive.render", "a head score does not load");
        auto r = renderScore(score.value(), rev, scoreHash);
        if (r.midi.size() > maxFileBytes || r.notesJson.size() > maxFileBytes) {  // the check could not read it
            without[rev] = "size";
            continue;
        }
        auto events = takeFileEvents(score.value(), r.midi, r.notesJson, midiEntry(rev), notesEntry(rev));  // MG-2645
        if (!events.ok()) return events.error();
        Json take = Json::object();
        take["revision"] = Json(rev);
        take["files"] = std::move(events).take();
        takes[rev] = std::move(take);
        set.files.push_back({midiEntry(rev), std::move(r.midi)});
        set.files.push_back({notesEntry(rev), std::move(r.notesJson)});
        rendered[rev] = {scoreHash, notesEntry(rev)};
    }
    std::sort(set.files.begin(), set.files.end(), [](const auto& a, const auto& b) { return a.name < b.name; });
    for (auto& [rev, take] : takes) set.takes.push(std::move(take));
    set.renderedHeads = rendered.size();
    set.truncated = !without.empty();
    // Index: every branch with a head, sorted by name; branches whose head was not rendered are listed with
    // null entry names.
    std::sort(withHead.begin(), withHead.end(), [](const BranchRecord& a, const BranchRecord& b) { return a.name < b.name; });
    Json idx = Json::object();
    idx["schema"] = Json(kArchiveRenderIndexSchema);
    idx["head_count"] = Json(static_cast<std::uint64_t>(set.headCount));
    idx["rendered_heads"] = Json(static_cast<std::uint64_t>(set.renderedHeads));
    idx["truncated"] = Json(set.truncated);
    Json heads = Json::array();
    for (const auto& b : withHead) {
        const std::string rev = b.head->str();
        Json o = Json::object();
        o["branch"] = Json(b.name);
        o["kind"] = Json(std::string(branchKindName(b.kind)));
        o["revision"] = Json(rev);
        if (const auto w = without.find(rev); w != without.end()) set.withoutCopy.push_back({b.name, rev, w->second});
        const auto it = rendered.find(rev);
        if (it != rendered.end()) {
            o["score_hash"] = Json(it->second.first);
            o["midi"] = Json(midiEntry(rev));
            o["notes"] = Json(it->second.second);
        } else {
            o["score_hash"] = Json(nullptr);
            o["midi"] = Json(nullptr);
            o["notes"] = Json(nullptr);
        }
        heads.push(o);
    }
    idx["heads"] = heads;
    set.files.push_back({kArchiveRenderIndexEntry, idx.dump(2) + "\n"});
    return set;
}

}  // namespace mg::ws
