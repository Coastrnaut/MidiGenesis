// MG-5349 core.mg5349.score_spelling.<case>: the notes of score.musicxml are named by the key signature written before them.
//   sharps    F# major and the minor key on D#: six sharps and F# G# A# B C# D# E#, each in its octave;
//   keys      every built-in scale on every root with all twelve notes. Nine scales (major, minor and their relatives) follow the
//             signature; PF: the rule before fails for exactly nine keys, all on F# or D#;
//   modes     the fourteen other scales, church modes among them, keep the names of before (until MG-4216), such as C# dorian;
//   changes   C major to F# major at bar 2; a note held from E flat major into E major keeps its name and is reported (MG-1529);
//   chords    a chord symbol without a text is named by the same rule, the song's own text stays (MG-2246).
// Qt-free (mg_core only), offline, made-up songs. specs/5349-mg-5349-score-notes-follow-key-signature.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/export/musicxml_import.h"
#include "midigenesis/export/package.h"
#include "midigenesis/theory/theory.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using Names = std::vector<std::string>;

// Quarter notes one after the other.
Composition song(const KeySignature& key, const std::vector<int>& pitches) {
    Composition c;
    c.key = key;
    c.keyDeclared = true;
    c.timeMap.setTempo(0, 120);
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = TrackRole::Lead;
    Tick at = 0;
    for (const int p : pitches) {
        t.notes.push_back({c.allocateId(), at, 480, p, 90});
        at += 480;
    }
    c.tracks.push_back(t);
    return c;
}

std::string inside(const std::string& s, const std::string& tag) {
    const auto open = "<" + tag + ">";
    const auto i = s.find(open);
    if (i == std::string::npos) return "";
    return s.substr(i + open.size(), s.find("</" + tag + ">", i) - i - open.size());
}
std::string accidental(const std::string& alter) { return alter.empty() ? "" : alter == "1" ? "#" : alter == "-1" ? "b" : "?" + alter; }

// The written notes as text, such as "E#4".
Names written(const std::string& xml) {
    Names out;
    for (auto p = xml.find("<pitch>"); p != std::string::npos; p = xml.find("<pitch>", p + 1)) {
        const auto one = xml.substr(p, xml.find("</pitch>", p) - p);
        out.push_back(inside(one, "step") + accidental(inside(one, "alter")) + inside(one, "octave"));
    }
    return out;
}

// The names of the seven letters under a signature, by pitch class; empty where it holds no note. Written out by hand.
Names signatureNames(int fifths) {
    static const char* const kSharps[7] = {"F#", "C#", "G#", "D#", "A#", "E#", "B#"};
    static const char* const kFlats[7] = {"Bb", "Eb", "Ab", "Db", "Gb", "Cb", "Fb"};
    Names letters = {"C", "D", "E", "F", "G", "A", "B"};
    for (int i = 0; i < std::abs(fifths); ++i) {
        const std::string name = fifths > 0 ? kSharps[i] : kFlats[i];
        for (auto& l : letters)
            if (l[0] == name[0]) l = name;
    }
    Names out(12);
    for (const auto& l : letters) out[static_cast<std::size_t>(theory::pitchClassFromName(l).value())] = l;
    return out;
}

// The scales whose notes follow the signature (spec, FR-001).
bool follows(const std::string& scale) {
    for (const char* s : {"major", "ionian", "major_pentatonic", "minor", "aeolian", "harmonic_minor", "melodic_minor", "minor_pentatonic", "blues"})
        if (scale == s) return true;
    return false;
}

const std::vector<int> kTwelve = {60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71};

int sharps() {
    const std::pair<KeySignature, std::vector<int>> songs[] = {
        {{6, "major"}, {66, 68, 70, 71, 73, 75, 77}}, {{3, "minor"}, {66, 68, 70, 71, 73, 75, 77}}};
    for (const auto& [key, pitches] : songs) {
        const auto score = exporter::toMusicXml(song(key, pitches));
        CHECK(score.ok());
        const std::string& xml = score.value().xml;
        CHECK(inside(xml, "fifths") == "6" && inside(xml, "mode") == key.scale);
        const auto names = written(xml);
        for (const auto& n : names) std::fprintf(stderr, "%s ", n.c_str());
        CHECK(names == (Names{"F#4", "G#4", "A#4", "B4", "C#5", "D#5", "E#5"}));
        const auto back = exporter::readMusicXml(xml);
        CHECK(back.ok() && back.value().notation.empty() && back.value().song.tracks.size() == 1);
        const auto& notes = back.value().song.tracks[0].notes;
        CHECK(notes.size() == pitches.size());
        for (std::size_t i = 0; i < notes.size(); ++i) CHECK(notes[i].pitch == pitches[i]);
    }
    return 0;
}

int keys() {
    int songs = 0, wrong = 0;
    Names differs;  // the keys in which the rule before gives another name
    for (const auto& scale : theory::builtinScales()) {
        if (!follows(scale.name)) continue;
        for (int tonic = 0; tonic < 12; ++tonic) {
            const auto score = exporter::toMusicXml(song({tonic, scale.name}, kTwelve));
            CHECK(score.ok());
            const std::string& xml = score.value().xml;
            const auto signature = signatureNames(std::stoi(inside(xml, "fifths")));
            const bool flats = theory::keyPrefersFlats(tonic, scale.name);
            const auto names = written(xml);
            CHECK(names.size() == 12);
            bool same = true;
            for (int p = 0; p < 12; ++p) {
                const auto i = static_cast<std::size_t>(p);
                const std::string before = theory::spellPitchClass(p, flats);
                const std::string want = signature[i].empty() ? before : signature[i];
                same = same && before == want;
                if (names[i] == want + "4") continue;
                std::fprintf(stderr, "%d %s: %s, expected %s4\n", tonic, scale.name.c_str(), names[i].c_str(), want.c_str());
                ++wrong;
            }
            if (!same) differs.push_back(std::to_string(tonic) + " " + scale.name);
            const auto back = exporter::readMusicXml(xml);
            CHECK(back.ok());
            if (!back.value().notation.empty()) {
                std::fprintf(stderr, "%d %s: %s\n", tonic, scale.name.c_str(), back.value().notation[0].text().c_str());
                ++wrong;
            }
            ++songs;
        }
    }
    CHECK(songs == 108);
    std::sort(differs.begin(), differs.end());
    for (const auto& k : differs) std::fprintf(stderr, "changed: %s\n", k.c_str());
    CHECK(differs == (Names{"3 aeolian", "3 blues", "3 harmonic_minor", "3 melodic_minor", "3 minor", "3 minor_pentatonic", "6 ionian", "6 major",
                            "6 major_pentatonic"}));  // PF: the rule before; the other 99 keys keep every name (FR-007)
    CHECK(wrong == 0);
    return 0;
}

int modes() {
    int songs = 0;
    for (const auto& scale : theory::builtinScales()) {
        if (follows(scale.name)) continue;
        for (int tonic = 0; tonic < 12; ++tonic) {
            const auto score = exporter::toMusicXml(song({tonic, scale.name}, kTwelve));
            CHECK(score.ok());
            const auto names = written(score.value().xml);
            CHECK(names.size() == 12);
            for (int p = 0; p < 12; ++p) {
                const std::string before = theory::spellPitchClass(p, theory::keyPrefersFlats(tonic, scale.name)) + "4";
                if (names[static_cast<std::size_t>(p)] == before) continue;
                std::fprintf(stderr, "%d %s: %s, before %s\n", tonic, scale.name.c_str(), names[static_cast<std::size_t>(p)].c_str(), before.c_str());
                return 1;
            }
            ++songs;
        }
    }
    CHECK(songs == 168);
    const auto dorian = exporter::toMusicXml(song({1, "dorian"}, {61, 63, 64, 66, 68, 70, 71}));
    CHECK(dorian.ok() && written(dorian.value().xml) == (Names{"C#4", "D#4", "E4", "F#4", "G#4", "A#4", "B4"}));
    return 0;
}

int changes() {
    Composition c = song({0, "major"}, {65, 66, 65, 65, 65, 66, 65, 65});
    c.keyChanges = {{1, {6, "major"}}};
    const auto score = exporter::toMusicXml(c);
    CHECK(score.ok());
    CHECK(written(score.value().xml) == (Names{"F4", "F#4", "F4", "F4", "E#4", "F#4", "E#4", "E#4"}));

    Composition held = song({3, "major"}, {63});
    held.tracks[0].notes[0].duration = 2 * 1920;
    held.keyChanges = {{1, {4, "major"}}};
    const auto tied = exporter::toMusicXml(held);
    CHECK(tied.ok());
    CHECK(written(tied.value().xml) == (Names{"Eb4", "Eb4"}));
    const auto found = exporter::scoreNotation(tied.value().xml);
    CHECK(found.size() == 1 && found[0].text() == "bar 2, part 1 \"Lead\": 1 note written as Eb instead of D#");
    return 0;
}

int chords() {
    Composition c = song({6, "major"}, {66, 66, 66, 66});
    ChordEvent bare, named;
    bare.start = 0;
    bare.duration = 960;
    bare.root = 5;  // no text: named by the signature
    named.start = 960;
    named.duration = 960;
    named.root = 6;
    named.symbol = "Gb";  // the song's own text
    c.chords = {bare, named};
    const auto score = exporter::toMusicXml(c, nullptr, {true});
    CHECK(score.ok());
    const std::string& xml = score.value().xml;
    const auto first = xml.find("<harmony>"), second = xml.find("<harmony>", first + 1);
    CHECK(first != std::string::npos && second != std::string::npos);
    CHECK(inside(xml.substr(first), "root-step") + accidental(inside(xml.substr(first, second - first), "root-alter")) == "E#");
    CHECK(inside(xml.substr(second), "root-step") + accidental(inside(xml.substr(second), "root-alter")) == "Gb");
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(mg5349_score_spelling_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    int rc = 2;
    if (which == "sharps") rc = sharps();
    else if (which == "keys") rc = keys();
    else if (which == "modes") rc = modes();
    else if (which == "changes") rc = changes();
    else if (which == "chords") rc = chords();
    else std::fprintf(stderr, "usage: mg5349_score_spelling_check sharps|keys|modes|changes|chords\n");
    if (rc == 0) std::printf("mg5349_score_spelling_check: OK %s\n", which.c_str());
    return rc;
}
