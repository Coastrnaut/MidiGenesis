// MG-687 (R6-019): all-voices motif search (see motif_search.h). The MG-680 detector runs unchanged on a one-track view of
// every voice line; this file adds the voice split, the mapping back and the de-duplication only. Qt-free; no I/O.
#include "midigenesis/analysis/motif_search.h"

#include <algorithm>
#include <map>
#include <set>
#include <tuple>

namespace mg::analysis {

namespace {

bool searchPitched(const Track& t) {  // the MG-680 rule
    return t.role != TrackRole::Drums && t.role != TrackRole::Percussion && t.channel != kPercussionChannel && !t.notes.empty();
}

bool sameLine(const std::vector<Note>& a, const std::vector<Note>& b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i)
        if (a[i].id != b[i].id || a[i].start != b[i].start || a[i].pitch != b[i].pitch || a[i].duration != b[i].duration) return false;
    return true;
}

int typeRank(const std::string& type) {
    const auto& t = developmentTypes();
    return static_cast<int>(std::find(t.begin(), t.end(), type) - t.begin());
}

}  // namespace

std::vector<VoiceLine> voiceLines(const Track& track) {
    // Per onset: distinct pitches, highest first; on equal pitch the first note in track order is kept (as the skyline).
    std::map<Tick, std::vector<Note>> byOnset;
    for (const auto& n : track.notes) {
        if (n.duration <= 0) continue;
        auto& v = byOnset[n.start];
        if (std::none_of(v.begin(), v.end(), [&](const Note& x) { return x.pitch == n.pitch; })) v.push_back(n);
    }
    for (auto& [tick, v] : byOnset)
        std::stable_sort(v.begin(), v.end(), [](const Note& a, const Note& b) { return a.pitch > b.pitch; });

    std::vector<VoiceLine> out;
    auto add = [&](std::string label, int order, std::vector<Note> notes) {
        if (notes.empty()) return;
        for (const auto& l : out)
            if (sameLine(l.notes, notes)) return;
        out.push_back(VoiceLine{std::move(label), order, std::move(notes)});
    };
    for (int k = 0; k < kMaxVoiceRanks; ++k) {
        std::vector<Note> line;
        for (const auto& [tick, v] : byOnset)
            if (static_cast<int>(v.size()) > k) line.push_back(v[static_cast<std::size_t>(k)]);
        add("top" + std::to_string(k + 1), k, std::move(line));
    }
    for (int k = 0; k < kMaxVoiceRanks; ++k) {
        std::vector<Note> line;
        for (const auto& [tick, v] : byOnset)
            if (static_cast<int>(v.size()) > k) line.push_back(v[v.size() - 1 - static_cast<std::size_t>(k)]);
        add("bottom" + std::to_string(k + 1), kMaxVoiceRanks + k, std::move(line));
    }
    return out;
}

Result<MotifSearchReport> searchMotifAllVoices(const Composition& c, const std::vector<Note>& motif, const DevelopmentOptions& opt) {
    // The whole-song MG-680 run validates the motif, refuses a song without a pitched track and names its track.
    auto whole = detectDevelopments(c, motif, opt);
    if (!whole.ok()) return Result<MotifSearchReport>::fail(whole.error().code, whole.error().message);

    MotifSearchReport rep;
    rep.motifNotes = whole->motifNotes;
    rep.motifStart = whole->motifStart;
    rep.motifEnd = whole->motifEnd;
    rep.onsetToleranceTicks = whole->onsetToleranceTicks;
    rep.topTrackIndex = whole->trackIndex;

    Composition view;
    view.timeMap = c.timeMap;
    view.key = c.key;
    view.keyChanges = c.keyChanges;
    view.sections = c.sections;
    view.chords = c.chords;

    for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
        const Track& tr = c.tracks[ti];
        if (!searchPitched(tr)) continue;
        std::set<std::tuple<Tick, Tick, std::string, int>> seen;  // one occurrence per track, first voice wins
        for (auto& line : voiceLines(tr)) {
            rep.voices.push_back(MotifSearchVoice{static_cast<int>(ti), tr.name, static_cast<std::int64_t>(tr.id), line.label,
                                                  static_cast<int>(line.notes.size())});
            Track t;
            t.id = tr.id;
            t.name = tr.name;
            t.role = TrackRole::Lead;
            t.channel = tr.channel;
            t.notes = std::move(line.notes);
            view.tracks.assign(1, std::move(t));
            auto r = detectDevelopments(view, motif, opt);
            if (!r.ok()) return Result<MotifSearchReport>::fail(r.error().code, r.error().message);
            for (auto& o : r->occurrences) {
                if (!seen.insert({o.startTick, o.endTick, o.type, o.semitones}).second) continue;
                rep.hits.push_back(MotifSearchHit{static_cast<int>(ti), line.label, line.order, std::move(o)});
            }
        }
    }
    std::stable_sort(rep.hits.begin(), rep.hits.end(), [](const MotifSearchHit& a, const MotifSearchHit& b) {
        if (a.occurrence.startTick != b.occurrence.startTick) return a.occurrence.startTick < b.occurrence.startTick;
        if (a.trackIndex != b.trackIndex) return a.trackIndex < b.trackIndex;
        if (a.voiceOrder != b.voiceOrder) return a.voiceOrder < b.voiceOrder;
        return typeRank(a.occurrence.type) < typeRank(b.occurrence.type);
    });
    return rep;
}

Json motifSearchReportJson(const MotifSearchReport& r, const DevelopmentOptions& opt) {
    // Reuse the MG-680 serialisation for the options and occurrence fields so both reports stay in step.
    DevelopmentReport dev;
    dev.onsetToleranceTicks = r.onsetToleranceTicks;
    for (const auto& h : r.hits) dev.occurrences.push_back(h.occurrence);
    const Json d = developmentReportJson(dev, opt);

    Json j = Json::object();
    j["schema"] = kMotifSearchReportSchema;
    Json m = Json::object();
    m["notes"] = r.motifNotes;
    m["start_tick"] = static_cast<std::int64_t>(r.motifStart);
    m["end_tick"] = static_cast<std::int64_t>(r.motifEnd);
    j["motif"] = m;
    Json o = d["options"];
    o["max_voice_ranks"] = kMaxVoiceRanks;
    j["options"] = o;
    j["top_track_index"] = r.topTrackIndex;
    Json voices = Json::array();
    for (const auto& v : r.voices) {
        Json e = Json::object();
        e["track_index"] = v.trackIndex;
        e["track"] = v.track;
        e["track_id"] = v.trackId;
        e["voice"] = v.voice;
        e["notes"] = v.notes;
        voices.push(e);
    }
    j["voices"] = voices;
    Json occs = Json::array();
    const auto& devOccs = d["occurrences"].asArray();
    for (std::size_t i = 0; i < r.hits.size(); ++i) {
        Json e = Json::object();
        e["track_index"] = r.hits[i].trackIndex;
        e["voice"] = r.hits[i].voice;
        for (const auto& [k, v] : devOccs[i].asObject()) e[k] = v;
        occs.push(e);
    }
    j["occurrences"] = occs;
    return j;
}

}  // namespace mg::analysis
