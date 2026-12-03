// Qt-free harmony lane check (MG-439): links only mg_core and runs in every preset incl. core-only.
// Lane positions/keys against hand-computed bar/beat values on a 4/4 -> 3/4 fixture with a key change; every edit
// kind previews exactly what it commits, undo is exact, notes/tracks/sections/tempo stay byte-identical; locks; invalid
// inputs; new overlaps refused; stale references (delete, move, re-symbol, unrelated change) and stale previews refused.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/arrange/harmony_lane.h"
#include "midigenesis/core/project.h"
#include "midigenesis/timeline/hierarchy.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::arrange;

namespace {

std::string dump(const Composition& c) { return toJson(c).dump(); }

// Everything except chords and key changes (and the song key) must stay byte-identical.
std::string nonHarmony(Composition c) {
    c.chords.clear();
    c.keyChanges.clear();
    c.key = KeySignature{};
    return dump(c);
}

ChordEvent chord(Tick start, Tick dur, const char* sym) {
    ChordEvent e;
    e.start = start;
    e.duration = dur;
    e.symbol = sym;
    e.roman = "x";
    return e;
}

Composition fixture() {
    Composition c;
    c.timeMap.setMeter(4, 3, 4);  // bars 0..3 in 4/4 (1920 ticks), bar 4.. in 3/4 (1440 ticks)
    c.key = {0, "major"};
    c.keyChanges.push_back({6, {7, "major"}});
    c.chords.push_back(chord(0, 1920, "C"));
    c.chords.push_back(chord(1920, 960, "Am7"));
    c.chords.push_back(chord(1920 + 960, 960, "F"));
    c.chords.push_back(chord(4 * 1920 + 2 * 480, 960, "Dm"));
    c.chords.push_back(chord(4 * 1920 + 2 * 1440, 1440, "G7"));
    Track t;
    t.id = c.allocateId();
    t.name = "piano";
    for (int i = 0; i < 12; ++i) t.notes.push_back({c.allocateId(), Tick(i) * 960, 480, 60 + i, 80});
    c.tracks.push_back(t);
    Section s;
    s.label = "A";
    s.bars = 8;
    c.sections.push_back(s);
    return c;
}

int roundTrip(const Composition& c, const HarmonyEdit& e, Composition* out, HarmonyPreview* pvOut = nullptr) {
    auto pv = previewHarmonyEdit(c, e);
    if (!pv) std::fprintf(stderr, "preview error %s: %s\n", pv.error().code.c_str(), pv.error().message.c_str());
    CHECK(pv.ok());
    Composition work = c;
    UndoHistory h;
    h.push(work, "start");
    CHECK(commitHarmonyEdit(work, e, pv->baseFingerprint).ok());
    CHECK(dump(work) == dump(pv->result));
    CHECK(nonHarmony(work) == nonHarmony(c));
    h.push(work, pv->label);
    CHECK(dump(*h.undo()) == dump(c));
    *out = work;
    if (pvOut) *pvOut = pv.value();
    return 0;
}

int refused(const Composition& c, const HarmonyEdit& e, const char* code) {
    auto pv = previewHarmonyEdit(c, e);
    CHECK(!pv.ok());
    if (pv.error().code != code) std::fprintf(stderr, "got %s: %s\n", pv.error().code.c_str(), pv.error().message.c_str());
    CHECK(pv.error().code == code);
    Composition work = c;
    auto st = commitHarmonyEdit(work, e, tl::songFingerprint(c));
    CHECK(!st.ok() && st.error().code == code && dump(work) == dump(c));
    return 0;
}

HarmonyEdit onChord(const Composition& c, HarmonyEditKind k, std::size_t index) {
    HarmonyEdit e;
    e.kind = k;
    e.ref = chordRef(c, index).value();
    return e;
}

int checkLane() {
    const Composition c = fixture();
    const HarmonyLane lane = buildHarmonyLane(c);
    CHECK(lane.fingerprint == tl::songFingerprint(c));
    CHECK(lane.chords.size() == 5);
    const int bars[] = {0, 1, 1, 4, 6}, beats[] = {0, 0, 2, 2, 0}, lens[] = {4, 2, 2, 2, 3};
    const char* keys[] = {"C major", "C major", "C major", "C major", "G major"};
    for (std::size_t i = 0; i < 5; ++i) {
        CHECK(lane.chords[i].index == i);
        CHECK(lane.chords[i].pos.bar == bars[i] && lane.chords[i].pos.beat == beats[i] && lane.chords[i].pos.tick == 0);
        CHECK(lane.chords[i].lengthBeats == lens[i]);
        CHECK(lane.chords[i].keyName == keys[i]);
        CHECK(!lane.chords[i].overlaps && !lane.chords[i].zeroLength);
    }
    CHECK(lane.chords[3].description.find("bar 5 beat 3, Dm") == 0);  // 1-based display
    CHECK(lane.keys.size() == 2 && lane.keys[0].initial && lane.keys[0].name == "C major" && lane.keys[1].bar == 6 && lane.keys[1].name == "G major");
    CHECK(keyAtBar(c, 5).tonic == 0 && keyAtBar(c, 6).tonic == 7 && keyAtBar(c, 20).tonic == 7);
    CHECK(lane.text().find("bar 7 beat 1, G7") != std::string::npos);

    // Overlap and zero-length flags; time order with an out-of-order chord list.
    Composition o = c;
    o.chords.push_back(chord(0, 960, "Em"));
    o.chords.push_back(chord(3 * 1920, 0, "B"));
    const HarmonyLane ol = buildHarmonyLane(o);
    CHECK(ol.chords.size() == 7 && ol.chords[0].index == 0 && ol.chords[1].index == 5 && ol.chords[0].overlaps && ol.chords[1].overlaps);
    bool zero = false;
    for (const auto& it : ol.chords) zero = zero || (it.index == 6 && it.zeroLength);
    CHECK(zero);
    CHECK(buildHarmonyLane(Composition{}).text().find("No chords") != std::string::npos);
    // Slash chord: the bass is shown when it differs from the root.
    Composition sl = c;
    sl.chords[0].root = 0;
    sl.chords[0].bass = 4;
    CHECK(buildHarmonyLane(sl).chords[0].description.find(", bass E") != std::string::npos);
    CHECK(buildHarmonyLane(c).chords[0].description.find("bass") == std::string::npos);
    return 0;
}

int checkEdits() {
    const Composition c = fixture();
    Composition out;
    HarmonyPreview pv;

    // Symbol (MG-111 rules: Roman numeral cleared, region returned).
    HarmonyEdit e = onChord(c, HarmonyEditKind::SetSymbol, 1);
    e.symbol = "Am9";
    CHECK(roundTrip(c, e, &out, &pv) == 0);
    CHECK(out.chords[1].symbol == "Am9" && out.chords[1].roman.empty() && out.chords[1].start == c.chords[1].start);
    CHECK(pv.region.startBar == 1 && pv.region.endBar == 2);
    e.symbol = "Am7";
    CHECK(refused(c, e, "harmony.no_change") == 0);
    e.symbol = "Q#zz";
    CHECK(refused(c, e, "harmony.bad_symbol") == 0);

    // Span: Dm to bar 6 (index 5) beat 1, 2 beats -> start 4*1920 + 1440, region union [4, 6).
    e = onChord(c, HarmonyEditKind::SetSpan, 3);
    e.bar = 5, e.beat = 0, e.lengthBeats = 2;
    CHECK(roundTrip(c, e, &out, &pv) == 0);
    CHECK(out.chords[3].start == 4 * 1920 + 1440 && out.chords[3].duration == 960 && out.chords[3].symbol == "Dm" && out.chords[3].roman == "x");
    CHECK(pv.region.startBar == 4 && pv.region.endBar == 6);
    e.bar = 5, e.beat = 3;
    CHECK(refused(c, e, "harmony.bad_position") == 0);  // 3/4 has beats 0..2
    e.bar = -1, e.beat = 0;
    CHECK(refused(c, e, "harmony.bad_position") == 0);
    e.bar = 5, e.lengthBeats = 0;
    CHECK(refused(c, e, "harmony.bad_length") == 0);
    // A new overlap is refused: F onto beat 0 of bar 1 overlaps Am7.
    e = onChord(c, HarmonyEditKind::SetSpan, 2);
    e.bar = 1, e.beat = 0, e.lengthBeats = 2;
    CHECK(refused(c, e, "harmony.overlap") == 0);

    // Add and delete.
    e = HarmonyEdit{};
    e.kind = HarmonyEditKind::AddChord;
    e.symbol = "E7";
    e.bar = 3, e.beat = 0, e.lengthBeats = 4;
    CHECK(roundTrip(c, e, &out, &pv) == 0);
    CHECK(out.chords.size() == 6 && buildHarmonyLane(out).chords[3].symbol == "E7" && pv.region.startBar == 3 && pv.region.endBar == 4);
    e.bar = 0, e.lengthBeats = 1;
    CHECK(refused(c, e, "harmony.overlap") == 0);
    e.bar = 3, e.symbol = "zz9";
    CHECK(refused(c, e, "harmony.bad_symbol") == 0);
    e = onChord(c, HarmonyEditKind::DeleteChord, 0);
    CHECK(roundTrip(c, e, &out) == 0);
    CHECK(out.chords.size() == 4 && out.chords[0].symbol == "Am7");

    // Locks.
    e = onChord(c, HarmonyEditKind::SetLock, 1);
    e.locked = true;
    CHECK(roundTrip(c, e, &out, &pv) == 0);
    CHECK(out.chords[1].locked && pv.region.startBar == pv.region.endBar);
    const Composition locked = out;
    HarmonyEdit le = onChord(locked, HarmonyEditKind::SetSymbol, 1);
    le.symbol = "A7";
    CHECK(refused(locked, le, "harmony.locked") == 0);
    le = onChord(locked, HarmonyEditKind::SetSpan, 1);
    le.bar = 1, le.beat = 0, le.lengthBeats = 1;
    CHECK(refused(locked, le, "harmony.locked") == 0);
    CHECK(refused(locked, onChord(locked, HarmonyEditKind::DeleteChord, 1), "harmony.locked") == 0);
    le = onChord(locked, HarmonyEditKind::SetLock, 1);
    le.locked = true;
    CHECK(refused(locked, le, "harmony.no_change") == 0);
    le.locked = false;
    CHECK(roundTrip(locked, le, &out) == 0);
    CHECK(!out.chords[1].locked && out.chords[1].symbol == "Am7");

    // Key changes: add, replace, song key at bar 0, remove, invalid.
    e = HarmonyEdit{};
    e.kind = HarmonyEditKind::SetKeyChange;
    e.bar = 2;
    e.key = {2, "minor"};
    CHECK(roundTrip(c, e, &out) == 0);
    CHECK(out.keyChanges.size() == 2 && out.keyChanges[0].bar == 2 && keyName(out.keyChanges[0].key) == "D minor");
    CHECK(out.chords == c.chords);  // key edits never change chords
    e.bar = 6;
    e.key = {4, "minor"};
    CHECK(roundTrip(c, e, &out) == 0);
    CHECK(out.keyChanges.size() == 1 && keyName(out.keyChanges[0].key) == "E minor");
    e.key = {7, "major"};
    CHECK(refused(c, e, "harmony.no_change") == 0);
    e.bar = 0;
    e.key = {9, "minor"};
    CHECK(roundTrip(c, e, &out) == 0);
    CHECK(keyName(out.key) == "A minor" && out.keyChanges == c.keyChanges);
    e.key = {12, "major"};
    CHECK(refused(c, e, "harmony.bad_key") == 0);
    e.key = {1, "no such scale"};
    CHECK(refused(c, e, "harmony.bad_key") == 0);
    e = HarmonyEdit{};
    e.kind = HarmonyEditKind::RemoveKeyChange;
    e.bar = 6;
    CHECK(roundTrip(c, e, &out) == 0);
    CHECK(out.keyChanges.empty());
    e.bar = 3;
    CHECK(refused(c, e, "harmony.no_key_change") == 0);
    return 0;
}

int checkStale() {
    const Composition c = fixture();
    HarmonyEdit e = onChord(c, HarmonyEditKind::SetSymbol, 2);
    e.symbol = "Fmaj7";
    // Another edit deletes chord 1: chord 2 is now at index 1 and the old reference is stale.
    Composition afterDelete;
    CHECK(roundTrip(c, onChord(c, HarmonyEditKind::DeleteChord, 1), &afterDelete) == 0);
    CHECK(refused(afterDelete, e, "harmony.stale_reference") == 0);
    // Even with a matching fingerprint, an identity mismatch is stale (forged index).
    HarmonyEdit forged = e;
    forged.ref.fingerprint = tl::songFingerprint(afterDelete);
    CHECK(refused(afterDelete, forged, "harmony.stale_reference") == 0);
    // Moved and re-symbolled chords.
    Composition moved = c;
    moved.chords[2].start += 480;
    CHECK(refused(moved, e, "harmony.stale_reference") == 0);
    Composition resym = c;
    resym.chords[2].symbol = "Fm";
    CHECK(refused(resym, e, "harmony.stale_reference") == 0);
    // Unrelated change to the song.
    Composition other = c;
    other.tracks[0].notes[0].velocity = 3;
    CHECK(refused(other, e, "harmony.stale_reference") == 0);
    // A fresh reference on the changed song works.
    HarmonyEdit fresh = onChord(afterDelete, HarmonyEditKind::SetSymbol, 1);
    fresh.symbol = "Fmaj7";
    Composition out;
    CHECK(roundTrip(afterDelete, fresh, &out) == 0);
    CHECK(out.chords[1].symbol == "Fmaj7");
    CHECK(!chordRef(c, 9).ok() && chordRef(c, 9).error().code == "harmony.no_chord");

    // Stale preview at commit (no chord reference involved).
    HarmonyEdit add;
    add.kind = HarmonyEditKind::AddChord;
    add.symbol = "E7";
    add.bar = 3, add.beat = 0, add.lengthBeats = 4;
    auto pv = previewHarmonyEdit(c, add);
    CHECK(pv.ok());
    Composition changed = c;
    changed.title = "renamed";
    const std::string before = dump(changed);
    auto st = commitHarmonyEdit(changed, add, pv->baseFingerprint);
    CHECK(!st.ok() && st.error().code == "harmony.stale_preview" && dump(changed) == before);
    return 0;
}

}  // namespace

MG_TEST_MAIN(harmony_lane_check) {
    CHECK(checkLane() == 0);
    CHECK(checkEdits() == 0);
    CHECK(checkStale() == 0);
    std::printf("harmony_lane_check: OK\n");
    return 0;
}
