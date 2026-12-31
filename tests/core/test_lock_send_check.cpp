// MG-4740 (core.lock_send_check): which locks are in the way of an AI request, asked before it is paid for. Each kind of lock in and
// outside what the request may change, single notes, time and edit locks, unreadable region locks and the text that the person
// reads. notStricterThanTheRule: whenever the commit rule lets one of many made-up answers through, the request may go out.
// manyNotes: 10,000 notes with every section locked, under 1 s.
#include "mg_test_main.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <functional>
#include <random>
#include <string>
#include <vector>

#include "midigenesis/arrange/region_locks.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/core/score.h"
#include "midigenesis/workspace/lock_rule.h"
#include "midigenesis/workspace/lock_send_check.h"

#define CHECK(x) do { if (!(x)) { std::printf("lock_send_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;

// Two sections of four bars; Lead and Bass play one note in each beat.
Composition song(int notesInABar = 4) {
    Composition c;
    c.title = "Locks";
    c.sections = {{"A", "verse", 0, 4, 0.5, 0.5, false}, {"B", "chorus", 4, 4, 0.7, 0.6, false}};
    const Tick bar = c.timeMap.barToTick(1);
    for (const char* name : {"Lead", "Bass"}) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        for (int i = 0; i < 8 * notesInABar; ++i) {
            Note n;
            n.id = c.allocateId();
            n.start = i * bar / notesInABar;
            n.duration = std::max<Tick>(1, bar / notesInABar / 2);
            n.pitch = 50 + i % 7;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    }
    return c;
}

RegionLock region(const Composition& c, int firstBar, int lastBar, std::uint8_t kinds = kRegionNotes, const std::string& aspect = "all") {
    RegionLock l;
    l.id = "rl1";
    l.start = c.timeMap.barToTick(firstBar - 1);
    l.end = c.timeMap.barToTick(lastBar);
    l.kinds = kinds;
    l.reason = "my private words";
    l.aspect = aspect;
    return l;
}

ws::SendReach bars(const Composition& c, int firstBar, int lastBar, std::vector<std::size_t> tracks) {
    ws::SendReach r;
    for (const std::size_t i : tracks) r.tracks.push_back(c.tracks[i].id);
    r.begin = c.timeMap.barToTick(firstBar - 1);
    r.end = c.timeMap.barToTick(lastBar);
    r.add = r.remove = r.pitch = r.velocity = r.length = r.timing = true;
    return r;
}

bool has(const std::string& text, const char* part) { return text.find(part) != std::string::npos; }

// A chord that lasts for the whole song, and only that chord is locked.
void lockedChord(Composition& c) {
    ChordEvent chord;
    chord.start = 0;
    chord.duration = c.endTick();
    chord.symbol = "Am";
    chord.root = 9;
    chord.pitchClasses = {9, 0, 4};
    chord.locked = true;
    c.chords = {chord};
}

int wholeSong() {
    ws::SendReach whole;
    whole.wholeSong = true;
    CHECK(ws::lockInTheWayOfSend(song(), whole).empty());
    CHECK(ws::lockInTheWayOfSend(Composition{}, whole).empty());
    struct Case {
        const char* named;
        std::function<void(Composition&)> lock;
    };
    for (const Case& k : {Case{"track 'Lead'", [](Composition& c) { c.tracks[0].locked = true; }},
                          Case{"section 'B' (bars 5-8)", [](Composition& c) { c.sections[1].locked = true; }},
                          Case{"region rl1", [](Composition& c) { (void)setRegionLocks(c, {region(c, 2, 3)}); }},
                          Case{"track 'Bass'", [](Composition& c) { c.tracks[1].notes[5].locked = true; }},
                          Case{"chord", [](Composition& c) { lockedChord(c); }}}) {
        Composition c = song();
        k.lock(c);
        const std::string why = ws::lockInTheWayOfSend(c, whole);
        std::printf("%s\n", why.c_str());
        CHECK(has(why, k.named) && has(why, "Unlock it and ask again") && !has(why, "my private words"));
    }
    return 0;
}

int partOfTheSong() {
    Composition c = song();
    CHECK(ws::lockInTheWayOfSend(c, bars(c, 1, 8, {0, 1})).empty());
    c.tracks[0].locked = true;
    std::string why = ws::lockInTheWayOfSend(c, bars(c, 1, 2, {0}));
    std::printf("%s\n", why.c_str());
    CHECK(has(why, "track 'Lead'") && has(why, "or choose other tracks or bars"));
    CHECK(ws::lockInTheWayOfSend(c, bars(c, 1, 2, {1})).empty());     // another track
    CHECK(ws::lockInTheWayOfSend(c, bars(c, 1, 2, {0, 1})).empty());  // one of the two may change

    c = song();
    c.sections[1].locked = true;
    c.sections[1].label = "Final";
    why = ws::lockInTheWayOfSend(c, bars(c, 5, 8, {0, 1}));
    CHECK(has(why, "section 'Final' (bars 5-8)"));
    CHECK(has(ws::lockInTheWayOfSend(c, bars(c, 6, 6, {1})), "'Final'"));
    CHECK(ws::lockInTheWayOfSend(c, bars(c, 1, 4, {0})).empty());
    CHECK(ws::lockInTheWayOfSend(c, bars(c, 4, 8, {0})).empty());  // bar 4 may change
    // only the locks that are in the way are named
    c.tracks[1].locked = true;
    why = ws::lockInTheWayOfSend(c, bars(c, 5, 8, {0}));
    CHECK(has(why, "'Final'") && !has(why, "Bass"));

    c = song();
    CHECK(setRegionLocks(c, {region(c, 5, 6)}).ok());
    why = ws::lockInTheWayOfSend(c, bars(c, 5, 6, {0}));
    CHECK(has(why, "region rl1") && !has(why, "my private words"));
    CHECK(ws::lockInTheWayOfSend(c, bars(c, 5, 7, {0})).empty());
    ws::SendReach controllers = bars(c, 5, 6, {0});
    controllers.controllers = true;  // the lock holds the notes only
    CHECK(ws::lockInTheWayOfSend(c, controllers).empty());
    CHECK(setRegionLocks(c, {region(c, 5, 6, kRegionNotes | kRegionControls)}).ok());
    CHECK(!ws::lockInTheWayOfSend(c, controllers).empty());
    return 0;
}

int notesAndAspects() {
    Composition c = song();
    c.tracks[0].notes[4].locked = true;
    ws::SendReach chosen = bars(c, 2, 2, {0});
    chosen.add = false;
    chosen.notes = {c.tracks[0].notes[4].id};
    CHECK(has(ws::lockInTheWayOfSend(c, chosen), "'Lead'"));
    chosen.notes.push_back(c.tracks[0].notes[5].id);
    CHECK(ws::lockInTheWayOfSend(c, chosen).empty());

    ws::SendReach pitch;  // a change of pitch in the whole song
    pitch.tracks = {c.tracks[0].id, c.tracks[1].id};
    pitch.end = c.endTick();
    pitch.pitch = true;
    ws::SendReach timing = pitch;
    timing.pitch = false;
    timing.timing = true;
    c = song();
    CHECK(setRegionLocks(c, {region(c, 1, 8, kRegionNotes, "time")}).ok());
    CHECK(ws::lockInTheWayOfSend(c, pitch).empty() && !ws::lockInTheWayOfSend(c, timing).empty());
    CHECK(setRegionLocks(c, {region(c, 1, 8, kRegionNotes, "edit")}).ok());
    CHECK(!ws::lockInTheWayOfSend(c, pitch).empty() && ws::lockInTheWayOfSend(c, timing).empty());

    ws::SendReach nothing = pitch;  // for example a change of the sound only: the commit judges it
    nothing.pitch = false;
    CHECK(ws::lockInTheWayOfSend(c, nothing).empty());

    Composition chord = song();
    lockedChord(chord);
    CHECK(ws::lockInTheWayOfSend(chord, bars(chord, 1, 8, {0})).empty());  // the notes under a locked chord may change

    c.metadata[kRegionLocksKey] = "not a list of locks";
    CHECK(has(ws::lockInTheWayOfSend(c, pitch), "cannot be read"));
    return 0;
}

// MG-5098: region locks that cannot be read are not unlocked but removed. A locked track beside them does not change the words.
// Planted faults: 5098-new-song-says-unlock, 5098-part-says-unlock, 5098-one-way-out-lost.
int unreadableRegionLocks() {
    const std::string words = "the region locks of this song cannot be read, so nobody can tell what is protected. Remove them in the Region locks panel, or go back to a "
                              "version whose locks can be read, then ask again";
    Composition c = song();
    ws::SendReach whole;
    whole.wholeSong = true;
    const ws::SendReach part = bars(c, 1, 4, {0});
    for (const bool trackToo : {false, true}) {
        c.metadata[kRegionLocksKey] = "{";
        c.tracks[0].locked = trackToo;
        CHECK(ws::lockInTheWayOfSend(c, whole) == words);
        CHECK(ws::lockInTheWayOfSend(c, part) == words);
        CHECK(arrange::removeRegionLock(c, "malformed").ok());  // what the Region locks panel calls
        CHECK(ws::lockInTheWayOfSend(c, whole).empty() == !trackToo && ws::lockInTheWayOfSend(c, part).empty() == !trackToo);
        CHECK(!trackToo || has(ws::lockInTheWayOfSend(c, part), "track 'Lead'"));
    }
    return 0;
}

// Made-up answers inside the reach. One that the commit rule takes means that the request had to go out.
int notStricterThanTheRule() {
    std::mt19937 rng(4740);
    const auto pick = [&](int n) { return static_cast<int>(rng() % static_cast<unsigned>(n)); };
    int stopped = 0, taken = 0;
    for (int round = 0; round < 300; ++round) {
        Composition c = song(1 + pick(4));
        const Tick bar = c.timeMap.barToTick(1);
        for (Track& t : c.tracks) {
            t.locked = pick(3) == 0;
            for (Note& n : t.notes) {
                n.locked = pick(6) == 0;
                if (pick(4) == 0) n.duration = 1 + pick(static_cast<int>(2 * bar));
            }
        }
        for (Section& s : c.sections) s.locked = pick(3) == 0;
        if (pick(2)) {
            const int first = 1 + pick(8);
            RegionLock l = region(c, first, first + pick(9 - first), kRegionNotes, pick(3) == 0 ? "time" : pick(2) ? "edit" : "all");
            l.start += pick(3) * bar / 8;
            if (pick(2)) l.tracks = {c.tracks[static_cast<std::size_t>(pick(2))].id};
            CHECK(setRegionLocks(c, {l}).ok());
        }
        const int from = 1 + pick(8);
        ws::SendReach reach = bars(c, from, from + pick(9 - from), pick(2) ? std::vector<std::size_t>{0, 1} : std::vector<std::size_t>{static_cast<std::size_t>(pick(2))});
        reach.add = pick(2), reach.remove = pick(2), reach.pitch = pick(2), reach.velocity = pick(2), reach.length = pick(2), reach.timing = pick(2);
        if (ws::lockInTheWayOfSend(c, reach).empty()) continue;
        ++stopped;
        for (int i = 0; i < 200; ++i) {
            Composition after = c;
            Track& t = *std::find_if(after.tracks.begin(), after.tracks.end(), [&](const Track& x) { return x.id == reach.tracks[static_cast<std::size_t>(i) % reach.tracks.size()]; });
            const Tick span = reach.end - reach.begin;
            const int what = pick(6);
            if (what == 0 && reach.add) {
                Note n;
                n.id = after.allocateId();
                n.start = reach.begin + static_cast<Tick>(rng() % static_cast<unsigned>(span));
                n.duration = 1 + pick(static_cast<int>(bar));
                t.notes.push_back(n);
            } else {
                std::vector<std::size_t> in;
                for (std::size_t k = 0; k < t.notes.size(); ++k)
                    if (t.notes[k].start >= reach.begin && t.notes[k].start < reach.end) in.push_back(k);
                if (in.empty()) continue;
                const std::size_t k = in[rng() % in.size()];
                Note& n = t.notes[k];
                const Note was = n;
                if (what == 1 && reach.remove) t.notes.erase(t.notes.begin() + static_cast<std::ptrdiff_t>(k));
                else if (what == 2 && reach.pitch) n.pitch += 1 + pick(12);
                else if (what == 3 && reach.velocity) n.velocity -= 1 + pick(30);
                else if (what == 4 && reach.length) n.duration = 1 + pick(static_cast<int>(bar));
                else if (what == 5 && reach.timing) n.start = reach.begin + static_cast<Tick>(rng() % static_cast<unsigned>(span));
                else continue;
                if ((what == 4 && n.duration == was.duration) || (what == 5 && n.start == was.start)) continue;  // nothing changed
            }
            if (toJson(after).dump() == toJson(c).dump()) continue;
            ++taken;
            if (ws::checkLockRule(c, after, ws::lockDelta(c, after), ws::LockStep::Edit).ok()) {
                std::printf("round %d: the rule takes an answer (kind %d), but the request was stopped: %s\n", round, what,
                            ws::lockInTheWayOfSend(c, reach).c_str());
                return 1;
            }
        }
    }
    std::printf("%d requests stopped, %d answers tried on them\n", stopped, taken);
    CHECK(stopped > 20 && taken > 1000);
    return 0;
}

int manyNotes() {
    Composition c = song(625);  // 8 bars x 625 x 2 tracks
    for (Section& s : c.sections) s.locked = true;
    ws::SendReach reach = bars(c, 1, 8, {0, 1});
    reach.controllers = true;
    const auto t0 = std::chrono::steady_clock::now();
    CHECK(!ws::lockInTheWayOfSend(c, reach).empty());
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
    std::printf("%zu notes: %lld ms\n", c.tracks[0].notes.size() * 2, static_cast<long long>(ms));
    CHECK(ms < 1000);

    // The most region locks that a song may have, side by side over all of it, so that no two notes lie alike.
    c = song(625);
    const Tick end = c.timeMap.barToTick(8);
    std::vector<RegionLock> locks;
    for (std::size_t i = 0; i < kMaxRegionLocks; ++i) {
        RegionLock l = region(c, 1, 8, kRegionNotes | kRegionControls);
        l.id = "rl" + std::to_string(i + 1);
        l.start = end * static_cast<Tick>(i) / static_cast<Tick>(kMaxRegionLocks);
        l.end = end * static_cast<Tick>(i + 1) / static_cast<Tick>(kMaxRegionLocks);
        locks.push_back(l);
    }
    CHECK(setRegionLocks(c, locks).ok());
    const auto t1 = std::chrono::steady_clock::now();
    CHECK(!ws::lockInTheWayOfSend(c, reach).empty());
    const auto many = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t1).count();
    std::printf("%zu region locks: %lld ms\n", locks.size(), static_cast<long long>(many));
    CHECK(many < 1000);
    return 0;
}
}  // namespace

MG_TEST_MAIN(lock_send_check) {
    for (const auto test : {wholeSong, partOfTheSong, notesAndAspects, unreadableRegionLocks, notStricterThanTheRule, manyNotes})
        if (const int rc = test()) return rc;
    std::printf("lock_send_check: OK\n");
    return 0;
}
