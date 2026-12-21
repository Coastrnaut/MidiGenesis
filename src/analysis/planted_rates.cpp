// MG-2644: see include/midigenesis/analysis/planted_rates.h.
#include "midigenesis/analysis/planted_rates.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <map>
#include <optional>
#include <set>
#include <tuple>

#include "midigenesis/analysis/experiment_stats.h"
#include "midigenesis/analysis/motif_search.h"
#include "midigenesis/analysis/transform_suite.h"

namespace mg::analysis {

namespace {

// ---- detectors ----

void addFinding(std::vector<MotifFinding>& out, const DevelopmentOccurrence& o) {
    if (o.source) return;
    out.push_back({o, false});
    for (const auto& a : o.alternatives) {
        DevelopmentOccurrence second;
        second.type = a.type;
        second.track = o.track;
        second.trackId = o.trackId;
        second.startTick = a.startTick;
        second.endTick = a.endTick;
        second.semitones = a.semitones;
        second.matchedNotes = a.matchedNotes;
        second.motifNotes = o.motifNotes;
        out.push_back({second, true});
    }
}

// ---- rates ----

struct Count {
    std::int64_t hits = 0, n = 0;
    void add(bool hit) { hits += hit; ++n; }
};

Json rateJson(const Count& c) {
    Json j = Json::object();
    j["hits"] = c.hits;
    j["n"] = c.n;
    for (const char* key : {"rate", "low", "high"}) j[key] = Json();
    if (c.n > 0) {
        const auto [low, high] = xstats::wilson(c.hits, c.n);
        const auto rounded = [](double v) { return std::round(v * 1e6) / 1e6; };  // the same text on every platform
        j["rate"] = rounded(static_cast<double>(c.hits) / static_cast<double>(c.n));
        j["low"] = rounded(std::max(0.0, low));
        j["high"] = rounded(std::min(1.0, high));
    }
    return j;
}

std::vector<Note> notesOf(const Json& list) {
    std::vector<Note> out;
    for (const auto& n : list.asArray()) {
        Note x;
        x.start = n["start"].asInt();
        x.duration = n["duration"].asInt();
        x.pitch = static_cast<int>(n["pitch"].asInt());
        x.velocity = static_cast<int>(n["velocity"].asInt());
        out.push_back(x);
    }
    return out;
}

std::string chordAt(const Composition& c, Tick t) {
    for (const auto& ch : c.chords)
        if (ch.start <= t && t < ch.start + ch.duration) return ch.symbol;
    return {};
}

const Track* trackOf(const Composition& c, std::int64_t id) {
    for (const auto& t : c.tracks)
        if (static_cast<std::int64_t>(t.id) == id) return &t;
    return nullptr;
}

// The kinds of finding that belong to a transform (data-model.md).
std::set<std::string> kindsOf(const Json& label) {
    static const std::map<std::string, std::string> kKind = {{"transpose", "transposed"},     {"re_rhythm", "re_rhythmed"},
                                                             {"ornament", "varied"},          {"reharmonise", "reharmonised"},
                                                             {"fragment", "fragmented"},      {"augment", "augmented"}};
    const auto it = kKind.find(label["transform"].asString());
    if (it != kKind.end()) return {it->second};
    if (label["params"]["octave_shift"].asInt() != 0) return {"transposed"};
    return {"exact", "reharmonised"};
}

// True when some finding of one of the kinds starts in the labelled place of the labelled part.
bool foundAt(const std::vector<MotifFinding>& findings, const Json& place, const std::set<std::string>& kinds) {
    return std::any_of(findings.begin(), findings.end(), [&](const MotifFinding& f) {
        return f.at.trackId == place["track_id"].asInt() && f.at.startTick >= place["start_tick"].asInt() &&
               f.at.startTick < place["end_tick"].asInt() && kinds.count(f.at.type) > 0;
    });
}

// top | middle | lowest among the notes of the part that start with the planted ones, or only.
std::string voiceOf(const Composition& song, const Json& place) {
    const Track* t = trackOf(song, place["track_id"].asInt());
    if (!t) return "only";
    bool above = false, below = false;
    for (const Note& p : notesOf(place["notes"]))
        for (const Note& n : t->notes)
            if (n.start < p.end() && n.end() > p.start) {
                above = above || n.pitch > p.pitch;
                below = below || n.pitch < p.pitch;
            }
    // Other notes of the copy itself never sound together with it, so every hit is another voice.
    return above && below ? "middle" : above ? "lowest" : below ? "top" : "only";
}

// ---- label events ----

using NoteKey = std::tuple<std::int64_t, Tick, Tick, int, int>;  // part, start, length, pitch, velocity
using Bag = std::map<NoteKey, int>;

std::string text(const NoteKey& k) {
    const auto& [part, start, length, pitch, velocity] = k;
    return "note of part " + std::to_string(part) + " at " + std::to_string(start) + ", length " + std::to_string(length) + ", pitch " +
           std::to_string(pitch) + ", velocity " + std::to_string(velocity);
}

Bag bagOf(const Composition& c) {
    Bag b;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) ++b[{static_cast<std::int64_t>(t.id), n.start, n.duration, n.pitch, n.velocity}];
    return b;
}

NoteKey keyOf(const Json& n, std::int64_t part, const char* pitch = "pitch") {
    return {part, n["start"].asInt(), n["duration"].asInt(), static_cast<int>(n[pitch].asInt()), static_cast<int>(n["velocity"].asInt())};
}

int countIn(const Bag& b, const NoteKey& k) {
    const auto it = b.find(k);
    return it == b.end() ? 0 : it->second;
}

}  // namespace

MotifDetector topVoiceDetector() {
    return [](const Composition& song, const std::vector<Note>& passage) {
        std::vector<MotifFinding> out;
        if (const auto r = detectDevelopments(song, passage); r.ok())
            for (const auto& o : r->occurrences) addFinding(out, o);
        return out;
    };
}

MotifDetector allVoicesDetector() {
    return [](const Composition& song, const std::vector<Note>& passage) {
        std::vector<MotifFinding> out;
        if (const auto r = searchMotifAllVoices(song, passage); r.ok())
            for (const auto& h : r->hits) addFinding(out, h.occurrence);
        return out;
    };
}

std::vector<std::string> labelEventProblems(const Composition& before, const Composition& after, const Json& label) {
    std::vector<std::string> out;
    const Bag was = bagOf(before), is = bagOf(after);
    Bag gone, come;  // what the label says
    const Json& ch = label["changes"];
    for (const auto& n : ch["removed_notes"].asArray()) ++gone[keyOf(n, n["track_id"].asInt())];
    for (const auto& n : ch["moved_notes"].asArray()) {
        ++gone[keyOf(n, n["track_id"].asInt(), "pitch_from")];
        ++come[keyOf(n, n["track_id"].asInt(), "pitch_to")];
    }
    for (const auto& n : ch["added_notes"].asArray()) ++come[keyOf(n, n["track_id"].asInt())];
    for (const auto& o : label["occurrences"].asArray())
        for (const auto& n : o["notes"].asArray()) ++come[keyOf(n, o["track_id"].asInt())];
    std::set<NoteKey> keys;
    for (const Bag* b : std::initializer_list<const Bag*>{&was, &is, &gone, &come})
        for (const auto& [k, n] : *b) keys.insert(k);
    for (const NoteKey& k : keys) {
        if (countIn(gone, k) > countIn(was, k)) out.push_back("named more often as removed than it was there: " + text(k));
        if (countIn(come, k) > countIn(is, k)) out.push_back("named more often as new than it is there: " + text(k));
        const int real = countIn(is, k) - countIn(was, k), said = countIn(come, k) - countIn(gone, k);
        if (real != said)
            out.push_back((real > said ? "the label misses a new " : "the label misses the end of a ") + text(k));
    }
    // Chords: the symbol in force between every two borders of either song or the label.
    std::set<Tick> borders;
    for (const Composition* c : {&before, &after})
        for (const auto& x : c->chords) borders.insert({x.start, x.start + x.duration});
    for (const auto& r : ch["chords_replaced"].asArray()) borders.insert({r["start"].asInt(), r["start"].asInt() + r["duration"].asInt()});
    for (const Tick t : borders) {
        std::string want = chordAt(before, t);
        int named = 0;
        for (const auto& r : ch["chords_replaced"].asArray()) {
            if (t < r["start"].asInt() || t >= r["start"].asInt() + r["duration"].asInt()) continue;
            if (r["from"].asString() != chordAt(before, t)) out.push_back("the replaced chord at " + std::to_string(t) + " was " + chordAt(before, t));
            want = r["to"].asString();
            ++named;
        }
        if (named > 1) out.push_back("the chord at " + std::to_string(t) + " is named twice");
        if (want != chordAt(after, t)) out.push_back("the chord at " + std::to_string(t) + " is " + chordAt(after, t) + ", the label says " + want);
    }
    // Tempos: the value in force at every tempo border.
    std::set<Tick> tempos;
    std::map<Tick, std::int64_t> set;
    for (const Composition* c : {&before, &after})
        for (const auto& x : c->timeMap.tempos()) tempos.insert(x.tick);
    for (const auto& t : ch["tempo_set"].asArray()) {
        const Tick at = t["tick"].asInt();
        tempos.insert(at);
        if (!set.emplace(at, t["micros_to"].asInt()).second) out.push_back("the tempo at " + std::to_string(at) + " is named twice");
        if (static_cast<std::int64_t>(before.timeMap.microsAt(at)) != t["micros_from"].asInt()) out.push_back("the tempo before the change at " + std::to_string(at) + " is wrong");
    }
    std::set<Tick> hadTempo;
    for (const auto& x : before.timeMap.tempos()) hadTempo.insert(x.tick);
    std::int64_t inForce = static_cast<std::int64_t>(before.timeMap.microsAt(0));
    for (const Tick t : tempos) {
        if (const auto it = set.find(t); it != set.end()) inForce = it->second;
        else if (hadTempo.count(t)) inForce = static_cast<std::int64_t>(before.timeMap.microsAt(t));
        if (inForce != static_cast<std::int64_t>(after.timeMap.microsAt(t))) out.push_back("the tempo at " + std::to_string(t) + " is not the one of the label");
    }
    // Section lengths.
    const auto& lengths = ch["section_changes"].asArray();
    std::size_t matched = 0;
    if (before.sections.size() != after.sections.size()) out.push_back("the number of sections changed");
    else
        for (std::size_t i = 0; i < before.sections.size(); ++i) {
            const auto& a = before.sections[i];
            const auto& b = after.sections[i];
            const auto named = std::count_if(lengths.begin(), lengths.end(), [&](const Json& s) {
                return s["label"].asString() == a.label && s["start_bar"].asInt() == a.startBar + 1 && s["bars_from"].asInt() == a.bars && s["bars_to"].asInt() == b.bars; });
            matched += static_cast<std::size_t>(named);
            if (a.label != b.label || a.startBar != b.startBar || (a.bars != b.bars) != (named == 1)) out.push_back("section " + a.label + " is not as the label says");
        }
    if (matched != lengths.size()) out.push_back("the label names a section change that did not happen");
    return out;
}

bool findingHolds(const Composition& song, const std::vector<Note>& passage, const DevelopmentOccurrence& f) {
    const Track* t = trackOf(song, f.trackId);
    if (!t || passage.empty()) return false;
    // The passage's upper line: the highest note of each onset.
    std::map<Tick, Note> line;
    for (const Note& n : passage)
        if (n.duration > 0 && (!line.count(n.start) || line.at(n.start).pitch < n.pitch)) line[n.start] = n;
    std::vector<Note> m;
    for (const auto& [tick, n] : line) m.push_back(n);
    const auto has = [&](Tick start, Tick slack, int pitch, std::optional<Tick> length) {
        return std::any_of(t->notes.begin(), t->notes.end(), [&](const Note& n) {
            return n.pitch == pitch && std::llabs(n.start - start) <= slack && (!length || n.duration == *length); });
    };
    const auto shape = [&](std::size_t from, std::size_t count, Tick at) {  // the same rhythm and lengths, moved by f.semitones
        for (std::size_t k = 0; k < count; ++k)
            if (!has(at + m[from + k].start - m[from].start, 0, m[from + k].pitch + f.semitones, m[from + k].duration)) return false;
        return true;
    };
    const auto chordsAsSource = [&] {
        for (const Note& n : m)
            if (chordAt(song, f.startTick + n.start - m[0].start) != chordAt(song, n.start)) return false;
        return true;
    };
    if (f.type == "exact") return f.semitones == 0 && shape(0, m.size(), f.startTick) && chordsAsSource();
    if (f.type == "reharmonised") return f.semitones == 0 && shape(0, m.size(), f.startTick) && !chordsAsSource();
    if (f.type == "transposed") return f.semitones != 0 && shape(0, m.size(), f.startTick);
    if (f.type == "fragmented") {
        const std::size_t kept = static_cast<std::size_t>(std::max(0, f.keptNotes ? f.keptNotes : f.matchedNotes));
        if (kept < 2 || kept >= m.size()) return false;
        if (f.keptNotes) return shape(static_cast<std::size_t>(f.motifOffset), kept, f.startTick);
        for (std::size_t o = 0; o + kept <= m.size(); ++o)
            if (shape(o, kept, f.startTick)) return true;
        return false;
    }
    // Pitches of the passage in order, each at a place that the kind allows.
    const auto order = [&](const std::function<bool(std::size_t, Tick)>& allowed) {
        Tick last = -1;
        for (std::size_t k = 0; k < m.size(); ++k) {
            Tick best = -1;
            for (const Note& n : t->notes)
                if (n.pitch == m[k].pitch + f.semitones && n.start > last && n.start >= f.startTick && n.start < f.endTick && allowed(k, n.start) && (best < 0 || n.start < best)) best = n.start;
            if (best < 0) return false;
            last = best;
        }
        return true;
    };
    const Tick sixteenth = song.timeMap.ppq() / 4;
    if (f.type == "varied") {
        if (shape(0, m.size(), f.startTick)) return false;  // an unchanged copy is exact or transposed
        // A grace note may open the place, so the passage begins at one of the first two onsets.
        for (const Note& first : t->notes)
            if (first.start >= f.startTick && first.start <= f.startTick + sixteenth && first.pitch == m[0].pitch + f.semitones &&
                order([&](std::size_t k, Tick at) { return k == 0 ? at == first.start : std::llabs(at - first.start - (m[k].start - m[0].start)) <= sixteenth; }))
                return true;
        return false;
    }
    if (f.type == "re_rhythmed") return order([&](std::size_t k, Tick at) { return k > 0 || at == f.startTick; }) && !shape(0, m.size(), f.startTick);
    if (f.type == "augmented" || f.type == "diminished") {
        double ratio = 0;
        if (const auto slash = f.ratio.find('/'); slash != std::string::npos) ratio = std::atof(f.ratio.c_str()) / std::atof(f.ratio.c_str() + slash + 1);
        else ratio = static_cast<double>(f.endTick - f.startTick) / static_cast<double>(m.back().end() - m.front().start);
        if ((ratio > 1) != (f.type == "augmented") || ratio == 1) return false;
        return order([&](std::size_t k, Tick at) { return std::fabs(static_cast<double>(at - f.startTick) - ratio * static_cast<double>(m[k].start - m[0].start)) <= 4; });
    }
    return false;
}

Json plantedRates(const std::vector<PlantedSongSet>& songs, const std::vector<std::pair<std::string, MotifDetector>>& detectors) {
    // Every planted case once, with the song made again from its label.
    struct Case {
        std::size_t song = 0;
        std::string transform;
        Json label;                 // null: refused
        Composition planted;
        std::vector<Note> passage, other;  // the planted passage; that of the next song
        bool coincident = false;
    };
    std::vector<Case> cases;
    Json problems = Json::array();
    std::map<std::pair<std::size_t, std::string>, std::map<std::int64_t, std::vector<Note>>> passages;  // song, transform -> size -> notes
    for (std::size_t s = 0; s < songs.size(); ++s)
        for (const Json& l : songs[s].labels["plantings"].asArray()) {
            Case c;
            c.song = s;
            c.transform = l["transform"].asString();
            if (!l.contains("status")) {
                auto made = plantTransform(songs[s].song, {songs[s].id, c.transform, static_cast<int>(l["level"].asInt()), static_cast<std::uint64_t>(l["seed"].asInt())});
                if (!made.ok() || compositionSha256(made->output) != l["output_sha256"].asString()) {
                    problems.push(Json(songs[s].id + " " + c.transform + " " + std::to_string(l["level"].asInt()) + ": not the song of its label"));
                    continue;
                }
                c.label = l;
                c.planted = std::move(made->output);
                c.passage = notesOf(l["source"]["notes"]);
                passages[{s, c.transform}][l["level"].asInt()] = c.passage;
            }
            cases.push_back(std::move(c));
        }
    for (Case& c : cases) {
        if (c.label.isNull()) continue;
        for (std::size_t step = 1; step < songs.size() && c.other.empty(); ++step) {  // the next song that has this transform and size
            const auto it = passages.find({(c.song + step) % songs.size(), c.transform});
            if (it != passages.end())
                if (const auto size = it->second.find(c.label["level"].asInt()); size != it->second.end()) c.other = size->second;
        }
    }

    Json out = Json::object();
    out["schema"] = kPlantedRatesSchema;
    out["songs"] = static_cast<std::int64_t>(songs.size());
    Json perDetector = Json::array();
    for (const auto& [name, detect] : detectors) {
        struct Row {
            Count recall, untouched, other;
            std::int64_t planted = 0, refused = 0, coincident = 0;
            std::map<std::size_t, std::array<bool, 3>> songs;  // all found, any false in the untouched song, any false for the other passage
        };
        std::map<std::string, Row> rows;
        std::map<std::string, Count> voices;
        std::map<std::string, std::map<bool, Count>> kinds;  // kind -> odd half -> holds
        for (const Case& c : cases) {
            Row& row = rows[c.transform];
            if (c.label.isNull()) {
                ++row.refused;
                continue;
            }
            const Json& place = c.label["occurrences"].asArray().at(0);
            const auto want = kindsOf(c.label);
            const auto findings = detect(c.planted, c.passage);
            const bool found = foundAt(findings, place, want);
            const bool untouched = foundAt(detect(songs[c.song].song, c.passage), place, want);
            const bool other = !c.other.empty() && foundAt(detect(songs[c.song].song, c.other), place, want);
            ++row.planted;
            row.recall.add(found);
            row.coincident += !found && foundAt(findings, place, {"exact"});
            row.untouched.add(untouched);
            if (!c.other.empty()) row.other.add(other);
            auto& all = row.songs.emplace(c.song, std::array<bool, 3>{true, false, false}).first->second;
            all[0] = all[0] && found;
            all[1] = all[1] || untouched;
            all[2] = all[2] || other;
            voices[voiceOf(c.planted, place)].add(found);
            const std::string& id = songs[c.song].id;
            const bool odd = !id.empty() && (id.back() - '0') % 2 != 0;
            for (const MotifFinding& f : findings)
                if (!f.secondReading) kinds[f.at.type][odd].add(findingHolds(c.planted, c.passage, f.at));
        }
        Json d = Json::object();
        d["name"] = name;
        Json transforms = Json::array();
        for (const PlantTransform t : plantTransforms()) {
            const auto it = rows.find(plantTransformName(t));
            if (it == rows.end()) continue;
            const Row& r = it->second;
            Json j = Json::object();
            j["transform"] = it->first;
            j["planted"] = r.planted;
            j["refused"] = r.refused;
            j["coincident"] = r.coincident;
            j["recall"] = rateJson(r.recall);
            j["false_positive_untouched"] = rateJson(r.untouched);
            j["false_positive_other_passage"] = rateJson(r.other);
            Count allFound, anyUntouched, anyOther;
            for (const auto& [song, v] : r.songs) {
                allFound.add(v[0]);
                anyUntouched.add(v[1]);
                anyOther.add(v[2]);
            }
            Json perSong = Json::object();
            perSong["all_found"] = rateJson(allFound);
            perSong["any_false_untouched"] = rateJson(anyUntouched);
            perSong["any_false_other"] = rateJson(anyOther);
            j["songs"] = perSong;
            transforms.push(j);
        }
        d["transforms"] = transforms;
        Json byVoice = Json::array();
        for (const char* v : {"top", "middle", "lowest", "only"}) {
            Json j = Json::object();
            j["voice"] = v;
            j["recall"] = rateJson(voices[v]);
            byVoice.push(j);
        }
        d["voices"] = byVoice;
        Json byKind = Json::array();
        for (const std::string& kind : developmentTypes())
            for (const bool odd : {true, false}) {
                Json j = Json::object();
                j["kind"] = kind;
                j["half"] = odd ? "odd" : "even";
                j["holds"] = rateJson(kinds[kind][odd]);
                byKind.push(j);
            }
        d["findings"] = byKind;
        perDetector.push(d);
    }
    out["detectors"] = perDetector;
    if (problems.size() > 0) out["problems"] = problems;
    Json open = Json::array();
    for (const char* s : {"other songs, other passages and music written by people: all songs here were generated from plans",
                          "the musical value of a finding",
                          "independence of the cases: four sizes of one song share a seed, so an interval over cases is too narrow; the counts under songs are independent",
                          "that a finding in the untouched song is an error: the passage may really stand there"})
        open.push(Json(s));
    out["not_established"] = open;
    return out;
}

}  // namespace mg::analysis
