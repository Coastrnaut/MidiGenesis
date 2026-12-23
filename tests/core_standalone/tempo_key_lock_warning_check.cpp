// Qt-free lock warning check (MG-2213): links only mg_core. Hand-made songs: a locked "Chorus" (bars 9-16), a region
// lock rl1 on bars 4-6 with a reason, a locked Bass track. Oracle: the expected items and lines written by hand for key,
// tempo and metre changes before, inside and after the locked bars, a change taken back before them, unreadable stored
// locks, an empty locked track, the listing order, and no item for note-only edits.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/core/project.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/orchestration/lock_check.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
constexpr Tick kBar = 1920;

Composition song(bool chorusLocked = true) {
    Composition c;
    c.sections = {{"Verse", "verse", 0, 8, 0.5, 0.5, false}, {"Chorus", "chorus", 8, 8, 0.5, 0.5, chorusLocked},
                  {"Outro", "outro", 16, 4, 0.5, 0.5, false}};
    Track lead; lead.id = c.allocateId(); lead.name = "Lead"; lead.role = TrackRole::Lead;
    for (int b = 0; b < 20; ++b) { Note n; n.id = c.allocateId(); n.start = b * kBar; n.duration = 480; n.pitch = 72; lead.notes.push_back(n); }
    c.tracks = {lead};
    return c;
}

Composition withRegionAndBass(Composition c) {
    Track bass; bass.id = c.allocateId(); bass.name = "Bass"; bass.role = TrackRole::Bass; bass.channel = 1; bass.locked = true;
    for (int b = 10; b < 12; ++b) { Note n; n.id = c.allocateId(); n.start = b * kBar; n.duration = kBar; n.pitch = 36; bass.notes.push_back(n); }
    c.tracks.push_back(bass);
    RegionLock l;
    l.id = "rl1";
    l.start = 3 * kBar;
    l.end = 6 * kBar;
    l.reason = "approved riff";
    if (!setRegionLocks(c, {l}).ok()) std::fprintf(stderr, "setRegionLocks failed\n");
    return c;
}

Composition keyAt(Composition c, int bar0, int tonic) {
    c.keyChanges.push_back(KeyChange{bar0, KeySignature{tonic, "major"}});
    return c;
}

int keys() {
    const Composition base = song();
    auto w = orch::tempoKeyLockWarning(base, keyAt(base, 4, 2));  // key change at bar 5, still in force at bar 9
    CHECK(w.items.size() == 1 && !w.malformed);
    const auto& i = w.items[0];
    CHECK(i.kind == "section" && i.name == "Chorus" && i.firstBar == 9 && i.lastBar == 16 && i.key && !i.tempo && !i.metre && i.fromBar == 9);
    CHECK(w.text == "This change reaches locked material:\n- section \"Chorus\" (bars 9-16): its key would change from bar 9");
    // After the locked bars: nothing.
    CHECK(orch::tempoKeyLockWarning(base, keyAt(base, 16, 2)).empty());
    // Inside: from that bar.
    auto inside = orch::tempoKeyLockWarning(base, keyAt(base, 11, 2));
    CHECK(inside.items.size() == 1 && inside.items[0].fromBar == 12);
    // Taken back before the locked bars: nothing.
    CHECK(orch::tempoKeyLockWarning(base, keyAt(keyAt(base, 4, 2), 6, 0)).empty());
    // Not locked: nothing. Note-only edits: nothing.
    CHECK(orch::tempoKeyLockWarning(song(false), keyAt(song(false), 4, 2)).empty());
    Composition notes = base;
    notes.tracks[0].notes[9].pitch = 74;
    CHECK(orch::tempoKeyLockWarning(base, notes).empty() && orch::tempoKeyLockWarning(base, notes).text.empty());
    std::printf("keys: section listed with key from bar 9; after, taken back, unlocked and note-only give nothing\n");
    return 0;
}

int tempos() {
    const Composition base = withRegionAndBass(song(false));
    Composition faster = base;
    faster.timeMap.setTempo(2 * kBar, 140.0);  // from bar 3
    auto w = orch::tempoKeyLockWarning(base, faster);
    CHECK(w.items.size() == 2);
    CHECK(w.items[0].kind == "region" && w.items[0].name == "rl1" && w.items[0].reason == "approved riff" && w.items[0].firstBar == 4 &&
          w.items[0].lastBar == 6 && w.items[0].tempo && !w.items[0].key && w.items[0].fromBar == 4);
    CHECK(w.items[1].kind == "track" && w.items[1].name == "Bass" && w.items[1].firstBar == 11 && w.items[1].lastBar == 12 && w.items[1].tempo);
    CHECK(w.text.find("- region \"rl1\" (bars 4-6, reason \"approved riff\"): its tempo would change from bar 4") != std::string::npos);
    CHECK(w.text.find("- track \"Bass\" (bars 11-12): its tempo would change from bar 11") != std::string::npos);
    // After the last locked bar: nothing.
    Composition late = base;
    late.timeMap.setTempo(13 * kBar, 90.0);
    CHECK(orch::tempoKeyLockWarning(base, late).empty());
    // Metre inside the region lock counts as metre (the grid moves from bar 5).
    Composition metre = base;
    metre.timeMap.setMeter(4, 3, 4);
    auto m = orch::tempoKeyLockWarning(base, metre);
    CHECK(!m.items.empty() && m.items[0].kind == "region" && m.items[0].metre);
    // Order: sections, then regions, then tracks.
    const Composition all = withRegionAndBass(song(true));
    Composition allFaster = all;
    allFaster.timeMap.setTempo(0, 100.0);
    auto o = orch::tempoKeyLockWarning(all, allFaster);
    CHECK(o.items.size() == 3 && o.items[0].kind == "section" && o.items[1].kind == "region" && o.items[2].kind == "track");
    // An empty locked track is not listed.
    Composition empty = song(false);
    Track pad; pad.id = empty.allocateId(); pad.name = "Pad"; pad.locked = true; empty.tracks.push_back(pad);
    Composition emptyFaster = empty;
    emptyFaster.timeMap.setTempo(0, 100.0);
    CHECK(orch::tempoKeyLockWarning(empty, emptyFaster).empty());
    // Unreadable stored region locks are named.
    Composition bad = song(false);
    bad.metadata[kRegionLocksKey] = "not json";
    Composition badFaster = bad;
    badFaster.timeMap.setTempo(0, 100.0);
    auto b = orch::tempoKeyLockWarning(bad, badFaster);
    CHECK(b.malformed && !b.empty() && b.text.find("stored region locks (unreadable)") != std::string::npos);
    // MG-4077: also for a metre or a key, wherever it is, and for nothing else.
    Composition badMetre = bad;
    badMetre.timeMap.setMeter(3, 3, 4);
    CHECK(orch::tempoKeyLockWarning(bad, badMetre).malformed);
    CHECK(orch::tempoKeyLockWarning(bad, keyAt(bad, 200, 2)).malformed);
    Composition badNote = bad;
    badNote.tracks.front().notes.front().pitch += 1;
    badNote.title = "Other";
    CHECK(toJson(bad).dump() != toJson(badNote).dump() && orch::tempoKeyLockWarning(bad, badNote).empty());
    CHECK(orch::tempoKeyLockWarning(bad, bad).empty());
    std::printf("tempos: region lock and locked track listed with tempo; late change none; metre; order; empty track; unreadable\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN(tempo_key_lock_warning_check) {
    if (keys() || tempos()) return 1;
    std::printf("tempo_key_lock_warning_check: OK\n");
    return 0;
}
