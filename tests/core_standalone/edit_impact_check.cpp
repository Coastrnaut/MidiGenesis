// MG-3314 core.edit_impact: the edit impact review on a planted four-track song. Exact counts per track by note field
// and for controller events (a velocity swap counts two velocity changes), changes outside a declared target, lock
// changes (track, note and notes region locks), new unison/octave doublings (not old ones, not drum tracks), an empty
// target and a track only in the edited version; the inputs are never changed. The oracle refuses three planted
// faults: a summary-only reviewer, a missed non-target change and a missed doubling.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/core/region_locks.h"
#include "midigenesis/orchestration/edit_impact.h"

using namespace mg;
using namespace mg::orch;

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {

Note note(Composition& c, Tick start, int pitch, int vel, bool locked = false) {
    Note n;
    n.id = c.allocateId();
    n.start = start;
    n.duration = 480;
    n.pitch = pitch;
    n.velocity = vel;
    n.locked = locked;
    return n;
}

Track& track(Composition& c, const std::string& name, TrackRole role, int channel) {
    Track t;
    t.id = c.allocateId();
    t.name = name;
    t.role = role;
    t.channel = channel;
    c.tracks.push_back(t);
    return c.tracks.back();
}

// Lead n1..n4 (n4 locked), Bass, Pad (its C4 at tick 0 is doubled an octave up by Lead n1 already), Drums.
Composition planted() {
    Composition c;
    Track& lead = track(c, "Lead", TrackRole::Lead, 0);
    lead.notes = {note(c, 0, 72, 80), note(c, 480, 74, 100), note(c, 960, 76, 90), note(c, 1920, 79, 90, true)};
    Track& bass = track(c, "Bass", TrackRole::Bass, 1);
    bass.notes = {note(c, 0, 48, 90), note(c, 1920, 43, 90)};
    Track& pad = track(c, "Pad", TrackRole::Pad, 2);
    pad.notes = {note(c, 0, 60, 70), note(c, 960, 65, 70)};
    Track& drums = track(c, "Drums", TrackRole::Drums, 9);
    drums.notes = {note(c, 0, 36, 100)};
    return c;
}

ImpactTarget leadBars12(const Composition& c) {
    ImpactTarget t;
    t.tracks = {c.tracks[0].id};
    t.start = 0;
    t.end = 3840;
    return t;
}

const TrackImpact& of(const EditImpact& r, const std::string& name) {
    for (const auto& t : r.tracks)
        if (t.name == name) return t;
    return r.tracks.front();
}

}  // namespace

MG_TEST_MAIN(edit_impact_check) {
    const Composition before = planted();
    const std::string beforeDump = toJson(before).dump();
    const ImpactTarget target = leadBars12(before);

    // US1: a velocity swap keeps the note count and the velocity total, and is still two velocity changes.
    {
        Composition after = before;
        after.tracks[0].notes[0].velocity = 100;
        after.tracks[0].notes[1].velocity = 80;
        const std::string afterDump = toJson(after).dump();
        auto r = editImpact(before, after, target);
        CHECK(r.ok());
        const TrackImpact& lead = of(r.value(), "Lead");
        CHECK(lead.notesChanged == 2 && lead.fields.velocity == 2 && lead.notesUnchanged == 2);
        CHECK(lead.notesAdded == 0 && lead.notesRemoved == 0 && lead.fields.pitch == 0 && lead.fields.onset == 0);
        CHECK(of(r.value(), "Bass").notesChanged == 0 && of(r.value(), "Bass").notesUnchanged == 2);
        CHECK(r.value().outsideTarget.empty() && r.value().lockChanges.empty() && r.value().doublings.empty());
        CHECK(r.value().summary() == "2 notes changed (2 velocity), 0 added, 0 removed, 0 controller changes; no change "
                                     "outside the target; 0 lock changes; 0 new doublings");
        CHECK(checkEditImpact(before, after, target, r.value()).empty());
        // Planted fault 1: a summary-only reviewer (note counts and velocity totals) sees nothing.
        EditImpact summaryOnly = r.value();
        for (auto& t : summaryOnly.tracks) {
            t.notesUnchanged += t.notesChanged;
            t.notesChanged = 0;
            t.fields = {};
        }
        CHECK(checkEditImpact(before, after, target, summaryOnly) == "counts");
        // An empty target: every change is outside it.
        auto e = editImpact(before, after, ImpactTarget{});
        CHECK(e.ok() && e.value().outsideTarget.size() == 2 && checkEditImpact(before, after, ImpactTarget{}, e.value()).empty());
        CHECK(toJson(before).dump() == beforeDump && toJson(after).dump() == afterDump);
    }
    // US1: one controller added on Bass, one Lead pitch changed.
    {
        Composition after = before;
        ControlEvent cc;
        cc.tick = 0;
        cc.type = ControlType::ControlChange;
        cc.a = 64;
        cc.b = 127;
        after.tracks[1].controls.push_back(cc);
        after.tracks[0].notes[2].pitch = 75;
        auto r = editImpact(before, after, target);
        CHECK(r.ok());
        CHECK(of(r.value(), "Bass").controlsAdded == 1 && of(r.value(), "Bass").controlsChanged == 0);
        CHECK(of(r.value(), "Lead").fields.pitch == 1 && of(r.value(), "Lead").notesChanged == 1);
        CHECK(r.value().outsideTarget.size() == 1 && r.value().outsideTarget[0].kind == "control");
        CHECK(checkEditImpact(before, after, target, r.value()).empty());
        // The same controller with another value is one change, not a removal and an addition.
        Composition again = after;
        again.tracks[1].controls[0].b = 0;
        auto c2 = editImpact(after, again, target);
        CHECK(c2.ok() && of(c2.value(), "Bass").controlsChanged == 1 && of(c2.value(), "Bass").controlsAdded == 0);
        CHECK(of(c2.value(), "Bass").controlsRemoved == 0);
    }
    // US2: a Bass note changed besides the target, and a locked Lead note changed inside it.
    {
        Composition after = before;
        after.tracks[1].notes[0].velocity = 70;
        after.tracks[0].notes[3].pitch = 81;
        auto r = editImpact(before, after, target);
        CHECK(r.ok());
        CHECK(r.value().outsideTarget.size() == 1 && r.value().outsideTarget[0].track == "Bass");
        CHECK(r.value().outsideTarget[0].what == "changed: velocity" && !r.value().outsideTarget[0].locked);
        CHECK(r.value().lockChanges.size() == 1 && r.value().lockChanges[0].track == "Lead");
        CHECK(r.value().lockChanges[0].what == "changed: pitch");
        CHECK(checkEditImpact(before, after, target, r.value()).empty());
        // Planted fault 2: the non-target change is missed.
        EditImpact missed = r.value();
        missed.outsideTarget.clear();
        CHECK(checkEditImpact(before, after, target, missed) == "outside_target");
        // A notes region lock over the Bass bar 1 makes the same change a lock change too.
        Composition held = before;
        RegionLock l;
        l.id = "rl1";
        l.start = 0;
        l.end = 1920;
        l.tracks = {held.tracks[1].id};
        l.kinds = kRegionNotes;
        l.reason = "approved bass";
        CHECK(setRegionLocks(held, {l}).ok());
        Composition heldAfter = held;
        heldAfter.tracks[1].notes[0].velocity = 70;
        auto h = editImpact(held, heldAfter, target);
        CHECK(h.ok() && h.value().lockChanges.size() == 1 && h.value().lockChanges[0].track == "Bass");
        CHECK(checkEditImpact(held, heldAfter, target, h.value()).empty());
        // A locked track: a note added to it is a lock change.
        Composition lockedPad = before;
        lockedPad.tracks[2].locked = true;
        Composition padAfter = lockedPad;
        padAfter.tracks[2].notes.push_back(note(padAfter, 2400, 67, 70));
        auto p = editImpact(lockedPad, padAfter, target);
        CHECK(p.ok() && p.value().lockChanges.size() == 1 && of(p.value(), "Pad").notesAdded == 1);
    }
    // US3: a new octave doubling is named; the old one (Lead n1 over Pad C4) is not; drums are not checked.
    {
        Composition after = before;
        after.tracks[0].notes[2].pitch = 77;  // F5 over the Pad's F4 at tick 960
        after.tracks[3].notes[0].pitch = 48;  // the drum note now has the Bass pitch at tick 0
        auto r = editImpact(before, after, target);
        CHECK(r.ok());
        CHECK(r.value().doublings.size() == 1);
        const Doubling& d = r.value().doublings[0];
        CHECK(d.editedTrack == "Lead" && d.otherTrack == "Pad" && d.tick == 960 && d.bar == 1 && d.beat == 3);
        CHECK(d.editedPitch == 77 && d.otherPitch == 65);
        CHECK(checkEditImpact(before, after, target, r.value()).empty());
        // Planted fault 3: the doubling is missed.
        EditImpact missed = r.value();
        missed.doublings.clear();
        CHECK(checkEditImpact(before, after, target, missed) == "doublings");
    }
    // A track only in the edited version: all its notes are added, outside the target.
    {
        Composition after = before;
        Track& s = track(after, "Strings", TrackRole::Strings, 3);
        s.notes = {note(after, 0, 55, 60)};
        auto r = editImpact(before, after, target);
        CHECK(r.ok() && r.value().tracks.size() == 5 && of(r.value(), "Strings").notesAdded == 1);
        CHECK(r.value().outsideTarget.size() == 1 && checkEditImpact(before, after, target, r.value()).empty());
        // And the reverse: a removed track's notes are removed.
        auto back = editImpact(after, before, target);
        CHECK(back.ok() && back.value().tracks.size() == 5 && of(back.value(), "Strings").notesRemoved == 1);
        CHECK(checkEditImpact(after, before, target, back.value()).empty());
    }
    CHECK(toJson(before).dump() == beforeDump);
    std::printf("edit_impact_check: OK\n");
    return 0;
}
