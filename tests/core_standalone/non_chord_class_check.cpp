// MG-3380 evaluation.non_chord_class: why a note is not a tone of its chord. Each case is a small song of its own whose
// classes are written down here, not computed. Qt-free. Prints "non_chord_class_check: OK".
#include "mg_test_main.h"

#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/chord_fit_span.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/analysis/non_chord_class.h"

#define CHECK(x)                                                                         \
    do {                                                                                 \
        if (!(x)) {                                                                      \
            std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); \
            return 1;                                                                    \
        }                                                                                \
    } while (0)

namespace {
using namespace mg;
using namespace mg::analysis;

constexpr Tick kBeat = 480;
constexpr Tick kBar = 4 * kBeat;  // 4/4

ChordEvent chord(Tick start, Tick len, int root, std::vector<int> pcs) {
    ChordEvent c;
    c.start = start;
    c.duration = len;
    c.root = root;
    c.pitchClasses = std::move(pcs);
    return c;
}
ChordEvent chordC(Tick start, Tick len = kBar) { return chord(start, len, 0, {0, 4, 7}); }
ChordEvent chordF(Tick start, Tick len = kBar) { return chord(start, len, 5, {5, 9, 0}); }
ChordEvent chordG(Tick start, Tick len = kBar) { return chord(start, len, 7, {7, 11, 2}); }

struct N {
    Tick start, duration;
    int pitch;
};

Composition song(std::vector<ChordEvent> chords, const std::vector<N>& notes) {
    Composition c;
    c.key = KeySignature{0, "major"};
    c.chords = std::move(chords);
    Track t;
    t.id = 1;
    t.name = "LINE";
    t.role = TrackRole::Lead;
    StableId id = 10;
    for (const N& n : notes) {
        Note x;
        x.id = id++;
        x.start = n.start;
        x.duration = n.duration;
        x.pitch = n.pitch;
        t.notes.push_back(x);
    }
    c.tracks.push_back(std::move(t));
    return c;
}

// One word per part, in order: "-" for a chord tone, "?" for a part without a chord, else the class.
std::string classes(const Composition& c, std::vector<std::optional<NonChordPart>>* parts = nullptr) {
    const HarmonicSettings settings = harmonicSettingsFrom(c);
    const auto tracks = spanChordFitSegments(c, settings);
    if (tracks.size() != 1) return "no track";
    const auto found = classifyNonChordParts(c, tracks[0], settings);
    std::string out;
    for (std::size_t i = 0; i < found.size(); ++i) {
        const ChordFitSegment& seg = tracks[0].segments[i];
        out += (i ? " " : "");
        out += found[i] ? nonChordClassName(found[i]->kind) : !seg.chord ? "?" : seg.chordTone ? "-" : "missing";
    }
    if (parts) *parts = found;
    return out;
}

std::vector<N> quarters(const std::vector<int>& pitches) {
    std::vector<N> out;
    for (const int p : pitches) out.push_back({static_cast<Tick>(out.size()) * kBeat, kBeat, p});
    return out;
}

int suspension() {
    std::vector<std::optional<NonChordPart>> parts;
    // C over C, held a beat into G, then B: the part over G is a suspension.
    const Composition down = song({chordC(0), chordG(kBar)}, {{0, kBar + kBeat, 72}, {kBar + kBeat, 3 * kBeat, 71}});
    CHECK(classes(down, &parts) == "- suspension -");
    CHECK(parts[1]->reason == "held from the previous chord, where it was a chord tone, and resolves by step down");
    CHECK(parts[1]->resolvesTo && *parts[1]->resolvesTo == 1);
    // C held into G and up to D.
    const Composition up = song({chordC(0), chordG(kBar)}, {{0, kBar + kBeat, 72}, {kBar + kBeat, kBeat, 74}});
    CHECK(classes(up, &parts) == "- suspension -");
    CHECK(parts[1]->reason == "held from the previous chord, where it was a chord tone, and resolves by step up");
    // The chord under the next note judges the resolution, not the one the note was held into: E over C and F, then D over
    // G resolves; then F over G (a tone of the F chord only) does not.
    CHECK(classes(song({chordC(0), chordF(kBar), chordG(2 * kBar)}, {{0, 2 * kBar, 64}, {2 * kBar, kBeat, 62}})) == "- suspension -");
    CHECK(classes(song({chordC(0), chordF(kBar), chordG(2 * kBar)}, {{0, 2 * kBar, 64}, {2 * kBar, kBeat, 65}})) == "- unexplained unexplained");
    return 0;
}

int unexplained() {
    std::vector<std::optional<NonChordPart>> parts;
    CHECK(classes(song({chordC(0)}, quarters({60, 66, 60, 64})), &parts) == "- unexplained - -");  // leap in, leap out
    CHECK(!parts[1]->resolvesTo && !parts[1]->reason.empty());
    // A suspension that leaps away, or whose note was no tone of the chord before.
    CHECK(classes(song({chordC(0), chordG(kBar)}, {{0, kBar + kBeat, 72}, {kBar + kBeat, kBeat, 67}})) == "- unexplained -");
    CHECK(classes(song({chordC(0), chordG(kBar)}, {{0, kBar + kBeat, 65}, {kBar + kBeat, kBeat, 67}})) == "unexplained unexplained -");
    return 0;
}

int bassLines() {
    const std::vector<ChordEvent> chords = {chordC(0), chordF(kBar), chordG(2 * kBar), chordC(3 * kBar)};
    // C D E G | F G A C | G A B D | C D E C
    CHECK(classes(song(chords, quarters({36, 38, 40, 43, 41, 43, 45, 48, 43, 45, 47, 50, 48, 50, 52, 48}))) ==
          "- passing - - - passing - - - passing - - - passing - -");
    // C G | F C | G D | C G in half notes
    std::vector<N> halves;
    for (const int p : {36, 43, 41, 48, 43, 50, 36, 43}) halves.push_back({static_cast<Tick>(halves.size()) * 2 * kBeat, 2 * kBeat, p});
    CHECK(classes(song(chords, halves)) == "- - - - - - - -");
    return 0;
}

int approachedAndLeft() {
    std::vector<std::optional<NonChordPart>> parts;
    CHECK(classes(song({chordC(0)}, quarters({60, 62, 64, 67})), &parts) == "- passing - -");
    CHECK(parts[1]->reason == "approached and left by step in one direction between chord tones");
    // The same D on beat 3 is accented.
    CHECK(classes(song({chordC(0)}, {{0, 2 * kBeat, 60}, {2 * kBeat, kBeat, 62}, {3 * kBeat, kBeat, 64}}), &parts) == "- passing -");
    CHECK(parts[1]->reason == "accented, approached and left by step in one direction between chord tones");
    CHECK(classes(song({chordC(0)}, quarters({64, 65, 64, 60})), &parts) == "- neighbour - -");
    CHECK(parts[1]->reason == "steps away and back to the same chord tone");
    // G, a leap up to D on beat 3, a step down to C.
    CHECK(classes(song({chordC(0)}, {{0, 2 * kBeat, 67}, {2 * kBeat, kBeat, 74}, {3 * kBeat, kBeat, 72}}), &parts) == "- appoggiatura -");
    CHECK(parts[1]->reason == "approached by leap on a strong beat and resolved by step the other way");
    CHECK(parts[1]->resolvesTo && *parts[1]->resolvesTo == 2);
    // Off the strong beats, or left in the direction of the leap, it is none.
    CHECK(classes(song({chordC(0)}, quarters({67, 74, 72, 72}))) == "- unexplained - -");
    CHECK(classes(song({chordC(0)}, {{0, 2 * kBeat, 67}, {2 * kBeat, kBeat, 74}, {3 * kBeat, kBeat, 76}})) == "- unexplained -");
    // Two non-chord tones in a row: D is left to D sharp, which is no chord tone either.
    CHECK(classes(song({chordC(0)}, quarters({60, 62, 63, 64}))) == "- unexplained unexplained -");
    return 0;
}

int edges() {
    CHECK(classes(song({chordC(0)}, {{0, kBeat, 62}})) == "unexplained");                      // alone
    CHECK(classes(song({chordC(0)}, quarters({60, 62}))) == "- unexplained");                 // nothing after it
    CHECK(classes(song({chordC(0)}, {{0, kBar, 60}, {kBar, kBeat, 62}})) == "- ?");           // no chord there
    // Of several notes at once the lowest counts: C and E, then D, then E and C an octave up.
    CHECK(classes(song({chordC(0)}, {{0, kBeat, 64}, {0, kBeat, 60}, {kBeat, kBeat, 62}, {2 * kBeat, kBeat, 72}, {2 * kBeat, kBeat, 64}})) ==
          "- - passing - -");
    // B sounds before the C is suspended, so it doesn't resolve it.
    CHECK(classes(song({chordC(0), chordG(kBar)}, {{0, kBar + kBeat, 72}, {kBar - kBeat, 2 * kBeat, 71}})) == "- unexplained unexplained -");
    // B starts exactly where the chord changes: it does.
    CHECK(classes(song({chordC(0), chordG(kBar)}, {{0, kBar + kBeat, 72}, {kBar, 2 * kBeat, 71}})) == "- suspension -");
    // A note of no length is no neighbour.
    CHECK(classes(song({chordC(0)}, {{0, kBeat, 60}, {kBeat / 2, 0, 66}, {kBeat, kBeat, 62}, {2 * kBeat, kBeat, 64}})) == "- passing -");
    return 0;
}

int rewritten() {
    std::vector<std::optional<NonChordPart>> parts;
    // C written twice under one bar: the D held over the seam is one passing tone in two parts.
    CHECK(classes(song({chordC(0, 2 * kBeat), chordC(2 * kBeat, 2 * kBeat)}, {{0, kBeat, 60}, {kBeat, 2 * kBeat, 62}, {3 * kBeat, kBeat, 64}})) ==
          "- passing passing -");
    // The same under a suspension: both parts resolve to the B.
    CHECK(classes(song({chordC(0), chordG(kBar, kBeat), chordG(kBar + kBeat, 3 * kBeat)}, {{0, kBar + 2 * kBeat, 72}, {kBar + 2 * kBeat, kBeat, 71}}),
                  &parts) == "- suspension suspension -");
    CHECK(parts[2]->resolvesTo && *parts[2]->resolvesTo == 1);
    return 0;
}
}  // namespace

MG_TEST_MAIN(non_chord_class_check) {
    if (suspension() || unexplained() || bassLines() || approachedAndLeft() || edges() || rewritten()) return 1;
    std::printf("non_chord_class_check: OK\n");
    return 0;
}
