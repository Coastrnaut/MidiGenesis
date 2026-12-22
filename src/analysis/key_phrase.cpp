// MG-2696: the key of a phrase and of each section. See include/midigenesis/analysis/key_phrase.h.
#include "midigenesis/analysis/key_phrase.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <utility>

#include "midigenesis/analysis/brief_adherence.h"
#include "midigenesis/theory/checkers.h"
#include "midigenesis/theory/theory.h"

namespace mg::analysis {
namespace {

constexpr std::size_t kBestKeys = 5;
constexpr int kDrumChannel = 9;

bool isMinor(const KeySignature& key) { return key.scale == "minor"; }

bool pitched(const Track& t) { return t.role != TrackRole::Drums && t.role != TrackRole::Percussion && t.channel != kDrumChannel; }

std::optional<KeySignature> declaredAt(const Composition& song, int bar) {
    if (!song.keyDeclared && song.keyChanges.empty()) return std::nullopt;
    KeySignature key = song.key;
    int since = -1;
    for (const KeyChange& change : song.keyChanges)
        if (change.bar <= bar && change.bar >= since) {
            key = change.key;
            since = change.bar;
        }
    return key;
}

// The weight of one pitch class, counted as the key module counts it.
double weightOf(const Composition& notes, int pitchClass, const KeyOptions& o) {
    double sum = 0;
    for (const Track& t : notes.tracks) {
        const double track = t.role == TrackRole::Bass ? o.bassWeight : 1.0;
        for (const Note& n : t.notes)
            if (theory::pc(n.pitch) == pitchClass) sum += track * (o.input == KeyInput::Count ? 1.0 : static_cast<double>(n.duration));
    }
    return sum;
}

std::vector<KeyScore> bestKeys(const KeyEstimateResult& estimate) {
    std::vector<KeyScore> keys = estimate.scores;
    std::stable_sort(keys.begin(), keys.end(), [](const KeyScore& a, const KeyScore& b) { return a.score > b.score; });
    keys.resize(std::min(keys.size(), kBestKeys));
    return keys;
}

std::string openModeText(const std::string& reason) {
    if (reason == "no_third") return "mode unresolved: no third sounds; ";
    if (reason == "both_thirds") return "mode unresolved: the other third is as strong; ";
    return "";
}

std::string phraseText(const KeyPhrase& p) {
    const KeyEstimateResult& e = p.estimate;
    if (!e.defined) return e.reason == "flat_distribution" ? "undefined: all twelve notes are equally strong" : "undefined: no pitched note";
    if (e.tied) {
        std::string tie = keyChoiceText(e.tiedKeys);
        tie.pop_back();  // the closing bracket
        return tie + "; accuracy not measured)";
    }
    char behind[32];
    std::snprintf(behind, sizeof behind, "%.3f", *e.margin);
    return adherenceKeyText(*e.key) + " (" + openModeText(p.mode.reason) + "estimate; next " + adherenceKeyText(e.runnerUp->key) + ", " + behind +
           " behind; accuracy not measured)";
}

std::vector<SectionChord> chordsOf(const Composition& song, const Section& section, const KeyPhrase& phrase) {
    const Tick from = song.timeMap.barToTick(section.startBar), to = song.timeMap.barToTick(section.startBar + section.bars);
    Composition own;  // the section's chords alone, in the section's key; the stored names belong to the song's key
    own.timeMap = song.timeMap;
    for (ChordEvent chord : song.chords) {
        if (chord.start < from || chord.start >= to) continue;
        chord.roman.clear();
        own.chords.push_back(chord);
    }
    std::map<Tick, std::string> names;
    if (phrase.mode.mode == "major" || phrase.mode.mode == "minor") {
        own.key = *phrase.estimate.key;
        own.keyDeclared = true;
        if (const auto passage = theory::voicedPassageFromComposition(own); passage.ok())
            for (const theory::ChordSpan& chord : passage->chords) names[chord.tick] = chord.roman;
    }
    std::vector<SectionChord> chords;
    for (const ChordEvent& chord : own.chords) {
        const auto name = names.find(chord.start);
        chords.push_back({song.timeMap.tickToBar(chord.start).bar, chord.symbol, name == names.end() ? std::string() : name->second});
    }
    return chords;
}

Json keyJson(const KeySignature& key) { return Json(JsonObject{{"mode", Json(key.scale)}, {"tonic", Json(key.tonic)}}); }

}  // namespace

Composition notesInBars(const Composition& song, int startBar, int bars) {
    const Tick from = song.timeMap.barToTick(startBar);
    const bool toEnd = bars <= 0;
    const Tick to = toEnd ? from : song.timeMap.barToTick(startBar + bars);
    Composition cut;
    cut.timeMap = song.timeMap;
    for (const Track& track : song.tracks) {
        if (!pitched(track)) continue;
        Track part;
        part.role = track.role;
        part.channel = track.channel;
        for (const Note& n : track.notes)
            if (n.start >= from && (toEnd || n.start < to)) part.notes.push_back(n);
        if (!part.notes.empty()) cut.tracks.push_back(std::move(part));
    }
    return cut;
}

std::string keyChoiceText(const std::vector<KeySignature>& keys) {
    std::string text;
    for (const KeySignature& key : keys) text += (text.empty() ? "" : " or ") + adherenceKeyText(key);
    return keys.size() > 1 ? text + " (tie)" : text;
}

ModeReading readMode(const KeyEstimateResult& estimate, double majorThird, double minorThird) {
    if (!estimate.defined) return {"undefined", estimate.reason};
    const bool minor = isMinor(*estimate.key);
    for (const KeySignature& key : estimate.tiedKeys)
        if (isMinor(key) != minor) return {"unresolved", "tie"};
    if (majorThird == 0 && minorThird == 0) return {"unresolved", "no_third"};
    if (minor ? minorThird <= majorThird : majorThird <= minorThird) return {"unresolved", "both_thirds"};
    return {minor ? "minor" : "major", ""};
}

Result<KeyPhrase> keyOfBars(const Composition& song, int startBar, int bars, KeyOptions options) {
    options.mode = KeyMode::NotesOnly;
    const Composition notes = notesInBars(song, startBar, bars);
    auto estimate = estimateKeyWith(notes, options);
    if (!estimate.ok()) return Result<KeyPhrase>(estimate.error());
    KeyPhrase p;
    p.startBar = startBar;
    p.bars = bars;
    p.estimate = std::move(estimate).take();
    if (p.estimate.defined) {
        p.best = bestKeys(p.estimate);
        p.majorThird = weightOf(notes, theory::pc(p.estimate.key->tonic + 4), options);
        p.minorThird = weightOf(notes, theory::pc(p.estimate.key->tonic + 3), options);
    }
    p.mode = readMode(p.estimate, p.majorThird, p.minorThird);
    p.declared = declaredAt(song, startBar);
    p.text = phraseText(p);
    return p;
}

Result<std::vector<SectionKey>> keyOfSections(const Composition& song, const KeyOptions& options) {
    std::vector<SectionKey> rows;
    for (const Section& section : song.sections) {
        if (section.bars <= 0) continue;
        auto phrase = keyOfBars(song, section.startBar, section.bars, options);
        if (!phrase.ok()) return Result<std::vector<SectionKey>>(phrase.error());
        SectionKey row;
        row.section = section.label;
        row.phrase = std::move(phrase).take();
        row.chords = chordsOf(song, section, row.phrase);
        rows.push_back(std::move(row));
    }
    return rows;
}

Json keyPhraseJson(const KeyPhrase& p) {
    Json best = Json::array();
    for (const KeyScore& k : p.best) best.push(Json(JsonObject{{"key", keyJson(k.key)}, {"score", Json(k.score)}}));
    const bool defined = p.estimate.defined;
    Json out = Json::object();
    out["schema"] = Json(kKeyPhraseSchema);
    out["first_bar"] = Json(p.startBar + 1);
    out["last_bar"] = Json(p.startBar + p.bars);
    out["key"] = toJson(p.estimate);
    out["best"] = best;
    out["major_third"] = defined ? Json(p.majorThird) : Json();
    out["minor_third"] = defined ? Json(p.minorThird) : Json();
    out["mode"] = Json(p.mode.mode);
    out["mode_reason"] = Json(p.mode.reason);
    out["declared"] = p.declared ? keyJson(*p.declared) : Json();
    out["accuracy"] = Json("not_measured");
    out["text"] = Json(p.text);
    return out;
}

Json sectionKeysJson(const std::vector<SectionKey>& sections) {
    Json out = Json::array();
    for (const SectionKey& row : sections) {
        Json chords = Json::array();
        for (const SectionChord& c : row.chords)
            chords.push(Json(JsonObject{{"bar", Json(c.bar + 1)}, {"name", c.name.empty() ? Json() : Json(c.name)}, {"symbol", Json(c.symbol)}}));
        Json o = keyPhraseJson(row.phrase);
        o["section"] = Json(row.section);
        o["chords"] = chords;
        out.push(o);
    }
    return out;
}

}  // namespace mg::analysis
