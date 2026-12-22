// The lock rule shared by song folders and classic songs (MG-3931, contracts/lock-rule.md). For every kind of lock, an edit
// that reaches it, one that leaves it alone, a lock-only step and an unlock with an edit in one step get the same answer
// from checkPersonEdit (what a classic song asks) and from the workspace service (what a folder asks). Also: approvals never
// change locks, going back is not asked how bars are heard, mute, solo and group, unreadable region locks, two sections of
// one name. Links only mg_core; the store is in memory.
#include "mg_test_main.h"
#include <cstdio>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/lock_rule.h"
#include "midigenesis/workspace/service.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;

namespace {

constexpr Tick kBar = 1920;  // 4/4, 480 ppq
using Edit = std::function<void(Composition&)>;

// Two sections called Chorus (bars 5-8 and 13-16); Lead and Bass with a note in every bar; a chord in every bar.
Composition song() {
    Composition c;
    const char* labels[] = {"Intro", "Chorus", "Verse", "Chorus"};
    for (int i = 0; i < 4; ++i) c.sections.push_back({labels[i], "custom", i * 4, 4, 0.5, 0.5, false});
    for (int t = 0; t < 2; ++t) {
        Track track;
        track.id = c.allocateId();
        track.name = t == 0 ? "Lead" : "Bass";
        track.role = t == 0 ? TrackRole::Lead : TrackRole::Bass;
        track.channel = t;
        for (int bar = 0; bar < 16; ++bar) track.notes.push_back({c.allocateId(), bar * kBar, kBar / 2, (t == 0 ? 60 : 36) + bar, 90});
        c.tracks.push_back(track);
    }
    for (int bar = 0; bar < 16; ++bar) {
        ChordEvent e;
        e.start = bar * kBar;
        e.duration = kBar;
        e.symbol = "C";
        e.pitchClasses = {0, 4, 7};
        c.chords.push_back(e);
    }
    return c;
}

Edit pitch(std::size_t track, int bar) {
    return [=](Composition& c) { c.tracks[track].notes[static_cast<std::size_t>(bar)].pitch += 1; };
}
Edit both(Edit a, Edit b) {
    return [=](Composition& c) { a(c); b(c); };
}
Composition with(Composition c, const Edit& e) {
    e(c);
    return c;
}
bool has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }
std::string answer(const Status& st) { return st.ok() ? "ok" : st.error().code + " " + st.error().message; }

// The service's answer to the same step, asked the way the studio asks it for a song folder.
std::string folderAnswer(const Composition& before, const Composition& after) {
    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "lock rule").take();
    auto person = ws::DocumentBridge::attach(svc).take();
    if (const auto seeded = person.edit(before, "song"); !seeded.ok()) return "not seeded: " + seeded.error().code;
    const auto r = person.edit(after, "step");
    return r.ok() ? "ok" : r.error().code + " " + r.error().message;
}

struct LockCase {
    const char* name;
    Edit lock, unlock;
    Edit reaches, elsewhere;
    const char* named;  // in the refusal
};

std::vector<LockCase> lockCases() {
    auto region = [](Composition& c) {
        RegionLock l;
        l.id = "rl1";
        l.start = 4 * kBar;
        l.end = 6 * kBar;
        l.reason = "approved riff";
        (void)setRegionLocks(c, {l});
    };
    return {
        {"track", [](Composition& c) { c.tracks[0].locked = true; }, [](Composition& c) { c.tracks[0].locked = false; }, pitch(0, 9), pitch(1, 9), "track:Lead"},
        {"note", [](Composition& c) { c.tracks[0].notes[4].locked = true; }, [](Composition& c) { c.tracks[0].notes[4].locked = false; }, pitch(0, 4), pitch(0, 5), "note:"},
        {"chord", [](Composition& c) { c.chords[4].locked = true; }, [](Composition& c) { c.chords[4].locked = false; },
         [](Composition& c) { c.chords[4].symbol = "Am"; }, [](Composition& c) { c.chords[5].symbol = "Am"; }, "chord:4"},
        // The second Chorus has the same name and is not locked.
        {"section", [](Composition& c) { c.sections[1].locked = true; }, [](Composition& c) { c.sections[1].locked = false; }, pitch(1, 5), pitch(1, 13), "section:Chorus"},
        {"region", region, [](Composition& c) { (void)setRegionLocks(c, {}); }, pitch(1, 5), pitch(1, 6), "region:rl1 (reason: approved riff)"},
    };
}

int everyLock() {
    for (const auto& k : lockCases()) {
        std::fprintf(stderr, "lock kind: %s\n", k.name);
        const Composition plain = song(), locked = with(plain, k.lock);
        const auto same = [](const Composition& before, const Composition& after, std::string& out) {
            out = answer(ws::checkPersonEdit(before, after));
            const std::string folder = folderAnswer(before, after);
            if (out == folder) return true;
            std::fprintf(stderr, "classic: %s\nfolder:  %s\n", out.c_str(), folder.c_str());
            return false;
        };
        std::string a;
        CHECK(same(locked, with(locked, k.reaches), a));
        CHECK(has(a, "ws.service.locked ") && has(a, k.named));
        CHECK(same(plain, with(plain, k.reaches), a) && a == "ok");  // it is the lock that refuses
        CHECK(same(locked, with(locked, k.elsewhere), a) && a == "ok");
        CHECK(same(plain, locked, a) && a == "ok");
        CHECK(same(locked, with(locked, k.unlock), a) && a == "ok");
        CHECK(same(locked, with(locked, both(k.unlock, k.reaches)), a));
        CHECK(has(a, "ws.service.lock_change_content ") && has(a, "unlock first"));
        // A new lock and an edit of music that was not locked: one step (clarification 2).
        CHECK(same(plain, with(plain, both(k.reaches, k.lock)), a) && a == "ok");
        // An approval may not set or clear a lock, and may not change what is locked.
        const auto unlocks = ws::checkPersonApproval(locked, with(locked, k.unlock)), sets = ws::checkPersonApproval(plain, locked);
        CHECK(!unlocks.ok() && unlocks.error().code == "ws.service.locked" && !sets.ok() && sets.error().code == "ws.service.locked");
        CHECK(has(answer(ws::checkPersonApproval(locked, with(locked, k.reaches))), k.named));
        CHECK(ws::checkPersonApproval(locked, with(locked, k.elsewhere)).ok());
    }
    return 0;
}

// Locked bars are heard as before; going back is not asked.
int heard() {
    for (const std::size_t kind : {std::size_t{3}, std::size_t{4}}) {  // section, region
        const Composition locked = with(song(), lockCases()[kind].lock);
        const std::vector<Edit> edits = {
            [](Composition& c) { c.timeMap.setTempo(2 * kBar, 90); },
            [](Composition& c) { c.keyChanges.push_back({2, {7, "major"}}); },
            [](Composition& c) { c.tracks[0].controls.push_back({2 * kBar, ControlType::ControlChange, 7, 40}); },
        };
        for (const auto& e : edits) {
            const Composition after = with(locked, e);
            const auto st = ws::checkPersonEdit(locked, after);
            CHECK(!st.ok() && st.error().code == "ws.service.locked");
            CHECK(answer(st) == folderAnswer(locked, after));
            CHECK(ws::checkLockRule(locked, after, ws::lockDelta(locked, after), ws::LockStep::GoingBack).ok());
        }
    }
    return 0;
}

int listeningAids() {
    using ws::ListeningAids;
    const Composition locked = with(song(), lockCases()[0].lock);
    const std::vector<Edit> aids = {[](Composition& c) { c.tracks[0].muted = true; }, [](Composition& c) { c.tracks[0].solo = true; },
                                    [](Composition& c) { c.tracks[0].group = "Band"; }};
    for (const auto& e : aids) {
        CHECK(ws::checkPersonEdit(locked, with(locked, e), ListeningAids::Allowed).ok());
        CHECK(has(answer(ws::checkPersonEdit(locked, with(locked, e))), "track:Lead"));
        CHECK(has(answer(ws::checkPersonApproval(locked, with(locked, e))), "track:Lead"));
        // Not a way around the lock: the same step may change nothing else of the track.
        const std::vector<Edit> music = {pitch(0, 3), [](Composition& c) { c.tracks[0].program = 5; }, [](Composition& c) { c.tracks[0].name = "Solo"; },
                                         [](Composition& c) { c.tracks[0].channel = 5; },
                                         [](Composition& c) { c.tracks[0].controls.push_back({0, ControlType::ControlChange, 10, 1}); }};
        for (const auto& m : music) {
            const auto st = ws::checkPersonEdit(locked, with(locked, both(e, m)), ListeningAids::Allowed);
            CHECK(!st.ok() && has(st.error().message, "track:Lead"));
        }
    }
    return 0;
}

// The stored region locks cannot be read: no edit is allowed, going back is.
int unreadableRegionLocks() {
    Composition damaged = song();
    damaged.metadata[kRegionLocksKey] = "not json";
    Composition cleared = damaged;
    cleared.metadata.erase(kRegionLocksKey);
    const auto st = ws::checkPersonEdit(damaged, with(damaged, pitch(1, 1)));
    CHECK(answer(st) == folderAnswer(damaged, with(damaged, pitch(1, 1))));
    CHECK(answer(ws::checkPersonEdit(damaged, cleared)) == folderAnswer(damaged, cleared));
    CHECK(ws::checkLockRule(damaged, song(), ws::lockDelta(damaged, song()), ws::LockStep::GoingBack).ok());
    return 0;
}

}  // namespace

int main() {
    if (everyLock() || heard() || listeningAids() || unreadableRegionLocks()) return 1;
    std::printf("lock_rule_check: OK\n");
    return 0;
}
