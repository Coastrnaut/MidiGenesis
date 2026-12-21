// MG-1565 (CAP-0198 AC-1, Qt-free part): a located voice-leading finding resolves to exactly its two notes. A planted
// two-voice passage with parallel fifths (G4/C4 -> A4/D4) is checked by the real MG-742 checker; the finding at the
// second chord maps to the two notes there, not the bar and not one note. Also: a note sounding through the tick, ties
// (lowest pitch, then id), the row wording and the three refusals.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/pianoroll/finding_pair.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::roll;

Composition fifths() {
    Composition c;
    c.title = "Fifths";
    Track s, b;
    s.id = c.allocateId();
    s.name = "Soprano";
    b.id = c.allocateId();
    b.name = "Bass";
    const int sp[] = {64, 67, 69, 67};
    const int bp[] = {60, 60, 62, 55};
    for (int i = 0; i < 4; ++i) {
        s.notes.push_back({c.allocateId(), i * 480, 480, sp[i], 90});
        b.notes.push_back({c.allocateId(), i * 480, 480, bp[i], 90});
    }
    c.tracks = {s, b};
    return c;
}

int checkRealFinding() {
    const Composition c = fifths();
    auto passage = theory::voicedPassageFromComposition(c, {0, 1});
    CHECK(passage.ok());
    theory::VoiceCheckOptions o;
    o.rules = {"vl.parallel_fifths"};
    auto report = theory::checkVoiceLeading(passage.value(), o);
    CHECK(report.ok());
    const theory::Finding* f = nullptr;
    for (const auto& x : report.value().findings)
        if (x.ruleId == "vl.parallel_fifths") f = &x;
    CHECK(f != nullptr);
    auto pair = findingNotePair(c, *f);
    CHECK(pair.ok());
    CHECK(pair.value().size() == 2);
    CHECK(pair.value()[0].trackId == c.tracks[0].id);
    CHECK(pair.value()[1].trackId == c.tracks[1].id);
    // The pair is the two notes at the finding's tick (the G-C to A-D move ends at tick 960 or starts at 480).
    const Note* a = nullptr;
    const Note* b = nullptr;
    for (const auto& n : c.tracks[0].notes) if (n.id == pair.value()[0].noteId) a = &n;
    for (const auto& n : c.tracks[1].notes) if (n.id == pair.value()[1].noteId) b = &n;
    CHECK(a && b);
    CHECK(a->start == f->tick && b->start == f->tick);
    CHECK((a->pitch - b->pitch) == 7);  // a fifth: one of the two parallel fifths
    const std::string row = describeFinding(*f);
    CHECK(row.find("vl.parallel_fifths") == 0);
    CHECK(row.find(", bar 1 beat ") != std::string::npos);
    CHECK(row.find(" and ") != std::string::npos);
    return 0;
}

int checkRules() {
    Composition c = fifths();
    theory::Finding f;
    f.ruleId = "vl.parallel_fifths";
    f.tracks = {0, 1};
    f.voices = {"Soprano", "Bass"};
    f.bar = 1;
    f.beat = 2.5;
    f.tick = 720;  // both voices sound through it (notes at 480..960)
    auto p = findingNotePair(c, f);
    CHECK(p.ok());
    CHECK(p.value()[0].noteId == c.tracks[0].notes[1].id && p.value()[1].noteId == c.tracks[1].notes[1].id);
    // A note starting at the tick wins over one sounding through it; ties by lowest pitch, then id.
    c.tracks[0].notes.push_back({c.allocateId(), 720, 120, 80, 90});
    c.tracks[0].notes.push_back({c.allocateId(), 720, 120, 70, 90});
    p = findingNotePair(c, f);
    CHECK(p.ok() && p.value()[0].noteId == c.tracks[0].notes.back().id);
    CHECK(describeFinding(f) == "vl.parallel_fifths, bar 1 beat 2.5: Soprano and Bass");
    // Refusals.
    theory::Finding one = f;
    one.tracks = {0};
    CHECK(findingNotePair(c, one).error().code == "pianoroll.finding_not_pair");
    one.tracks = {1, 1};
    CHECK(findingNotePair(c, one).error().code == "pianoroll.finding_not_pair");
    theory::Finding gone = f;
    gone.tracks = {0, 5};
    CHECK(findingNotePair(c, gone).error().code == "pianoroll.finding_track_missing");
    theory::Finding late = f;
    late.tick = 99999;
    late.bar = 53;
    late.beat = 1;
    auto r = findingNotePair(c, late);
    CHECK(!r.ok() && r.error().code == "pianoroll.finding_note_missing");
    CHECK(r.error().message.find("bar 53 beat 1") != std::string::npos);
    return 0;
}

}  // namespace

MG_TEST_MAIN(pianoroll_finding_pair_check) {
    if (int r = checkRealFinding(); r != 0) return r;
    if (int r = checkRules(); r != 0) return r;
    std::printf("pianoroll_finding_pair_check: OK\n");
    return 0;
}
