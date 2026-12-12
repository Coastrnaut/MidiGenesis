// MG-745 (R6-030) core.r6_semantic_merge: a staged merge reports the musical clashes the merged candidate has and the
// target version does not have (spec US1). Pure mergeEnvelopes fixtures built here, 4/4 at 480 PPQ:
//   (a) bass moved above the lead for one bar -> register_collision naming both parts;
//   (b) a new harmony part a fifth below the melody -> parallel_fifths from the second chord's tick;
//   (c) the same part an octave below -> parallel_octaves;
//   (d) chords replaced under an unchanged lead (chord-tone share 1.0 -> 0.25) -> chord_fit_drop with both shares;
//   (e) clean merge (a new melody note and a drum part) -> no finding;
//   (f) fifths already in the target plus an unrelated incoming change -> no finding;
//   (g) a target without a chord map -> no chord_fit_drop;
// plus sort order, key format and byte-identical JSON on a second run. Offline, Qt-free.
#include "mg_test_main.h"

#include <cstdio>
#include <cstdlib>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/workspace/merge_conflicts.h"
#include "midigenesis/workspace/selective_merge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;
using mg::Composition;
using mg::StableId;
using mg::Tick;

constexpr Tick Q = 480;
constexpr Tick BAR = 4 * Q;

mg::Track& addTrack(Composition& c, const std::string& name, int channel) {
    mg::Track t;
    t.id = c.allocateId();
    t.name = name;
    t.channel = channel;
    c.tracks.push_back(t);
    return c.tracks.back();
}

void addNote(Composition& c, std::size_t track, Tick start, Tick dur, int pitch) {
    mg::Note n;
    n.id = c.allocateId();
    n.start = start;
    n.duration = dur;
    n.pitch = pitch;
    c.tracks[track].notes.push_back(n);
}

mg::ChordEvent chord(Tick start, const std::string& sym, int root, std::vector<int> pcs) {
    mg::ChordEvent ch;
    ch.start = start;
    ch.duration = BAR;
    ch.symbol = sym;
    ch.root = root;
    ch.pitchClasses = std::move(pcs);
    return ch;
}

void cChords(Composition& c) {
    for (int b = 0; b < 4; ++b) c.chords.push_back(chord(b * BAR, "C", 0, {0, 4, 7}));
}

RevisionEnvelope env(const Composition& c) { return envelopeFromScore(c).take(); }

StagedMerge merge(const Composition& base, const Composition& current, const Composition& incoming, MergeScope scope = {}) {
    const RevisionEnvelope b = env(base);
    auto s = mergeEnvelopes(&b, env(current), env(incoming), scope);
    if (!s.ok()) {
        std::fprintf(stderr, "merge failed: %s\n", s.error().message.c_str());
        std::exit(1);
    }
    return std::move(s).take();
}

std::set<std::string> kinds(const std::vector<SemanticFinding>& v) {
    std::set<std::string> k;
    for (const auto& f : v) k.insert(f.kind);
    return k;
}

bool sorted(const std::vector<SemanticFinding>& v) {
    for (std::size_t i = 1; i < v.size(); ++i) {
        const auto& a = v[i - 1];
        const auto& b = v[i];
        if (a.tick > b.tick) return false;
        if (a.tick == b.tick && a.kind > b.kind) return false;
        if (a.tick == b.tick && a.kind == b.kind && a.key > b.key) return false;
    }
    return true;
}

// Lead (8 quarters, pitch 74) and bass (8 quarters, pitch 48), two bars, C chords.
Composition leadAndBass() {
    Composition c;
    c.title = "Semantic";
    addTrack(c, "Lead", 0);
    addTrack(c, "Bass", 1);
    for (int i = 0; i < 8; ++i) {
        addNote(c, 0, i * Q, Q, 74);
        addNote(c, 1, i * Q, Q, 48);
    }
    cChords(c);
    return c;
}

// Melody only: C D E F quarters in bar 1.
Composition melody() {
    Composition c;
    c.title = "Semantic";
    addTrack(c, "Lead", 0);
    const int ps[] = {72, 74, 76, 77};
    for (int i = 0; i < 4; ++i) addNote(c, 0, i * Q, Q, ps[i]);
    cChords(c);
    return c;
}

Composition withHarmony(Composition c, int below) {
    addTrack(c, "Harmony", 2);
    const int ps[] = {72, 74, 76, 77};
    for (int i = 0; i < 4; ++i) addNote(c, c.tracks.size() - 1, i * Q, Q, ps[i] - below);
    return c;
}

int caseCollision() {
    const Composition base = leadAndBass();
    Composition inc = base;
    for (int i = 4; i < 8; ++i) inc.tracks[1].notes[static_cast<std::size_t>(i)].pitch = 84;  // bass above the lead in bar 2
    const auto f = semanticFindings(merge(base, base, inc));
    CHECK(!f.empty());
    CHECK(kinds(f) == std::set<std::string>{"register_collision"});
    const StableId lead = base.tracks[0].id, bass = base.tracks[1].id;
    for (const auto& x : f) {
        CHECK(x.rule == "metric.voice.crossing");
        CHECK(x.bar == 2);
        CHECK((x.tracks == std::vector<StableId>{std::min(lead, bass), std::max(lead, bass)}));
        CHECK(x.trackNames.size() == 2);
        CHECK(x.key == "semantic:register_collision:" + std::to_string(x.tick) + ":" + std::to_string(std::min(lead, bass)) + "+" +
                           std::to_string(std::max(lead, bass)));
    }
    CHECK(f.front().tick == BAR && f.front().beat == 1.0);
    CHECK(sorted(f));
    return 0;
}

int caseParallel(int below, const std::string& kind, const std::string& rule) {
    const Composition base = melody();
    const Composition inc = withHarmony(base, below);
    const StagedMerge s = merge(base, base, inc);
    CHECK(s.clean());
    const auto f = semanticFindings(s);
    CHECK(f.size() == 3);
    CHECK(kinds(f) == std::set<std::string>{kind});
    CHECK(f.front().tick == Q);  // the second chord of the passage
    for (const auto& x : f) {
        CHECK(x.rule == rule);
        CHECK(x.tracks.size() == 2);
        CHECK(x.evidence.isObject());
    }
    CHECK(sorted(f));
    return 0;
}

int caseChordFit() {
    Composition base;
    base.title = "Semantic";
    addTrack(base, "Lead", 0);
    const int ps[] = {72, 76, 79, 72};
    for (int b = 0; b < 4; ++b) addNote(base, 0, b * BAR, BAR, ps[b]);
    cChords(base);
    Composition inc = base;
    inc.chords[1] = chord(BAR, "Dm", 2, {2, 5, 9});
    inc.chords[2] = chord(2 * BAR, "Dm", 2, {2, 5, 9});
    inc.chords[3] = chord(3 * BAR, "Bb", 10, {10, 2, 5});
    MergeScope scope;
    scope.chords = true;
    const auto f = semanticFindings(merge(base, base, inc, scope));
    CHECK(f.size() == 1);
    const auto& x = f.front();
    CHECK(x.kind == "chord_fit_drop" && x.rule == "analysis.chord_fit");
    CHECK(x.tick == 0 && x.bar == 1);
    CHECK(x.tracks == std::vector<StableId>{base.tracks[0].id});
    CHECK(x.trackNames == std::vector<std::string>{"Lead"});
    CHECK(x.evidence["before"].asDouble() == 1.0);
    CHECK(x.evidence["after"].asDouble() == 0.25);
    CHECK(x.evidence["threshold"].asDouble() == kChordFitDropThreshold);
    CHECK(x.key == "semantic:chord_fit_drop:0:" + std::to_string(base.tracks[0].id));

    // (g) no chord map in the target: no chord-fit finding.
    Composition bare = base;
    bare.chords.clear();
    Composition bareInc = bare;
    bareInc.chords = inc.chords;
    CHECK(semanticFindings(merge(bare, bare, bareInc, scope)).empty());
    return 0;
}

int caseClean() {
    const Composition base = melody();
    Composition inc = base;
    addNote(inc, 0, 2 * BAR, Q, 79);  // a new melody note in bar 3
    auto& drums = addTrack(inc, "Drums", mg::kPercussionChannel);
    (void)drums;
    for (int i = 0; i < 4; ++i) addNote(inc, inc.tracks.size() - 1, i * Q, Q / 2, 90);  // high drum notes over the melody
    const StagedMerge s = merge(base, base, inc);
    CHECK(s.clean());
    CHECK(semanticFindings(s).empty());
    return 0;
}

int casePreExisting() {
    const Composition base = withHarmony(melody(), 7);  // fifths already in the target
    Composition inc = base;
    addNote(inc, 0, 3 * BAR, Q, 72);  // unrelated change in bar 4
    const auto f = semanticFindings(merge(base, base, inc));
    CHECK(f.empty());
    return 0;
}

int caseDeterminism() {
    const Composition base = leadAndBass();
    Composition inc = withHarmony(base, 7);
    for (int i = 4; i < 8; ++i) inc.tracks[1].notes[static_cast<std::size_t>(i)].pitch = 84;
    const StagedMerge s = merge(base, base, inc);
    std::string a, b;
    for (const auto& f : semanticFindings(s)) a += semanticFindingJson(f).dump() + "\n";
    for (const auto& f : semanticFindings(s)) b += semanticFindingJson(f).dump() + "\n";
    CHECK(!a.empty() && a == b);
    CHECK(sorted(semanticFindings(s)));
    for (const char* field : {"\"kind\"", "\"rule\"", "\"key\"", "\"tick\"", "\"bar\"", "\"beat\"", "\"tracks\"", "\"track_names\"", "\"evidence\""})
        CHECK(a.find(field) != std::string::npos);
    return 0;
}

}  // namespace

MG_TEST_MAIN(r6_semantic_merge_check) {
    int planted = 0;
    if (caseCollision()) return 1;
    ++planted;
    if (caseParallel(7, "parallel_fifths", "metric.voice.parallel_fifths")) return 1;
    ++planted;
    if (caseParallel(12, "parallel_octaves", "metric.voice.parallel_octaves_unisons")) return 1;
    ++planted;
    if (caseChordFit()) return 1;
    ++planted;
    if (caseClean() || casePreExisting() || caseDeterminism()) return 1;
    std::printf("r6_semantic_merge_check: OK (%d of 4 planted clash kinds flagged; clean and pre-existing merges 0 findings)\n", planted);
    return 0;
}
