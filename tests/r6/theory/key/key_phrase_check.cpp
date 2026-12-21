// MG-2696: the key of a phrase, honest ties and the full mode contract. Planted songs, offline.
//   phrase                 core.key_phrase: bars and sections, open modes, ties, texts
//   card                   core.song_card_key_tie: the song card names every tied key and reports no false mismatch
//   allmodes FILE          core.key_all_modes: every mode, profile and input against the committed record
//   allmodes FILE capture  writes that record (only for an intended change)
//   invariance             core.key_invariance: what may move the estimate and what may not, for each combination
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <functional>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/analysis/key_phrase.h"
#include "midigenesis/shell/song_content.h"

namespace {
using namespace mg;
using namespace mg::analysis;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    std::printf("FAIL %s\n", what.c_str());
    ++failures;
}

constexpr Tick kBeat = 480;

Track line(TrackRole role, const std::vector<int>& pitches, Tick start = 0) {
    Track t;
    t.name = roleName(role);
    t.role = role;
    for (int pitch : pitches) {
        Note n;
        n.start = start;
        n.duration = kBeat;
        n.pitch = pitch;
        t.notes.push_back(n);
        start += kBeat;
    }
    return t;
}

Composition songOf(const std::vector<Track>& tracks) {
    Composition c;
    c.tracks = tracks;
    return c;
}

ChordEvent chord(Tick start, int root, std::vector<int> pitchClasses, const std::string& symbol) {
    ChordEvent e;
    e.start = start;
    e.duration = 4 * kBeat;
    e.root = root;
    e.pitchClasses = std::move(pitchClasses);
    e.symbol = symbol;
    e.roman = "V";  // wrong on purpose: a section names its chords itself
    return e;
}

const std::vector<int> kTuneInC{60, 64, 67, 72, 65, 69, 67, 65, 64, 62, 71, 67, 60, 64, 67, 60};  // four bars

// Bars 1-4 in C major, bars 5-8 the same tune in E flat major; one section and two chords on each half.
Composition twoKeys() {
    std::vector<int> pitches = kTuneInC;
    for (int p : kTuneInC) pitches.push_back(p + 3);
    Composition c = songOf({line(TrackRole::Lead, pitches)});
    c.keyDeclared = true;
    c.sections = {Section{"first", "verse", 0, 4}, Section{"second", "chorus", 4, 4}};
    const Tick half = 16 * kBeat;
    c.chords = {chord(0, 0, {0, 4, 7}, "C"), chord(4 * kBeat, 5, {5, 9, 0}, "F"), chord(half, 3, {3, 7, 10}, "Eb"), chord(half + 4 * kBeat, 10, {10, 2, 5}, "Bb")};
    return c;
}

KeyPhrase bars(const Composition& c, int startBar, int count) {
    auto p = keyOfBars(c, startBar, count);
    check(p.ok(), "the phrase can be read");
    return p.ok() ? std::move(p).take() : KeyPhrase{};
}

void checkPhrases() {
    const Composition c = twoKeys();
    const KeyPhrase first = bars(c, 0, 4), second = bars(c, 4, 4);
    check(first.estimate.key == KeySignature{0, "major"} && first.mode.mode == "major", "bars 1-4 are in C major");
    check(second.estimate.key == KeySignature{3, "major"} && second.mode.mode == "major", "bars 5-8 are in E flat major");
    check(second.best.size() == 5 && second.best[0].key == *second.estimate.key && second.best[1].key == second.estimate.runnerUp->key, "the best five keys start with the estimate and its rival");
    check(std::is_sorted(second.best.begin(), second.best.end(), [](const KeyScore& a, const KeyScore& b) { return a.score > b.score; }), "the best keys fall in score");
    check(second.majorThird == 4 * kBeat && second.minorThird == 0, "the weights of both thirds are shown");
    check(second.declared == KeySignature{0, "major"}, "the declared key stands apart");
    check(second.text.find("(estimate; next ") != std::string::npos && second.text.find(" behind; accuracy not measured)") != std::string::npos, "the text calls it an estimate: " + second.text);
    const Json shown = keyPhraseJson(second);
    check(shown["first_bar"].asInt() == 5 && shown["last_bar"].asInt() == 8 && shown["accuracy"].asString() == "not_measured", "bars count from 1");

    Composition undeclared = c;
    undeclared.keyDeclared = false;
    check(!bars(undeclared, 0, 4).declared, "an undeclared key stays empty");
}

void checkOpenModes() {
    const KeyPhrase fifths = bars(songOf({line(TrackRole::Lead, {60, 67, 60, 67})}), 0, 1);
    check(fifths.mode.mode == "unresolved" && fifths.mode.reason == "no_third", "without a third the mode is open");
    check(fifths.text.find("mode unresolved: no third sounds") != std::string::npos, "the text says why");
    const KeyPhrase both = bars(songOf({line(TrackRole::Lead, {60, 67, 60, 67, 63, 64})}), 0, 2);
    check(both.mode.mode == "unresolved" && both.mode.reason == "both_thirds", "with both thirds the mode is open");

    KeyEstimateResult tie;
    tie.defined = tie.tied = true;
    tie.tiedKeys = {{0, "major"}, {9, "minor"}};
    tie.key = tie.tiedKeys.front();
    check(readMode(tie, 10, 0).mode == "unresolved" && readMode(tie, 10, 0).reason == "tie", "a tie of a major and a minor key leaves the mode open");
    check(keyChoiceText(tie.tiedKeys) == "C major or A minor (tie)", "a tie names both keys");
    check(keyChoiceText({{0, "major"}}) == "C major", "one key stands alone");

    const KeyPhrase augmented = bars(songOf({line(TrackRole::Lead, {60, 64, 68})}), 0, 1);
    check(augmented.estimate.tiedKeys.size() == 3, "an augmented triad fits three keys");
    check(augmented.text.find(keyChoiceText(augmented.estimate.tiedKeys).substr(0, 20)) == 0 && augmented.text.find("(tie; accuracy not measured)") != std::string::npos,
          "the phrase text names them: " + augmented.text);

    const KeyPhrase silent = bars(songOf({line(TrackRole::Drums, {36, 38})}), 0, 1);
    check(silent.mode.mode == "undefined" && silent.mode.reason == "empty" && silent.best.empty(), "drums alone have no key");
    std::vector<int> all;
    for (int p = 60; p < 72; ++p) all.push_back(p);
    check(bars(songOf({line(TrackRole::Lead, all)}), 0, 3).mode.reason == "flat_distribution", "twelve equal notes have no key");
}

void checkSections() {
    Composition c = twoKeys();
    const auto rows = keyOfSections(c);
    check(rows.ok() && rows->size() == 2, "one row per section");
    if (!rows.ok() || rows->size() != 2) return;
    const SectionKey& second = rows.value()[1];
    check(second.section == "second" && second.phrase.estimate.key == KeySignature{3, "major"}, "the second section has its own key");
    check(second.chords.size() == 2 && second.chords[0].name == "I" && second.chords[1].name == "V" && second.chords[1].symbol == "Bb", "its chords are named in that key");
    check(second.chords.size() == 2 && second.chords[0].bar == 4 && second.chords[1].bar == 5, "the chords keep their bars");
    check(rows.value()[0].chords.size() == 2 && rows.value()[0].chords[1].name == "IV", "the first section's chords are named in C major");

    c.tracks = {line(TrackRole::Lead, {60, 67, 60, 67})};
    const auto open = keyOfSections(c);
    check(open.ok() && open.value()[0].chords.size() == 2 && open.value()[0].chords[0].name.empty() && open.value()[0].chords[0].symbol == "C", "an open mode names no chord");
    c.sections.clear();
    check(keyOfSections(c).ok() && keyOfSections(c)->empty(), "without sections there are no rows");
}

void checkCard() {
    Composition c = songOf({line(TrackRole::Lead, {60, 64, 68})});  // C, E and G sharp major fit equally well
    c.keyDeclared = true;
    c.key = {4, "major"};
    const shell::KeyRow row = shell::keyRows(c)[0];
    const std::string text = shell::keyRowText(row);
    check(row.tiedKeys.size() == 3 && text.find("estimated " + keyChoiceText(row.tiedKeys)) != std::string::npos, "the card names every tied key: " + text);
    check(text.find(" or ") != std::string::npos && text.find("(tie)") != std::string::npos, "and calls it a tie");
    check(!row.mismatch, "a tied key that is the declared one is no mismatch");
    c.key = {2, "major"};
    check(shell::keyRows(c)[0].mismatch, "a tie without the declared key is a mismatch");
}

// ---- every combination ----

std::vector<KeyOptions> allOptions() {
    std::vector<KeyOptions> out;
    for (KeyMode mode : {KeyMode::Shipped, KeyMode::NotesOnly})
        for (KeyProfile profile : {KeyProfile::Kk, KeyProfile::Temperley})
            for (KeyInput input : {KeyInput::Duration, KeyInput::Count}) {
                KeyOptions o;
                o.mode = mode;
                o.profile = profile;
                o.input = input;
                out.push_back(o);
            }
    return out;
}

std::string nameOf(const KeyOptions& o) { return keyModeName(o.mode) + "/" + keyProfileName(o.profile) + "/" + keyInputName(o.input); }

std::map<std::string, Composition> plantedSongs() {
    std::map<std::string, Composition> songs;
    songs["two_keys"] = twoKeys();
    Composition bass = songOf({line(TrackRole::Lead, {69, 72, 76, 74, 71, 68, 69}), line(TrackRole::Bass, {45, 45, 40, 40, 45})});
    bass.tracks[1].notes[2].duration = 3 * kBeat;  // so that duration and count differ
    bass.chords = {chord(0, 9, {9, 0, 4}, "Am"), chord(4 * kBeat, 4, {4, 8, 11}, "E")};
    songs["minor_with_bass"] = bass;
    songs["augmented"] = songOf({line(TrackRole::Lead, {60, 64, 68})});
    songs["silent"] = Composition{};
    return songs;
}

KeyEstimateResult estimateOf(const Composition& c, const KeyOptions& o) {
    auto r = estimateKeyWith(c, o);
    check(r.ok(), nameOf(o) + ": the estimate runs");
    return r.ok() ? std::move(r).take() : KeyEstimateResult{};
}

std::string recordOfAllModes() {
    std::ostringstream out;
    for (const auto& [name, song] : plantedSongs())
        for (const KeyOptions& o : allOptions()) {
            const KeyEstimateResult r = estimateOf(song, o);
            char numbers[64] = "";
            if (r.defined) std::snprintf(numbers, sizeof numbers, " score=%.9f margin=%.9f", *r.score, *r.margin);
            out << name << ' ' << nameOf(o) << ": " << (r.defined ? keyChoiceText(r.tiedKeys) : "undefined " + r.reason) << numbers << "\n";
        }
    return out.str();
}

void checkAllModes(const std::string& file, bool capture) {
    const std::string now = recordOfAllModes();
    if (capture) {
        std::ofstream(file, std::ios::binary) << now;
        return;
    }
    std::ifstream in(file);
    check(in.good(), "the record can be read");
    std::istringstream lines(now);
    std::string want, got;
    while (std::getline(lines, got)) {
        std::getline(in, want);
        if (!want.empty() && want.back() == '\r') want.pop_back();
        check(want == got, "recorded '" + want + "', now '" + got + "'");
    }
    check(!std::getline(in, want), "the record has no more lines");
}

// ---- invariance ----

using Change = std::function<void(Composition&)>;

void eachNote(Composition& c, const std::function<void(Note&)>& edit) {
    for (Track& t : c.tracks)
        for (Note& n : t.notes) edit(n);
}

// True when both agree: the same tied keys, moved by `semitones`, and the same scores within 1e-9.
bool sameEstimate(const KeyEstimateResult& a, const KeyEstimateResult& b, int semitones = 0) {
    if (a.defined != b.defined || a.reason != b.reason || a.tiedKeys.size() != b.tiedKeys.size()) return false;
    for (const KeySignature& key : a.tiedKeys) {
        const KeySignature moved{(key.tonic + semitones) % 12, key.scale};
        if (std::find(b.tiedKeys.begin(), b.tiedKeys.end(), moved) == b.tiedKeys.end()) return false;
    }
    return !a.defined || (std::abs(*a.score - *b.score) <= 1e-9 && std::abs(*a.margin - *b.margin) <= 1e-9);
}

void checkInvariance() {
    const std::vector<std::pair<std::string, Change>> harmless{
        {"octaves", [](Composition& c) { int i = 0; eachNote(c, [&](Note& n) { n.pitch += (i++ % 2 == 0) ? 12 : -12; }); }},
        {"note order", [](Composition& c) { for (Track& t : c.tracks) std::reverse(t.notes.begin(), t.notes.end()); }},
        {"time scale", [](Composition& c) { eachNote(c, [](Note& n) { n.start *= 2; n.duration *= 2; }); }},
        {"declared key", [](Composition& c) { c.key = {6, "minor"}; c.keyDeclared = true; c.keyChanges = {{1, {1, "major"}}}; }},
        {"a drum part", [](Composition& c) { c.tracks.push_back(line(TrackRole::Drums, {36, 38, 42, 46})); }},
        {"sections", [](Composition& c) { c.sections = {Section{"other", "verse", 0, 1}}; }},
    };
    std::size_t shippedMoved = 0;
    for (const auto& [name, song] : plantedSongs())
        for (const KeyOptions& o : allOptions()) {
            const std::string where = name + " " + nameOf(o) + ": ";
            const KeyEstimateResult before = estimateOf(song, o);
            for (const auto& [what, change] : harmless) {
                Composition changed = song;
                change(changed);
                check(sameEstimate(before, estimateOf(changed, o)), where + what + " changes nothing");
            }
            for (int n = 1; n < 12; ++n) {
                Composition moved = song;
                eachNote(moved, [&](Note& note) { note.pitch += n; });
                for (ChordEvent& e : moved.chords) e.root = (e.root + n) % 12;
                check(sameEstimate(before, estimateOf(moved, o), n), where + "transposed by " + std::to_string(n));
            }
            Composition otherChords = song;
            otherChords.chords = {chord(0, 1, {1, 5, 8}, "Db")};
            for (int root = 0; root < 12; ++root) {
                otherChords.chords.back().root = root;
                const bool same = sameEstimate(before, estimateOf(otherChords, o));
                if (o.mode == KeyMode::NotesOnly) check(same, where + "the chord map changes nothing");
                else if (!same) ++shippedMoved;
            }
        }
    check(shippedMoved > 0, "the shipped mode reads the last chord");
}

}  // namespace

MG_TEST_MAIN_ARGS(key_phrase_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "phrase") {
        checkPhrases();
        checkOpenModes();
        checkSections();
    } else if (mode == "card") {
        checkCard();
    } else if (mode == "allmodes" && argc > 2) {
        checkAllModes(argv[2], argc > 3 && std::string(argv[3]) == "capture");
    } else if (mode == "invariance") {
        checkInvariance();
    } else {
        std::printf("usage: key_phrase_check phrase | card | allmodes FILE [capture] | invariance\n");
        return 2;
    }
    std::printf("key_phrase_check %s: %d failure(s)\n", mode.c_str(), failures);
    return failures == 0 ? 0 : 1;
}
