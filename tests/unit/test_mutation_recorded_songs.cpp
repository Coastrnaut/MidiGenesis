// MG-1507 FR-006 and FR-013: ten variation operators still give a 4/4 song with one key the same notes as the code before
// they learned to follow metre and key. The hashes below come from that code, never from the code they check.
//
// Recorded at commit c1d3f0447, the last one with the first operator set (the table was filled in 0e40aca48d), like this from the root:
//
//   git worktree add ../MidiGenesis-first-operators c1d3f0447
//   cp tests/unit/test_mutation_recorded_songs.cpp ../MidiGenesis-first-operators/tests/unit/
//   cd ../MidiGenesis-first-operators
//   cmake -P cmake/msvc_env.cmake -- cmake --preset windows-msvc-ninja
//   cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release --target mg_qt_tests
//   ctest --test-dir build/windows-msvc-ninja -C Release -R "^test_mutation_recorded_songs$" -V
//
// There the case prints one line per operator for the table `kRecorded` and fails. Copy the ten lines into this file. With
// the code of today the case never prints a hash it has computed, so a table cannot be filled from the wrong code.
#include "mg_test_main.h"
#include <QtTest>

#include <cstdio>
#include <string>

#include "midigenesis/core/project.h"
#include "midigenesis/evolution/mutation_catalog.h"

using namespace mg;
using namespace mg::evo;

namespace {

struct Recorded {
    const char* op;
    const char* sha256;  // recorded at c1d3f0447; an empty one fails
};

const Recorded kRecorded[] = {
    {"motif.transpose_diatonic", "3d692819cf5dc73fcc52aedd9aac35e06bf4f212582cf400612bdfc24030bab2"},
    {"motif.sequence", "92e138c7dadd20f5d6ebe377ccca16f3244700abdddf66bd720e2df5bb899e5c"},
    {"rhythm.swing_eighths", "170b7f31740e94fcff1b8ca5170e42822743bad1ac2f922d40b316d002f6138c"},
    {"rhythm.syncopate", "127931ce9258c1404f4a396db6cddae3c4bcf7fec35770decebaf6ce313a89f0"},
    {"harmony.substitute", "0fd91ced620629de148e8f59c4d6236524a76c96eb66808deb3afe93f4ee1177"},
    {"harmony.relative_swap", "e256488660cad1f8e20abdcf89bbc708125cea9412e872869c57f25528038366"},
    {"arrangement.harmonize_third", "bb6f20b9ef783f7392a18376db0f74ce409442cf1b3936a82f90fd20b9fb64fc"},
    {"arrangement.pedal_tonic", "e7b44ebf6ae68e00e62446d51fc32ab043880cffb0c4a596c45c0920546ceffa"},
    {"expression.articulation_accent_beats", "47c4a92970582d34f40e47f6d58f286f736c2ebc737fb9de9ea0a776f52e4fc0"},
    {"expression.ghost_offbeats", "bac6400a586472e15c98fa411d91506ca0c566ae804fe0413fbe21ad830de8fe"},
};

// Four bars of 4/4 in C major: C, Am, F and G, with a melody of quarters and eighths.
Composition song() {
    Composition c;
    c.key = {0, "major"};
    c.sections = {{"verse", "verse", 0, 4, 0.5, 0.5, false}};
    Track lead;
    lead.id = c.allocateId();
    lead.name = "Lead";
    lead.role = TrackRole::Lead;
    lead.program = 81;
    const int roots[] = {0, 9, 5, 7};
    const char* symbols[] = {"C", "Am", "F", "G"};
    const char* numerals[] = {"I", "vi", "IV", "V"};
    const int steps[] = {0, 4, 7, 4, 7, 4};                  // above the root of the bar; minor third in the Am bar
    const Tick starts[] = {0, 480, 720, 960, 1440, 1680};    // a quarter, two eighths, a quarter, two eighths
    const Tick lengths[] = {480, 240, 240, 480, 240, 240};
    for (int bar = 0; bar < 4; ++bar) {
        const bool minor = bar == 1;
        for (int i = 0; i < 6; ++i) {
            Note n;
            n.id = c.allocateId();
            n.start = bar * 1920 + starts[i];
            n.duration = lengths[i];
            n.pitch = 60 + roots[bar] + steps[i] - (minor && steps[i] == 4 ? 1 : 0);
            n.velocity = 70 + 5 * i;
            lead.notes.push_back(n);
        }
        ChordEvent chord;
        chord.start = bar * 1920;
        chord.duration = 1920;
        chord.root = roots[bar];
        chord.symbol = symbols[bar];
        chord.roman = numerals[bar];
        chord.pitchClasses = {roots[bar], (roots[bar] + (minor ? 3 : 4)) % 12, (roots[bar] + 7) % 12};
        c.chords.push_back(chord);
    }
    c.tracks.push_back(lead);
    return c;
}

// Every note and chord as plain text, so that a change of the project file format does not matter here.
std::string textOf(const Composition& c) {
    std::string text;
    auto number = [&text](std::int64_t value) { text += std::to_string(value) + " "; };
    for (const Note& n : c.tracks[0].notes) {
        number(n.start);
        number(n.duration);
        number(n.pitch);
        number(n.velocity);
        number(static_cast<int>(n.articulation));
        text += "\n";
    }
    for (const ChordEvent& chord : c.chords) {
        number(chord.start);
        number(chord.duration);
        number(chord.root);
        number(chord.bass);
        for (const int pitchClass : chord.pitchClasses) number(pitchClass);
        text += chord.symbol + " " + chord.roman + "\n";
    }
    return text;
}

// The operator with seeds 1, 2 and 3 on the whole song. Empty when it cannot run or changes nothing.
std::string hashOf(const char* op) {
    const std::string before = textOf(song());
    std::string all;
    for (std::uint64_t seed = 1; seed <= 3; ++seed) {
        Composition c = song();
        MutationTarget target;
        target.track = std::string(op).rfind("harmony.", 0) == 0 ? -1 : 0;
        RandomStream rng(seed);
        if (!applyMutation(c, op, target, rng).ok()) return "";
        const std::string after = textOf(c);
        if (after == before) return "";
        all += after + "--\n";
    }
    return sha256Hex(all);
}

// The first operator set has version 1 everywhere.
bool isTheFirstSet() { return findMutationOp("rhythm.syncopate")->version == 1; }

}  // namespace

class TestMutationRecordedSongs : public QObject {
    Q_OBJECT
private slots:
    void sameNotesAsTheFirstOperatorSet() {
        int missing = 0, different = 0;
        for (const Recorded& row : kRecorded) {
            const std::string hash = hashOf(row.op);
            QVERIFY2(!hash.empty(), (std::string(row.op) + " cannot run on this song or changes nothing").c_str());
            if (isTheFirstSet()) {
                std::printf("    {\"%s\", \"%s\"},\n", row.op, hash.c_str());
            } else if (std::string(row.sha256).empty()) {
                std::printf("not recorded: %s\n", row.op);
                ++missing;
            } else if (hash != row.sha256) {
                std::printf("other notes than the first operator set: %s\n", row.op);
                ++different;
            }
        }
        std::fflush(stdout);
        QVERIFY2(!isTheFirstSet(), "this is the code to record from: copy the lines above into the table of the newer code");
        QVERIFY2(missing == 0, "hashes are missing; record them at c1d3f0447 with the command in the header of this file");
        QCOMPARE(different, 0);
    }
};

MG_QTEST_GUILESS_MAIN(test_mutation_recorded_songs, TestMutationRecordedSongs)
#include "test_mutation_recorded_songs.moc"
