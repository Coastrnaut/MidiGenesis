// Qt-free MG-1072 aligned audition check (refactor group F20-AC03, plus the aligned preview-crash case of refactor group F20-AC04), mg_core only.
// A recording transport stub (note on/off and all-notes-off per channel, no device) plays 2..8 variants from the
// selected bar through each variant's own tempo map: every variant starts at the bar's first beat, a switch lands on the
// same bar and beat and releases what the source was sounding, stop and cancel leave zero sounding notes and a cleared
// preview, and a preview that dies mid-play is cleaned the same way. Refusal codes: ab.align.count, ab.align.bar,
// ab.align.index. Nothing is rated and nothing is played on a device.
#include "mg_test_main.h"
#include <cmath>
#include <cstdio>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/export/ab_audition.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/service.h"

#define AL_CHECK(x) do { if (!(x)) return std::string("check failed: ") + #x + " (line " + std::to_string(__LINE__) + ")"; } while (0)

using namespace mg;
using namespace mg::exporter;

namespace {

constexpr Tick kBar = 1920;

// 8 bars, one quarter note per beat on two channels; `bpm` and an optional meter change per variant.
Composition variant(double bpm, int firstPitch, int bars = 8) {
    Composition c;
    c.title = "aligned";
    c.timeMap.setTempo(0, bpm);
    for (int ch = 0; ch < 2; ++ch) {
        Track t;
        t.id = c.allocateId();
        t.name = ch == 0 ? "Bass" : "Keys";
        t.channel = ch;
        for (int i = 0; i < bars * 4; ++i) {
            Note n;
            n.id = c.allocateId();
            n.start = Tick(i) * 480;
            n.duration = ch == 0 ? 480 : 960;  // keys overlap the next beat
            n.pitch = firstPitch + ch * 12 + i % 5;
            n.velocity = 80;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    }
    return c;
}

// The recording transport stub: what was sent, and what is sounding now.
struct Transport {
    std::multiset<std::pair<int, int>> on;  // (channel, pitch)
    std::vector<std::string> log;
    int current = 0;
    double seconds = 0.0;
    bool cleared = true;
    // Plays `c` from `fromSeconds` to `toSeconds`: note-ons of notes starting in [from, to] at or after `origin`, note-offs
    // of notes ending in (from, to].
    void play(const Composition& c, Tick origin, double fromSeconds, double toSeconds) {
        cleared = false;
        const Tick a = c.timeMap.secondsToTick(fromSeconds), b = c.timeMap.secondsToTick(toSeconds);
        for (const auto& t : c.tracks)
            for (const auto& n : t.notes) {
                if (n.start >= origin && n.start >= a && n.start <= b && n.end() > b) {
                    on.insert({t.channel, n.pitch});
                    log.push_back("on " + std::to_string(t.channel) + ":" + std::to_string(n.pitch));
                }
                if (n.start >= origin && n.start >= a && n.end() <= b) {
                    log.push_back("on+off " + std::to_string(t.channel) + ":" + std::to_string(n.pitch));
                }
                if (n.start >= origin && n.start < a && n.end() > a && n.end() <= b) {
                    auto it = on.find({t.channel, n.pitch});
                    if (it != on.end()) on.erase(it);
                    log.push_back("off " + std::to_string(t.channel) + ":" + std::to_string(n.pitch));
                }
            }
        seconds = toSeconds;
    }
    void release(const std::vector<NoteRelease>& r) {
        for (const auto& x : r) {
            auto it = on.find({x.channel, x.pitch});
            while (it != on.end()) {
                on.erase(it);
                it = on.find({x.channel, x.pitch});
            }
            log.push_back("off " + std::to_string(x.channel) + ":" + std::to_string(x.pitch));
        }
    }
    void allNotesOff(const std::vector<int>& channels) {
        for (int ch : channels) {
            for (auto it = on.begin(); it != on.end();) it = it->first == ch ? on.erase(it) : std::next(it);
            log.push_back("all-notes-off " + std::to_string(ch));
        }
    }
};

std::string originsAndRefusals() {
    const Composition v1 = variant(120, 40), v2 = variant(90, 43), v3 = variant(150, 45);
    std::vector<const Composition*> vs = {&v1, &v2, &v3};
    auto plan = planAlignedAudition(vs, 5);
    AL_CHECK(plan.ok());
    AL_CHECK(plan->bar == 5 && plan->originTick.size() == 3);
    for (std::size_t i = 0; i < vs.size(); ++i) {
        AL_CHECK(plan->originTick[i] == 4 * kBar);
        const auto pos = vs[i]->timeMap.positionAtSeconds(plan->originSeconds[i]);
        AL_CHECK(pos.bar == 4 && pos.beat == 0);
    }
    AL_CHECK(std::fabs(plan->originSeconds[0] - 8.0) < 1e-6 && std::fabs(plan->originSeconds[1] - 32.0 / 3.0) < 1e-4);
    auto one = planAlignedAudition({&v1}, 1);
    AL_CHECK(!one.ok() && one.error().code == "ab.align.count");
    std::vector<const Composition*> nine(9, &v1);
    AL_CHECK(planAlignedAudition(nine, 1).error().code == "ab.align.count");
    AL_CHECK(planAlignedAudition({&v1, nullptr}, 1).error().code == "ab.align.count");
    AL_CHECK(planAlignedAudition(vs, 0).error().code == "ab.align.bar");
    const Composition shortOne = variant(120, 40, 2);
    AL_CHECK(planAlignedAudition({&v1, &shortOne}, 5).error().code == "ab.align.bar");
    AL_CHECK(planAlignedSwitch(plan.value(), vs, 0, 3, 5.0, true).error().code == "ab.align.index");
    AL_CHECK(planAlignedSwitch(plan.value(), {&v1, &v2}, 0, 1, 5.0, true).error().code == "ab.align.index");
    AL_CHECK(planAlignedStop(plan.value(), vs, -1, 5.0).error().code == "ab.align.index");
    std::vector<const Composition*> eight(8, &v1);
    AL_CHECK(planAlignedAudition(eight, 1).ok());
    std::printf("audition_align_check: R8F20-AC03 every variant starts at bar 5 beat 1; refusals ab.align.count/bar/index\n");
    return {};
}

std::string playSwitchStop() {
    const Composition v1 = variant(120, 40), v2 = variant(90, 43);
    std::vector<const Composition*> vs = {&v1, &v2};
    auto plan = planAlignedAudition(vs, 5).take();
    Transport tr;
    // Play variant 1 from its origin to bar 4 beat 2 (+ an eighth), so the keys note of beat 1 is still sounding.
    const double pos1 = v1.timeMap.tickToSeconds(5 * kBar + 480 + 240);
    tr.play(v1, plan.originTick[0], plan.originSeconds[0], pos1);
    AL_CHECK(!tr.on.empty());
    AL_CHECK(tr.log.size() >= 4);  // bars 5..6 played from the origin
    for (const auto& line : tr.log) AL_CHECK(line.rfind("on", 0) == 0);  // only notes from the origin on: no off of an earlier note
    // Switch to variant 2: same bar and beat, the sounding notes of variant 1 released.
    auto sw = planAlignedSwitch(plan, vs, 0, 1, pos1, true);
    AL_CHECK(sw.ok());
    const auto from = v1.timeMap.positionAtSeconds(pos1), to = v2.timeMap.positionAtSeconds(sw->toSeconds);
    AL_CHECK(from.bar == to.bar && from.beat == to.beat && to.bar == 5 && to.beat == 1);
    AL_CHECK(sw->resume && sw->text == "Switched to variant 2 at bar 6 beat 2 (playing)");
    AL_CHECK(!sw->release.empty());
    for (std::size_t i = 1; i < sw->release.size(); ++i)
        AL_CHECK(std::make_pair(sw->release[i - 1].channel, sw->release[i - 1].pitch) < std::make_pair(sw->release[i].channel, sw->release[i].pitch));
    tr.release(sw->release);
    AL_CHECK(tr.on.empty());  // 0 stuck notes after the switch
    // Switch back mid-note: variant 2 plays a quarter, its sounding notes are released, variant 1 resumes at the same beat.
    {
        const double posB = sw->toSeconds + 0.2;
        Transport t2;
        t2.play(v2, plan.originTick[1], sw->toSeconds, posB);
        auto backSw = planAlignedSwitch(plan, vs, 1, 0, posB, true);
        AL_CHECK(backSw.ok());
        const auto p2 = v2.timeMap.positionAtSeconds(posB), p1 = v1.timeMap.positionAtSeconds(backSw->toSeconds);
        AL_CHECK(p1.bar == p2.bar && p1.beat == p2.beat);
        t2.release(backSw->release);
        AL_CHECK(t2.on.empty());
    }
    // Switching to the same variant releases nothing and keeps the position.
    auto same = planAlignedSwitch(plan, vs, 1, 1, sw->toSeconds, false);
    AL_CHECK(same.ok() && same->release.empty() && std::fabs(same->toSeconds - sw->toSeconds) < 1e-9 && !same->resume);
    // A switch at a position before the target's origin lands on the origin.
    auto early = planAlignedSwitch(plan, vs, 0, 1, 0.5, true);
    AL_CHECK(early.ok() && std::fabs(early->toSeconds - plan.originSeconds[1]) < 1e-9 && early->release.empty());
    // Keep playing variant 2 one beat, then stop.
    const double pos2 = sw->toSeconds + 0.5;
    tr.play(v2, plan.originTick[1], sw->toSeconds, pos2);
    AL_CHECK(!tr.on.empty());
    auto stop = planAlignedStop(plan, vs, 1, pos2);
    AL_CHECK(stop.ok());
    AL_CHECK(stop->allNotesOff == std::vector<int>({0, 1}) && stop->cleared && std::fabs(stop->resetSeconds - plan.originSeconds[1]) < 1e-9);
    tr.release(stop->release);
    AL_CHECK(tr.on.empty());
    tr.allNotesOff(stop->allNotesOff);
    tr.cleared = stop->cleared;
    AL_CHECK(tr.on.empty() && tr.cleared);
    // Cancel while playing variant 1 again: same plan, same result.
    tr.play(v1, plan.originTick[0], plan.originSeconds[0], pos1);
    auto cancel = planAlignedStop(plan, vs, 0, pos1);
    tr.release(cancel->release);
    tr.allNotesOff(cancel->allNotesOff);
    AL_CHECK(tr.on.empty() && cancel->cleared);
    std::printf("audition_align_check: R8F20-AC03 switch at bar 6 beat 2 in both variants (and back) (90 and 120 bpm), 0 stuck notes after switch, stop and cancel\n");
    return {};
}

std::string previewCrash() {
    const Composition v1 = variant(120, 40), v2 = variant(100, 47);
    std::vector<const Composition*> vs = {&v1, &v2};
    auto plan = planAlignedAudition(vs, 2).take();
    Transport tr;
    const double pos = v2.timeMap.tickToSeconds(kBar + 480 + 100);
    tr.play(v2, plan.originTick[1], plan.originSeconds[1], pos);
    AL_CHECK(!tr.on.empty());
    // The preview dies here (no further note-offs from it); the host cleans up with the stop plan.
    auto stop = planAlignedStop(plan, vs, 1, pos);
    AL_CHECK(stop.ok());
    tr.release(stop->release);
    tr.allNotesOff(stop->allNotesOff);
    tr.cleared = stop->cleared;
    AL_CHECK(tr.on.empty() && tr.cleared);
    // Over a workspace: the plan is built from the accepted version, the preview dies, the service is dropped and reopened
    // over the same store: head and accepted canonical event hash unchanged (planning never writes).
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    std::string head, key;
    {
        auto song = ws::WorkspaceService::create(store, "aligned", ids);
        AL_CHECK(song.ok());
        auto person = ws::DocumentBridge::attach(song.value());
        AL_CHECK(person.ok() && person.value().edit(v1, "seed").ok());
        auto snap = song.value().snapshot("main").value();
        head = snap.revision.id.str();
        key = orch::distinctKey(snap.envelope.score);
        const Composition accepted = snap.envelope.score;
        auto wplan = planAlignedAudition({&accepted, &v2}, 5);
        AL_CHECK(wplan.ok());
        AL_CHECK(planAlignedSwitch(wplan.value(), {&accepted, &v2}, 0, 1, wplan.value().originSeconds[0] + 0.3, true).ok());
    }  // preview and service gone
    auto reopened = ws::WorkspaceService::open(store, ids);
    AL_CHECK(reopened.ok());
    AL_CHECK(reopened.value().snapshot("main").value().revision.id.str() == head);
    AL_CHECK(orch::distinctKey(reopened.value().snapshot("main").value().envelope.score) == key);
    std::printf("audition_align_check: R8F20-AC04 aligned preview crash: 0 stuck notes, preview cleared, workspace unchanged after reopen\n");
    return {};
}

}  // namespace

MG_TEST_MAIN(audition_align_check) {
    struct Case {
        const char* name;
        std::string (*run)();
    };
    static const Case cases[] = {
        {"origins and refusals", originsAndRefusals},
        {"play, switch, stop and cancel", playSwitchStop},
        {"aligned preview crash", previewCrash},
    };
    for (const auto& c : cases) {
        std::string err;
        try {
            err = c.run();
        } catch (const std::exception& e) {
            err = std::string("exception: ") + e.what();
        }
        if (!err.empty()) {
            std::fprintf(stderr, "audition_align_check: %s: %s\n", c.name, err.c_str());
            return 1;
        }
        std::printf("audition_align_check: %s passed\n", c.name);
    }
    std::printf("audition_align_check: OK\n");
    return 0;
}
