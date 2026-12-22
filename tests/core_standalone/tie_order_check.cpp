// MG-3466: the seven sorts that had real ties state their order. Each mode plants 40 items that tie in the old sort key
// (more than the 16 or 32 items that today's compilers sort by insertion, where an unstable sort may reorder them) and
// compares the product's result with the stated order, written out here independently. The same program runs in the
// Windows, Linux and macOS CI jobs, which is the cross-platform proof.
//   tie_order_check motif|originality|suite|lab|semantic|sections|chords
// Prints "tie_order_check: OK <mode>". Qt-free, offline.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/album_motif_map.h"
#include "midigenesis/analysis/originality_screen.h"
#include "midigenesis/analysis/transform_suite.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/evolution/lab_commands.h"
#include "midigenesis/generators/semantic_diversity.h"
#include "midigenesis/mgl/decompiler.h"

using mg::Json;
using mg::Note;
using mg::Tick;

namespace {

constexpr int kTied = 40;
int g_failures = 0;
#define EXPECT(cond, what)                                                                         \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            ++g_failures;                                                                          \
            std::fprintf(stderr, "FAIL %s (%s:%d)\n", std::string(what).c_str(), __FILE__, __LINE__); \
        }                                                                                          \
    } while (0)

Note note(Tick start, Tick duration, int pitch, int velocity = 90) {
    Note n;
    n.start = start;
    n.duration = duration;
    n.pitch = pitch;
    n.velocity = velocity;
    return n;
}

// A fixed shuffle of 0..n-1 (multiplier coprime with 40), so the planted order is neither sorted nor reversed.
std::vector<int> shuffled(int n) {
    std::vector<int> v;
    for (int i = 0; i < n; ++i) v.push_back((i * 17 + 5) % n);
    return v;
}

// Reversed motif: 40 notes that all end at tick 4000 start together when reversed; they keep the prime order.
void modeMotif() {
    std::vector<Note> motif;
    const auto order = shuffled(kTied);
    for (int k = 0; k < kTied; ++k) motif.push_back(note(k * 10, 4000 - k * 10, 40 + order[k]));
    const auto out = mg::analysis::albumMotifRetrograde(motif);
    EXPECT(out.size() == motif.size(), "one note out per note in");
    for (std::size_t i = 0; i < out.size() && i < motif.size(); ++i) {
        EXPECT(out[i].start == 0, "every reversed note starts at the motif's start");
        EXPECT(out[i].pitch == motif[i].pitch, "reversed note " + std::to_string(i) + " keeps the prime order");
    }
}

// Originality rows: 40 lines of one source and one track, the same melody 4 bars apart, so every row has the same
// overlap, source, reference track and song track; they are ordered by reference line, seen in the reference passage.
void modeOriginality() {
    const int pitches[] = {60, 62, 64, 65, 67, 69, 71, 72, 71, 69, 67, 65, 64, 62, 60, 67};
    const Tick q = 480, shift = 4 * 4 * 480;
    std::vector<Note> melody;
    for (int i = 0; i < 16; ++i) melody.push_back(note(i * q, q, pitches[i]));
    mg::analysis::ScreenSource src;
    src.label = "planted";
    src.provenance = "original";
    for (int k = 0; k < kTied; ++k) {
        mg::analysis::ScreenLine line;
        line.track = "Lead";
        for (auto n : melody) {
            n.start += k * shift;
            line.melody.push_back(n);
        }
        src.lines.push_back(std::move(line));
    }
    mg::Composition cand;
    mg::Track t;
    t.name = "Lead";
    t.notes = melody;
    cand.tracks.push_back(t);
    auto rep = mg::analysis::originalityScreenJson(cand, {src});
    EXPECT(rep.ok(), "the screen runs: " + (rep.ok() ? std::string() : rep.error().message));
    if (!rep.ok()) return;
    const auto& matches = rep.value()["matches"].asArray();
    EXPECT(matches.size() == static_cast<std::size_t>(kTied), "one row per line: " + std::to_string(matches.size()));
    for (std::size_t i = 0; i < matches.size(); ++i) {
        const Json& m = matches[i];
        EXPECT(m["passage"]["located"].asBool(), "row " + std::to_string(i) + " has a passage");
        EXPECT(m["passage"]["reference"]["start_tick"].asInt() == static_cast<std::int64_t>(i) * shift,
               "row " + std::to_string(i) + " is reference line " + std::to_string(i) + ", got start " +
                   std::to_string(m["passage"]["reference"]["start_tick"].asInt()));
    }
}

// Suite notes: 40 notes of one onset and pitch, in two input orders, give one sequence by duration then velocity.
void modeSuite() {
    Json a = Json::array(), b = Json::array();
    const auto order = shuffled(kTied);
    for (int k = 0; k < kTied; ++k) {
        for (const int idx : {order[k], kTied - 1 - k}) {
            Json n = Json::object();
            n["start"] = static_cast<std::int64_t>(1000);
            n["pitch"] = static_cast<std::int64_t>(64);
            n["duration"] = static_cast<std::int64_t>(100 + (idx % 8) * 10);
            n["velocity"] = static_cast<std::int64_t>(60 + idx);
            (idx == order[k] ? a : b).push(std::move(n));
        }
    }
    const auto x = mg::analysis::suiteNotesInOrder(a, 1000), y = mg::analysis::suiteNotesInOrder(b, 1000);
    EXPECT(x.size() == static_cast<std::size_t>(kTied) && y.size() == x.size(), "40 notes each");
    for (std::size_t i = 0; i < x.size() && i < y.size(); ++i) {
        EXPECT(x[i].off == 0 && x[i].pitch == 64, "relative onset and pitch");
        EXPECT(x[i].dur == y[i].dur && x[i].vel == y[i].vel, "both input orders give one sequence at " + std::to_string(i));
        if (i > 0)
            EXPECT(x[i - 1].dur < x[i].dur || (x[i - 1].dur == x[i].dur && x[i - 1].vel < x[i].vel),
                   "ordered by duration then velocity at " + std::to_string(i));
    }
}

// Lab top voice: 40 notes of one onset and pitch; the first in the input is kept.
void modeLab() {
    std::vector<Note> in;
    for (int k = 0; k < kTied; ++k) in.push_back(note(0, 10 + k, 72, 50 + k));
    in.push_back(note(0, 480, 60));    // lower: not the top voice
    in.push_back(note(480, 480, 67));  // the next onset
    std::vector<Note> rotated(in.begin() + 7, in.begin() + kTied);
    rotated.insert(rotated.end(), in.begin(), in.begin() + 7);
    rotated.insert(rotated.end(), in.begin() + kTied, in.end());
    for (const auto* list : {&in, &rotated}) {
        const auto out = mg::labcmd::labTopVoice(*list);
        EXPECT(out.size() == 2, "one note per onset");
        if (out.size() == 2) {
            EXPECT(out[0].pitch == 72 && out[0].duration == list->front().duration && out[0].velocity == list->front().velocity,
                   "the first input note of the onset is kept (duration " + std::to_string(out[0].duration) + ")");
            EXPECT(out[1].pitch == 67, "the next onset");
        }
    }
}

// Semantic descriptor: 40 notes of one onset and pitch; the last in the input gives velocity and duration.
void modeSemantic() {
    mg::gen::Context ctx;
    const Tick six = 120;
    std::vector<Note> in;
    for (int k = 0; k < kTied; ++k) in.push_back(note(0, six * (1 + k % 12), 64, 40 + k));
    std::vector<Note> rest = {note(8 * 480, 480, 67), note(9 * 480, 480, 69), note(10 * 480, 240, 71)};
    in.insert(in.end(), rest.begin(), rest.end());
    std::vector<Note> lastOnly = {in[kTied - 1]};
    lastOnly.insert(lastOnly.end(), rest.begin(), rest.end());
    std::vector<Note> firstOnly = {in[0]};
    firstOnly.insert(firstOnly.end(), rest.begin(), rest.end());
    const auto got = mg::gen::semanticDescriptor(in, ctx);
    EXPECT(got.shingles == mg::gen::semanticDescriptor(lastOnly, ctx).shingles, "the last input note of the onset gives velocity and duration");
    EXPECT(mg::gen::semanticDescriptor(firstOnly, ctx).shingles != got.shingles, "the planted first and last notes are told apart");
}

// Round-trip sections: 40 sections of one start bar, in a shuffled order, ordered by bars (every field).
void modeSections() {
    mg::Composition c;
    const auto order = shuffled(kTied);
    for (int k = 0; k < kTied; ++k) {
        mg::Section s;
        s.type = "verse";
        s.startBar = 4;
        s.bars = 1 + order[k];
        s.energy = 0.25;
        c.sections.push_back(s);
    }
    const auto p = mg::mgl::roundtripProjection(c);
    EXPECT(p.sections.size() == static_cast<std::size_t>(kTied), "40 sections");
    for (std::size_t i = 0; i < p.sections.size(); ++i)
        EXPECT(p.sections[i].startBar == 4 && p.sections[i].bars == static_cast<int>(i) + 1, "section " + std::to_string(i) + " by bars");
    std::reverse(c.sections.begin(), c.sections.end());
    EXPECT(mg::mgl::roundtripProjection(c).sections == p.sections, "another stored order gives the same projection");
}

// Round-trip chords: 40 chord pieces of one start inside one bar, ordered by duration (every field).
void modeChords() {
    mg::Composition c;
    const auto order = shuffled(kTied);
    for (int k = 0; k < kTied; ++k) {
        mg::ChordEvent ch;
        ch.start = 0;
        ch.duration = 10 + order[k];
        ch.symbol = "C";
        ch.root = 0;
        ch.pitchClasses = {0, 4, 7};
        c.chords.push_back(ch);
    }
    const auto p = mg::mgl::roundtripProjection(c);
    EXPECT(p.chords.size() == static_cast<std::size_t>(kTied), "40 chord pieces: " + std::to_string(p.chords.size()));
    for (std::size_t i = 0; i < p.chords.size(); ++i)
        EXPECT(p.chords[i].start == 0 && p.chords[i].duration == static_cast<Tick>(10 + i), "chord piece " + std::to_string(i) + " by duration");
    std::reverse(c.chords.begin(), c.chords.end());
    EXPECT(mg::mgl::roundtripProjection(c).chords == p.chords, "another stored order gives the same projection");
}

}  // namespace

MG_TEST_MAIN_ARGS(tie_order_check, int argc, char** argv) {
    if (argc != 2) {
        std::fprintf(stderr, "usage: tie_order_check motif|originality|suite|lab|semantic|sections|chords\n");
        return 2;
    }
    const std::string mode = argv[1];
    if (mode == "motif") modeMotif();
    else if (mode == "originality") modeOriginality();
    else if (mode == "suite") modeSuite();
    else if (mode == "lab") modeLab();
    else if (mode == "semantic") modeSemantic();
    else if (mode == "sections") modeSections();
    else if (mode == "chords") modeChords();
    else {
        std::fprintf(stderr, "unknown mode\n");
        return 2;
    }
    if (g_failures) return 1;
    std::printf("tie_order_check: OK %s\n", mode.c_str());
    return 0;
}
