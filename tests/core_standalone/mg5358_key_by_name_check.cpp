// MG-5358 (core.mg5358.key_by_name.*): the three-list comparison and the key correction show a key by its name ("Bb major"),
// not by its number ("10 major"). The names are written out below, so the test doesn't repeat the rule that it checks. The
// two keys with six sharps or flats are taken from the shared rule, because MG-5353 may rename them. Qt-free (mg_core
// only), offline. MG-5430: the label of a pivot chord names its key, too. Usage: mg5358_key_by_name_check compare|correct|pivot.
#include "mg_test_main.h"

#include <cstdio>
#include <optional>
#include <string>

#include "midigenesis/analysis/notation_correction.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/generators/tonal_motion.h"
#include "midigenesis/theory/theory.h"
#include "midigenesis/workspace/three_list_diff.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;

namespace {

const char* const kMajor[12] = {"C", "Db", "D", "Eb", "E", "F", "", "G", "Ab", "A", "Bb", "B"};
const char* const kMinor[12] = {"C", "C#", "D", "", "E", "F", "F#", "G", "G#", "A", "Bb", "B"};

std::string expectedName(int tonic, const std::string& scale) {
    std::string note = (scale == "minor" ? kMinor : kMajor)[tonic];
    if (note.empty()) note = theory::spellPitchClass(tonic, theory::keyPrefersFlats(tonic, scale));
    return note + " " + scale;
}

int compare() {
    for (const std::string scale : {"major", "minor"})
        for (int tonic = 0; tonic < 12; ++tonic) {
            Composition from, to;
            from.key = KeySignature{2, "dorian"};
            to.key = KeySignature{tonic, scale};
            const auto d = ws::compareThreeLists(from, to);
            CHECK(d.notes.empty() && d.expression.empty() && d.notation.size() == 1);
            CHECK(d.notation[0].field == "key" && d.notation[0].note == 0 && d.notation[0].track == 0);
            CHECK(d.notation[0].text == "D dorian -> " + expectedName(tonic, scale));
        }
    Composition from, to;
    from.key = KeySignature{0, "major"};
    to.key = KeySignature{10, "major"};
    CHECK(ws::compareThreeLists(from, to).notation.at(0).text == "C major -> Bb major");
    to.key = KeySignature{10, "mixolydian"};
    CHECK(ws::compareThreeLists(from, to).notation.at(0).text == "C major -> Bb mixolydian");
    // Later key changes are counted, not named.
    to.key = from.key;
    to.keyChanges.push_back({4, KeySignature{10, "major"}});
    const auto later = ws::compareThreeLists(from, to);
    CHECK(later.notation.size() == 1 && later.notation[0].field == "key_changes" && later.notation[0].text == "0 -> 1");
    return 0;
}

int correct() {
    for (const std::string scale : {"major", "minor"})
        for (int tonic = 0; tonic < 12; ++tonic) {
            Composition song;
            song.keyDeclared = false;
            const auto o = analysis::correctNotation(song, {KeySignature{tonic, scale}, std::nullopt});
            CHECK(o.applied && o.changed && !o.changes.empty());
            CHECK(o.changes.front() == "opening key set to " + expectedName(tonic, scale));
            CHECK(song.key == (KeySignature{tonic, scale}));  // stored as before
        }
    // A number outside 0 to 11 is refused before a line is written.
    Composition song;
    const auto bad = analysis::correctNotation(song, {KeySignature{12, "major"}, std::nullopt});
    CHECK(!bad.applied && bad.code == "notation.bad_key" && bad.changes.empty());
    return 0;
}

// Both plans with a shared chord, from every home key: one label "<numeral> (pivot: <numeral> in <home key by name>)".
int pivot() {
    int seen = 0;
    for (const std::string id : {"tm_pivot_modulation", "tm_return_to_tonic"})
        for (const std::string scale : {"major", "minor"})
            for (int tonic = 0; tonic < 12; ++tonic) {
                gen::StrategyInput in;
                in.ctx.timeMap.setTempo(0, 120);
                in.ctx.timeMap.setMeter(0, 4, 4);
                in.ctx.key = KeySignature{tonic, scale};
                in.role = TrackRole::Lead;
                in.startBar = 0;
                in.bars = 8;
                in.low = 48;
                in.high = 84;
                for (const auto& s : gen::GeneratorRegistry::builtin().list())
                    if (s.id == id)
                        for (const auto& p : s.params) in.params[p.name] = p.def;
                CHECK(!in.params.empty());
                RandomStream rng(7);
                const auto plan = gen::tonal::tonalPlan(id, in, rng);
                CHECK(plan.ok());
                int labels = 0;
                for (const auto& chord : plan->chords) {
                    const auto at = chord.roman.find(" (pivot");
                    if (at == std::string::npos) continue;
                    ++labels;
                    const std::string tail = " in " + expectedName(tonic, scale) + ")";
                    CHECK(chord.roman.compare(at, 9, " (pivot: ") == 0 && chord.roman.size() > at + 9 + tail.size());
                    CHECK(chord.roman.compare(chord.roman.size() - tail.size(), tail.size(), tail) == 0);
                    // The numeral named is the chord that sounds, read in the home key.
                    const std::string numeral = chord.roman.substr(at + 9, chord.roman.size() - tail.size() - at - 9);
                    const auto named = theory::romanToChord(numeral, in.ctx.key);
                    CHECK(named.ok() && !chord.pcs.empty() && named->root == ((chord.pcs.front() % 12) + 12) % 12);
                }
                CHECK(labels == 1);
                ++seen;
            }
    CHECK(seen == 48);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg5358_key_by_name_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    int rc = 2;
    if (which == "compare") rc = compare();
    else if (which == "correct") rc = correct();
    else if (which == "pivot") rc = pivot();
    else std::fprintf(stderr, "usage: mg5358_key_by_name_check compare|correct|pivot\n");
    if (rc == 0) std::printf("mg5358_key_by_name_check: OK %s\n", which.c_str());
    return rc;
}
