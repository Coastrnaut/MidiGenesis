// MG-2991: the round-trip report of an export (see include/midigenesis/export/roundtrip_report.h).
#include "midigenesis/export/roundtrip_report.h"

#include <algorithm>
#include <cstdlib>
#include <iterator>
#include <map>

#include "midigenesis/midi/smf.h"
#include "midigenesis/theory/theory.h"

namespace mg::exporter {
namespace {

std::string noteName(int pitch) { return theory::spellPitchClass(pitch % 12, false) + std::to_string(pitch / 12 - 1); }

// The dynamics level of a velocity, as the score writes it (MG-1266): ppp, pp, p, mp, mf, f, ff, fff.
int dynamicsLevel(int v) {
    if (v <= 23) return 0;
    return std::min(7, (v - 24) / 16 + 1);
}

const char* articulationName(Articulation a) {
    switch (a) {
        case Articulation::Staccato: return "staccato";
        case Articulation::Legato: return "legato";
        case Articulation::Accent: return "accent";
        case Articulation::Tenuto: return "tenuto";
        case Articulation::Marcato: return "marcato";
        default: return "normal";
    }
}

std::vector<const Track*> withNotes(const Composition& c) {
    std::vector<const Track*> out;
    for (const auto& t : c.tracks)
        if (!t.notes.empty()) out.push_back(&t);
    return out;
}

// The song's notes of one part and their partners read back (-1: not found). Partners: same pitch, the nearest start within
// `reach` read-back ticks, each read-back note used once; exact starts are taken first.
std::vector<int> matchNotes(const std::vector<Note>& song, const std::vector<Note>& back, Tick scale, Tick reach) {
    std::vector<int> partner(song.size(), -1);
    std::vector<bool> used(back.size(), false);
    for (int pass = 0; pass < 2; ++pass)
        for (std::size_t i = 0; i < song.size(); ++i) {
            if (partner[i] >= 0) continue;
            const Tick at = song[i].start * scale;
            int best = -1;
            Tick bestGap = reach + 1;
            for (std::size_t j = 0; j < back.size(); ++j) {
                if (used[j] || back[j].pitch != song[i].pitch) continue;
                const Tick gap = std::abs(back[j].start - at);
                if (pass == 0 ? gap != 0 : gap > reach) continue;
                if (gap < bestGap) { bestGap = gap; best = static_cast<int>(j); }
            }
            if (best >= 0) { partner[i] = best; used[static_cast<std::size_t>(best)] = true; }
        }
    return partner;
}

struct Checks {
    RoundTripCheck onsets{"onsets"}, loudness{"loudness_order"}, articulations{"articulations"};
    void fail(RoundTripCheck& c, int part, int bar, const std::string& detail) {
        c.kept = false;
        if (c.differing++ == 0) { c.part = part; c.bar = bar; c.detail = detail; }
    }
};

// Compares the parts of `song` with those of `back` (paired in order of the tracks with notes) and fills `f`. With
// `ownLosses` the note losses are listed here (the MIDI file); the score's come from musicXmlLosses.
void compare(const Composition& song, const Composition& back, bool articulationCarried, bool ownLosses, RoundTripFile& f) {
    Checks k;
    k.articulations.carried = articulationCarried;
    const auto parts = withNotes(song), backParts = withNotes(back);
    const Tick scale = song.timeMap.ppq() > 0 && back.timeMap.ppq() % song.timeMap.ppq() == 0 ? back.timeMap.ppq() / song.timeMap.ppq() : 1;
    const Tick reach = std::max<Tick>(1, back.timeMap.ppq() / 8);
    int unarticulated = 0;
    for (std::size_t p = 0; p < parts.size(); ++p) {
        const Track& t = *parts[p];
        const int part = static_cast<int>(p) + 1;
        const std::string partName = t.name.empty() ? roleName(t.role) : t.name;
        const std::vector<Note> none;
        const std::vector<Note>& written = p < backParts.size() ? backParts[p]->notes : none;
        const auto partner = matchNotes(t.notes, written, scale, reach);
        const auto bar = [&](Tick tick) { return song.timeMap.tickToBar(tick).bar + 1; };
        const auto lost = [&](const std::string& kind, Tick tick, const std::string& detail) {
            f.diagnostics.push_back({kind, part, partName, tick < 0 ? 0 : bar(tick), detail});
        };
        std::vector<bool> taken(written.size(), false);
        int velocities = 0;
        f.notes += static_cast<int>(t.notes.size());
        for (std::size_t i = 0; i < t.notes.size(); ++i) {
            const Note& n = t.notes[i];
            const std::string what = noteName(n.pitch) + " at tick " + std::to_string(n.start);
            if (n.articulation != Articulation::Normal && !articulationCarried) ++unarticulated;
            if (partner[i] < 0) {
                if (ownLosses) lost("note_missing", n.start, what + " is not in the file");
                continue;
            }
            ++f.matched;
            const Note& w = written[static_cast<std::size_t>(partner[i])];
            taken[static_cast<std::size_t>(partner[i])] = true;
            if (w.start != n.start * scale) {
                k.fail(k.onsets, part, bar(n.start), what + " starts at tick " + std::to_string(w.start / scale));
                if (ownLosses) lost("note_start", n.start, what + " starts at tick " + std::to_string(w.start / scale));
            }
            if (ownLosses && w.duration != n.duration * scale)
                lost("note_length", n.start, what + " lasts " + std::to_string(w.duration / scale) + " instead of " + std::to_string(n.duration) + " ticks");
            velocities += w.velocity != n.velocity ? 1 : 0;
            if (articulationCarried && w.articulation != n.articulation)
                k.fail(k.articulations, part, bar(n.start), what + " is " + articulationName(w.articulation) + " instead of " + articulationName(n.articulation));
        }
        if (ownLosses) {
            for (std::size_t j = 0; j < written.size(); ++j)
                if (!taken[j]) lost("note_added", written[j].start / scale, noteName(written[j].pitch) + " at tick " + std::to_string(written[j].start / scale) + " is not in the song");
            if (velocities > 0) lost("dynamics", -1, std::to_string(velocities) + " notes have another velocity");
        }
        // Loudness order: the loudest note of each onset, in the song and as read back (matched notes only).
        std::map<Tick, std::pair<int, int>> onsets;  // song start -> loudest song velocity, loudest read-back velocity (-1 none)
        for (std::size_t i = 0; i < t.notes.size(); ++i) {
            auto& o = onsets.try_emplace(t.notes[i].start, std::pair{0, -1}).first->second;
            o.first = std::max(o.first, t.notes[i].velocity);
            if (partner[i] >= 0) o.second = std::max(o.second, written[static_cast<std::size_t>(partner[i])].velocity);
        }
        for (auto it = onsets.begin(); it != onsets.end() && std::next(it) != onsets.end(); ++it) {
            const auto& [a, b] = std::pair{it->second, std::next(it)->second};
            if (a.second < 0 || b.second < 0 || dynamicsLevel(a.first) == dynamicsLevel(b.first)) continue;
            const bool louder = b.first > a.first;
            if (louder ? b.second > a.second : b.second < a.second) continue;
            k.fail(k.loudness, part, bar(std::next(it)->first),
                   "the onset at tick " + std::to_string(std::next(it)->first) + " should be " + (louder ? "louder" : "softer") + " than the one before it");
        }
    }
    if (!articulationCarried && unarticulated > 0)
        f.diagnostics.push_back({"articulation", 0, "", 0, std::to_string(unarticulated) + " notes' articulations are not carried by this format"});
    f.checks = {k.onsets, k.loudness, k.articulations};
}

RoundTripFile notRead(const std::string& target, const Error& e) {
    RoundTripFile f;
    f.target = target;
    f.readBackError = "[" + e.code + "] " + e.message;
    f.checks = {RoundTripCheck{"onsets"}, RoundTripCheck{"loudness_order"}, RoundTripCheck{"articulations"}};
    return f;
}

// MG-2614: the counts of one read-back song against the song it was written from (parts paired in order).
void countFormat(const Composition& song, const Composition& back, bool articulationCarried, FormatFidelity& f) {
    const auto parts = withNotes(song), backParts = withNotes(back);
    const Tick scale = song.timeMap.ppq() > 0 && back.timeMap.ppq() % song.timeMap.ppq() == 0 ? back.timeMap.ppq() / song.timeMap.ppq() : 1;
    const Tick reach = std::max<Tick>(1, back.timeMap.ppq() / 8);
    for (const auto* t : backParts) {
        f.read += static_cast<int>(t->notes.size());
        std::vector<const Note*> sorted;
        for (const auto& n : t->notes) sorted.push_back(&n);
        std::stable_sort(sorted.begin(), sorted.end(), [](const Note* a, const Note* b) { return a->start < b->start; });
        std::map<int, Tick> lastEnd;  // pitch -> the end of the latest note of that pitch
        for (const Note* n : sorted) {
            const auto it = lastEnd.find(n->pitch);
            if (it != lastEnd.end() && n->start < it->second) ++f.overlaps;
            lastEnd[n->pitch] = std::max(it == lastEnd.end() ? Tick{0} : it->second, n->start + n->duration);
        }
    }
    for (std::size_t p = 0; p < parts.size(); ++p) {
        const std::vector<Note> none;
        const std::vector<Note>& written = p < backParts.size() ? backParts[p]->notes : none;
        const auto partner = matchNotes(parts[p]->notes, written, scale, reach);
        f.notes += static_cast<int>(parts[p]->notes.size());
        std::vector<bool> taken(written.size(), false);
        for (std::size_t i = 0; i < partner.size(); ++i) {
            const Note& n = parts[p]->notes[i];
            if (partner[i] < 0) { ++f.losses["note_missing"]; continue; }
            const Note& w = written[static_cast<std::size_t>(partner[i])];
            taken[static_cast<std::size_t>(partner[i])] = true;
            const bool sameStart = w.start == n.start * scale, sameLength = w.duration == n.duration * scale;
            if (sameStart && sameLength) ++f.matchedIntervals;
            if (!sameStart) ++f.losses["note_start"];
            if (!sameLength) ++f.losses["note_length"];
            if (w.velocity != n.velocity) ++f.losses["velocity"];
            if (articulationCarried ? w.articulation != n.articulation : n.articulation != Articulation::Normal) ++f.losses["articulation"];
        }
        for (bool t : taken) f.losses["note_added"] += t ? 0 : 1;
    }
    for (std::size_t p = parts.size(); p < backParts.size(); ++p) f.losses["note_added"] += static_cast<int>(backParts[p]->notes.size());
}

FormatFidelity emptyFidelity(const std::string& target) {
    FormatFidelity f;
    f.target = target;
    for (const char* k : {"note_missing", "note_added", "note_start", "note_length", "velocity", "articulation"}) f.losses[k] = 0;
    return f;
}

Result<Composition> readMidiBack(const std::vector<std::uint8_t>& bytes) {
    auto smf = midi::readSmf(bytes);
    if (!smf.ok()) return smf.error();
    midi::ImportReport report;
    return midi::smfToComposition(smf.value(), report);
}

}  // namespace

Json RoundTripCheck::toJson() const {
    Json j = Json::object();
    j["name"] = name;
    j["carried"] = carried;
    j["kept"] = kept;
    j["differing"] = differing;
    j["part"] = part;
    j["bar"] = bar;
    j["detail"] = detail;
    return j;
}

bool RoundTripFile::intentKept() const {
    if (!readBackOk) return false;
    return std::all_of(checks.begin(), checks.end(), [](const RoundTripCheck& c) { return !c.carried || c.kept; });
}

Json RoundTripFile::toJson() const {
    Json j = Json::object();
    j["target"] = target;
    Json rb = Json::object();
    rb["ok"] = readBackOk;
    rb["error"] = readBackError;
    j["read_back"] = rb;
    j["notes"] = notes;
    j["matched"] = matched;
    j["diagnostics"] = scoreFindingsJson(diagnostics);
    Json intent = Json::object();
    intent["kept"] = intentKept();
    Json list = Json::array();
    for (const auto& c : checks) list.push(c.toJson());
    intent["checks"] = list;
    j["intent"] = intent;
    return j;
}

bool RoundTripReport::intentKept() const {
    return std::all_of(files.begin(), files.end(), [](const RoundTripFile& f) { return f.intentKept(); });
}

std::string RoundTripReport::summary() const {
    std::string s;
    for (const auto& f : files) {
        if (!s.empty()) s += ", ";
        s += (f.target == "score.musicxml" ? "score" : "midi") + std::string(" intent ") + (f.intentKept() ? "kept" : "not kept");
    }
    return s;
}

Json RoundTripReport::toJson() const {
    Json j = Json::object();
    j["schema"] = "midigenesis.roundtrip_report";
    j["version"] = 1;
    j["intent_kept"] = intentKept();
    Json list = Json::array();
    for (const auto& f : files) list.push(f.toJson());
    j["files"] = list;
    return j;
}

RoundTripReport roundTripReport(const Composition& song, const std::string& scoreXml, const std::vector<std::uint8_t>& midiBytes) {
    RoundTripReport r;
    {
        auto back = readMusicXml(scoreXml);
        if (!back.ok()) {
            r.files.push_back(notRead("score.musicxml", back.error()));
        } else {
            RoundTripFile f;
            f.target = "score.musicxml";
            f.readBackOk = true;
            compare(song, back.value().song, true, false, f);
            if (auto losses = musicXmlLosses(song, scoreXml); losses.ok()) f.diagnostics = losses.value().losses;
            r.files.push_back(std::move(f));
        }
    }
    {
        auto smf = midi::readSmf(midiBytes);
        midi::ImportReport report;
        auto back = smf.ok() ? midi::smfToComposition(smf.value(), report) : Result<Composition>(smf.error());
        if (!back.ok()) {
            r.files.push_back(notRead("full_composition.mid", back.error()));
        } else {
            RoundTripFile f;
            f.target = "full_composition.mid";
            f.readBackOk = true;
            compare(song, back.value(), false, true, f);
            r.files.push_back(std::move(f));
        }
    }
    return r;
}

Result<RoundTripReport> roundTripReport(const Composition& song, const ScoreOptions& options) {
    auto score = toMusicXml(song, nullptr, options);
    if (!score.ok()) return score.error();
    return roundTripReport(song, score.value().xml, midi::writeSmf(midi::compositionToSmf(song, midi::SmfExportVersion::V3)));
}

}  // namespace mg::exporter

namespace mg::exporter {

Json FormatFidelity::toJson() const {
    Json j = Json::object();
    j["target"] = target;
    Json rb = Json::object();
    rb["ok"] = readBackOk;
    rb["error"] = readBackError;
    j["read_back"] = rb;
    j["files"] = files;
    j["notes"] = notes;
    j["read"] = read;
    j["matched_intervals"] = matchedIntervals;
    j["overlaps"] = overlaps;
    j["drop_items"] = dropItems;
    Json l = Json::object();
    for (const auto& [k, v] : losses) l[k] = v;
    j["losses"] = l;
    return j;
}

std::vector<FormatFidelity> exportFidelity(const Composition& song, const std::vector<std::uint8_t>& fullMidi,
                                           const std::vector<std::pair<std::size_t, std::vector<std::uint8_t>>>& trackFiles,
                                           const std::string* scoreXml, const ExportDropReport& drops, const Composition* trackSong) {
    std::vector<FormatFidelity> out;
    const auto fail = [](FormatFidelity& f, const Error& e) { f.readBackOk = false; f.readBackError = "[" + e.code + "] " + e.message; };
    {
        FormatFidelity f = emptyFidelity("full_composition.mid");
        f.files = 1;
        if (auto back = readMidiBack(fullMidi); back.ok()) { f.readBackOk = true; countFormat(song, back.value(), false, f); }
        else fail(f, back.error());
        out.push_back(std::move(f));
    }
    {
        FormatFidelity f = emptyFidelity("tracks");
        f.files = static_cast<int>(trackFiles.size());
        f.readBackOk = true;
        for (const auto& [index, bytes] : trackFiles) {
            const Composition& whole = trackSong ? *trackSong : song;
            if (index >= whole.tracks.size()) continue;
            Composition one = whole;
            one.tracks = {whole.tracks[index]};
            auto back = readMidiBack(bytes);
            if (!back.ok()) { fail(f, back.error()); continue; }
            countFormat(one, back.value(), false, f);
        }
        out.push_back(std::move(f));
    }
    {
        FormatFidelity f = emptyFidelity("score.musicxml");
        if (!scoreXml) {
            f.readBackError = "not written";
        } else {
            f.files = 1;
            if (auto back = readMusicXml(*scoreXml); back.ok()) { f.readBackOk = true; countFormat(song, back.value().song, true, f); }
            else fail(f, back.error());
        }
        out.push_back(std::move(f));
    }
    for (const auto& d : drops.items)
        for (auto& f : out)
            if (d.target == f.target || (f.target == "tracks" && d.target.rfind("tracks/", 0) == 0)) ++f.dropItems;
    return out;
}

Json fidelityJson(const std::vector<FormatFidelity>& formats) {
    Json list = Json::array();
    for (const auto& f : formats) list.push(f.toJson());
    Json j = Json::object();
    j["formats"] = list;
    return j;
}

}  // namespace mg::exporter
