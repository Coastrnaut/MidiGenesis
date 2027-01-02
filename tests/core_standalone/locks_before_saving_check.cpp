// MG-3558: every command that writes a song checks all locks before saving.
// Contract: specs/3558-mg-3558-locks-checked-before-saving/contracts/lock-refusal.md.
//   function       checkLocksBeforeSaving: each kind of lock kept and broken, the words of each part, what else locked
//                  bars protect (controller, bend, program, chord), a lost and an unreadable region lock, many locks.
//   commands EXE   the command line on planted songs: beat-feel keeps; pipeline, mgl patch (with dry run) and
//                  mgl compile --base refuse with exit 5 and leave no file; songs without locks and commands that write
//                  an unchanged song are not refused. MG-3936: kick-lock refuses. MG-3937: shape, harmonize and restyle
//                  refuse with their own codes.
//   writers SRC LIST   MG-3936: every function of the command line that writes a song (sources below SRC) is in the reviewed
//                  list, and each one that is listed as checked asks refuseLocked before it writes.
// Usage: mg_core_tests locks_before_saving_check function
//        mg_core_tests locks_before_saving_check commands EXE WORK_DIR
//        mg_core_tests locks_before_saving_check writers SRC_DIR LIST
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "mg_test_main.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/orchestration/lock_check.h"
#include "subprocess.h"

using namespace mg;
namespace fs = std::filesystem;

namespace {

int g_failed = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    ++g_failed;
    std::printf("FAIL %s\n", what.c_str());
}
bool has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

constexpr Tick kBar = 1920;

RegionLock region(const char* id, Tick start, Tick end, std::vector<StableId> tracks = {}, std::uint8_t kinds = kRegionAllKinds) {
    RegionLock l;
    l.id = id;
    l.start = start;
    l.end = end;
    l.tracks = std::move(tracks);
    l.kinds = kinds;
    l.reason = "approved melody";
    return l;
}

// 8 bars of 4/4: Bass and Lead with a note on every beat, one chord per bar, sections Verse (bars 1-4) and Chorus (5-8).
Composition song() {
    Composition c;
    c.title = "Locks";
    for (const char* name : {"Bass", "Lead"}) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        t.channel = static_cast<int>(c.tracks.size());
        t.role = c.tracks.empty() ? TrackRole::Bass : TrackRole::Lead;
        for (int i = 0; i < 32; ++i) {
            Note n;
            n.id = c.allocateId();
            n.start = i * 480;
            n.duration = 400;
            n.pitch = (c.tracks.empty() ? 40 : 72) + i % 5;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    }
    for (int bar = 0; bar < 8; ++bar) {
        ChordEvent ch;
        ch.start = bar * kBar;
        ch.duration = kBar;
        ch.symbol = bar % 2 ? "G7" : "C";
        ch.root = bar % 2 ? 7 : 0;
        ch.pitchClasses = bar % 2 ? std::vector<int>{7, 11, 2, 5} : std::vector<int>{0, 4, 7};
        c.chords.push_back(ch);
    }
    for (int s = 0; s < 2; ++s) {
        Section sec;
        sec.label = s ? "Chorus" : "Verse";
        sec.type = s ? "chorus" : "verse";
        sec.startBar = s * 4;
        sec.bars = 4;
        c.sections.push_back(sec);
    }
    return c;
}

// The text of the refusal, or empty when the change is allowed.
std::string refusal(const Composition& before, const std::function<void(Composition&)>& change) {
    Composition after = before;
    change(after);
    const auto st = orch::checkLocksBeforeSaving(before, after);
    if (st.ok()) return {};
    check(st.error().code == "locks.refused", "the code of a refusal is " + st.error().code);
    const bool entering = has(st.error().message, " would enter bar ");
    check(has(st.error().message, "nothing was saved") &&
              has(st.error().message, entering ? "Unlock it first, leave it out of the change, or set the value back before the locked bars: " : "Unlock it first, or leave it out of the change: "),
          "the refusal says what happened and what to do: " + st.error().message);
    return st.error().message;
}
void refusedWith(const std::string& text, const std::string& words, const std::string& what) {
    check(has(text, words), what + ": expected '" + words + "', got '" + text + "'");
}

void functionCases() {
    const Composition plain = song();
    auto raise = [](std::size_t track, std::size_t note) { return [=](Composition& c) { c.tracks[track].notes[note].pitch += 1; }; };

    // No lock: everything may change.
    check(refusal(plain, [](Composition& c) { c.tracks.clear(); c.chords.clear(); c.sections.clear(); }).empty(), "no lock: all changes pass");

    {  // locked track
        Composition c = song();
        c.tracks[0].locked = true;
        check(refusal(c, raise(1, 3)).empty(), "locked track: another track may change");
        refusedWith(refusal(c, [](Composition& x) { x.tracks[0].notes[8].pitch += 1; x.tracks[0].notes[12].pitch += 1; }),
                    "track 'Bass' is locked (bars 3-4 would change)", "locked track, two bars");
        refusedWith(refusal(c, [](Composition& x) { x.tracks[0].program = 40; }), "track 'Bass' is locked (its settings would change)", "locked track, program");
        refusedWith(refusal(c, [](Composition& x) { x.tracks.erase(x.tracks.begin()); }), "track 'Bass' is locked (it would be gone)", "locked track, gone");
    }
    {  // locked note
        Composition c = song();
        c.tracks[1].notes[17].locked = true;
        check(refusal(c, raise(1, 18)).empty(), "locked note: its neighbour may change");
        refusedWith(refusal(c, raise(1, 17)), "of track 'Lead' in bar 5 is locked", "locked note");
        refusedWith(refusal(c, [](Composition& x) { x.tracks[1].notes[17].locked = false; }), "in bar 5 is locked", "a command does not unlock");
    }
    {  // locked chord
        Composition c = song();
        c.chords[1].locked = true;
        check(refusal(c, [](Composition& x) { x.chords[2].symbol = "Am"; }).empty(), "locked chord: another chord may change");
        refusedWith(refusal(c, [](Composition& x) { x.chords[1].symbol = "Am"; }), "the chord G7 in bar 2 is locked", "locked chord");
    }
    {  // locked section: notes, controllers, bends, programs and chords in its bars, on every track, also a new one
        Composition c = song();
        c.sections[1].locked = true;
        const std::string head = "section 'Chorus' (bars 5-8) is locked (";
        check(refusal(c, raise(0, 15)).empty(), "locked section: a note that ends before it may change");
        refusedWith(refusal(c, raise(0, 16)), head + "track 'Bass' would change in bar 5)", "locked section, note");
        refusedWith(refusal(c, [](Composition& x) { x.tracks[0].notes[16].pitch += 1; x.tracks[1].notes[24].pitch += 1; }),
                    "track 'Bass' would change in bar 5 and track 'Lead' would change in bar 7", "locked section, two tracks");
        refusedWith(refusal(c, [](Composition& x) { x.tracks[0].notes[15].duration = 960; }), head, "locked section: a note is made to sound into it");
        for (const ControlType type : {ControlType::ControlChange, ControlType::PitchBend, ControlType::ProgramChange}) {
            auto at = [&](Tick tick) { return [=](Composition& x) { x.tracks[1].controls.push_back({tick, type, 11, 90}); }; };
            refusedWith(refusal(c, at(4 * kBar)), head + "track 'Lead' would change in bar 5)", "locked section, controller kind " + std::to_string(static_cast<int>(type)));
            refusedWith(refusal(c, at(4 * kBar - 1)), head + "track 'Lead' would enter bar 5 with another ",
                        "locked section: an event just before it still holds in it, kind " + std::to_string(static_cast<int>(type)));
        }
        refusedWith(refusal(c, [](Composition& x) { x.chords[5].symbol = "Am"; }), head + "its chords would change)", "locked section, chord");
        refusedWith(refusal(c, [](Composition& x) {
                        Track t;
                        t.id = x.allocateId();
                        t.name = "Pad";
                        t.channel = 5;
                        Note n;
                        n.id = x.allocateId();
                        n.start = 5 * kBar;
                        n.duration = 480;
                        t.notes.push_back(n);
                        x.tracks.push_back(t);
                    }), head + "track 'Pad' would change in bar 6)", "locked section, new track");
        refusedWith(refusal(c, [](Composition& x) { x.sections[1].energy = 0.9; }), head + "its own entry would change)", "locked section, its entry");
    }
    {  // controllers in force when locked bars (bars 5-8) begin
        Composition c = song();
        c.sections[1].locked = true;
        const std::string head = "section 'Chorus' (bars 5-8) is locked (track 'Lead' would enter bar 5 with another ", tail = ")";
        using E = std::vector<ControlEvent>;
        auto add = [](const E& events) { return [=](Composition& x) { for (const auto& e : events) x.tracks[1].controls.push_back(e); }; };
        const auto cc = ControlType::ControlChange;
        refusedWith(refusal(c, add({{2 * kBar, cc, 64, 127}})), head + "sustain pedal" + tail, "a pedal pressed in bar 3 and never released");
        check(refusal(c, add({{2 * kBar, cc, 64, 127}, {3 * kBar, cc, 64, 0}})).empty(), "a pedal released before the locked bars");
        refusedWith(refusal(c, add({{0, ControlType::PitchBend, 0, 500}})), head + "pitch bend" + tail, "a bend from bar 1 on");
        check(refusal(c, add({{0, ControlType::PitchBend, 0, 500}, {kBar, ControlType::PitchBend, 0, 0}})).empty(), "a bend taken back");
        refusedWith(refusal(c, add({{0, ControlType::ProgramChange, 40, 0}})), head + "instrument" + tail, "a program change in bar 1");
        check(refusal(c, add({{0, ControlType::ProgramChange, 40, 0}, {kBar, ControlType::ProgramChange, c.tracks[1].program, 0}})).empty(), "the track's own instrument again");
        refusedWith(refusal(c, add({{0, cc, 11, 90}, {0, cc, 74, 20}})), head + "controller 11, controller 74" + tail, "two controllers");
        check(refusal(c, add({{0, cc, 11, 90}, {kBar, cc, 11, 127}})).empty(), "a controller put back to its start value");
        refusedWith(refusal(c, add({{0, cc, 74, 64}})), head + "controller 74" + tail, "a controller without an agreed start value");
        check(refusal(c, add({{0, cc, 123, 0}, {0, cc, 120, 0}})).empty(), "'all notes off' is over at once");
        check(refusal(c, add({{8 * kBar, cc, 64, 127}})).empty(), "an event behind the locked bars");
        // The locked bars set their own value at their first beat: whatever comes before it is not heard there.
        Composition own = c;
        own.tracks[1].controls = {{4 * kBar, cc, 64, 127}, {4 * kBar, ControlType::ProgramChange, 40, 0}};
        check(refusal(own, add({{0, cc, 64, 60}, {0, ControlType::ProgramChange, 12, 0}})).empty(), "an earlier change, when the locked bars set their own value");
        // An event at the first beat itself is told once, as a change in the bar.
        const std::string at = refusal(c, add({{4 * kBar, cc, 64, 127}}));
        refusedWith(at, "section 'Chorus' (bars 5-8) is locked (track 'Lead' would change in bar 5)", "an event at the first locked beat");
        check(!has(at, "would enter"), "an event at the first locked beat is not told twice: " + at);
        // Compiling a plan keeps no controllers, so its refusal says something else than "set it back".
        Composition loud = c, rebuilt = c;
        loud.tracks[1].controls = {{0, cc, 7, 80}};
        const auto st = orch::checkLocksBeforeSaving(loud, rebuilt, orch::ControllerSource::PlanOnly);
        check(!st.ok() && has(st.error().message, "compiling a plan keeps none but those that a PATCH in the plan writes. Unlock it, or change the song with a patch instead: section 'Chorus'") &&
                  has(st.error().message, "would enter bar 5 with another controller 7") && !has(st.error().message, "set the value back"),
              "compiling over a song with a volume: " + (st.ok() ? std::string("passes") : st.error().message));
        check(refusal(c, [](Composition&) {}).empty() && orch::checkLocksBeforeSaving(c, c, orch::ControllerSource::PlanOnly).ok(), "compiling the same song again");
        // Per track: the Bass keeps its own values, and a track that is silent in the locked bars has nothing to protect.
        refusedWith(refusal(c, [](Composition& x) { x.tracks[0].controls.push_back({0, ControlType::ControlChange, 64, 127}); }), "track 'Bass' would enter bar 5", "the other track");
        Composition silent = c;
        std::erase_if(silent.tracks[1].notes, [](const Note& n) { return n.start >= 4 * kBar; });
        check(refusal(silent, add({{0, cc, 64, 127}})).empty(), "a track that is silent in the locked bars");
        // The song already has a value there.
        Composition held = c;
        held.tracks[1].controls = {{0, cc, 11, 90}};
        refusedWith(refusal(held, [](Composition& x) { x.tracks[1].controls.clear(); }), head + "controller 11" + tail, "the value in force is taken away");
        refusedWith(refusal(held, [](Composition& x) { x.tracks[1].controls[0].b = 80; }), head + "controller 11" + tail, "the value in force is altered");
        check(refusal(held, add({{2 * kBar, cc, 11, 30}, {3 * kBar, cc, 11, 90}})).empty(), "another value in between, then the old one");
        // Region locks: one that protects controllers does so too, one on notes only does not.
        for (const bool controls : {true, false}) {
            Composition r = song();
            check(setRegionLocks(r, {region("rl1", 4 * kBar, 6 * kBar, {r.tracks[1].id}, controls ? kRegionControls : kRegionNotes)}).ok(), "the region lock is valid");
            const std::string text = refusal(r, add({{0, cc, 64, 127}}));
            if (controls) refusedWith(text, "region lock rl1 (bars 5-6, reason: approved melody) is set (track 'Lead' would enter bar 5 with another sustain pedal", "region lock on controllers");
            else check(text.empty(), "region lock on notes: a pedal before it");
        }
    }
    for (const bool second : {true, false}) {  // Verse, Chorus, Verse, Chorus of two bars each; one Chorus is locked
        Composition c = song();
        c.sections.clear();
        for (int s = 0; s < 4; ++s) {
            Section sec;
            sec.label = s % 2 ? "Chorus" : "Verse";
            sec.startBar = s * 2;
            sec.bars = 2;
            c.sections.push_back(sec);
        }
        c.sections[second ? 3 : 1].locked = true;
        const std::string which = second ? "second Chorus locked" : "first Chorus locked";
        const std::size_t inside = second ? 24 : 8, inOther = second ? 8 : 24;
        check(refusal(c, [](Composition&) {}).empty(), which + ": an unchanged song passes");
        check(refusal(c, raise(0, 0)).empty(), which + ": a change in bar 1 passes");
        check(refusal(c, raise(0, inOther)).empty(), which + ": a change in the other Chorus passes");
        const std::string bars = second ? "section 'Chorus' (bars 7-8) is locked (" : "section 'Chorus' (bars 3-4) is locked (";
        refusedWith(refusal(c, raise(0, inside)), bars + "track 'Bass' would change in bar " + (second ? "7" : "3"), which + ": a change in it");
        refusedWith(refusal(c, [&](Composition& x) { x.sections[second ? 3 : 1].energy = 0.9; }), bars + "its own entry would change)", which + ": its entry");
        check(refusal(c, [&](Composition& x) { x.sections[second ? 1 : 3].energy = 0.9; }).empty(), which + ": the entry of the other Chorus");
        c.sections[1].locked = c.sections[3].locked = true;
        const std::string both = refusal(c, [](Composition& x) { x.tracks[0].notes[8].pitch += 1; x.tracks[0].notes[24].pitch += 1; });
        refusedWith(both, "section 'Chorus' (bars 3-4) is locked (", "both locked: the first");
        refusedWith(both, "section 'Chorus' (bars 7-8) is locked (", "both locked: the second");
    }
    {  // a pickup: bar 1 is one beat long, the locked section begins in bar 2
        Composition c = song();
        c.timeMap.setMeter(0, 1, 4);
        c.timeMap.setMeter(1, 4, 4);
        c.sections.resize(1);
        c.sections[0].startBar = 1;
        c.sections[0].bars = 2;
        c.sections[0].locked = true;  // ticks 480 to 4320
        const std::string head = "section 'Verse' (bars 2-3) is locked (";
        check(refusal(c, [](Composition&) {}).empty(), "pickup: an unchanged song passes");
        check(refusal(c, raise(1, 0)).empty(), "pickup: its own note may change");
        check(refusal(c, [](Composition& x) { x.tracks[1].notes[0].duration = 480; }).empty(), "pickup: its note may end where the locked bars begin");
        refusedWith(refusal(c, [](Composition& x) { x.tracks[1].notes[0].duration = 481; }), head + "track 'Lead' would change in bar 2)", "pickup: its note is held into the locked bars");
        refusedWith(refusal(c, raise(1, 1)), head + "track 'Lead' would change in bar 2)", "pickup: the first locked note");
        refusedWith(refusal(c, raise(1, 8)), head + "track 'Lead' would change in bar 3)", "pickup: the last locked note");
        check(refusal(c, raise(1, 9)).empty(), "pickup: the first note behind the locked bars");
        refusedWith(refusal(c, [](Composition& x) { x.timeMap.setTempo(0, 90); }), head + "its tempo would change from bar 2)", "pickup: a tempo from bar 1 on");
        refusedWith(refusal(c, [](Composition& x) { x.tracks[1].controls.push_back({0, ControlType::ControlChange, 64, 127}); }),
                    head + "track 'Lead' would enter bar 2 with another sustain pedal", "pickup: a pedal in it");
        check(refusal(c, [](Composition& x) {
                  const double usual = x.timeMap.bpmAt(0);
                  x.timeMap.setTempo(0, 90);
                  x.timeMap.setTempo(480, usual);
                  x.tracks[1].controls.push_back({0, ControlType::ControlChange, 64, 127});
                  x.tracks[1].controls.push_back({479, ControlType::ControlChange, 64, 0});
              }).empty(), "pickup: tempo and pedal taken back before the locked bars");
        refusedWith(refusal(c, [](Composition& x) { x.timeMap.setMeter(0, 2, 4); }), "its metre would change", "pickup: made longer");
    }
    {  // region lock: only its track, its bars and what it protects
        Composition c = song();
        check(setRegionLocks(c, {region("rl1", 4 * kBar, 6 * kBar, {c.tracks[1].id}, kRegionNotes)}).ok(), "the region lock is valid");
        check(refusal(c, raise(0, 16)).empty(), "region lock: another track may change");
        check(refusal(c, raise(1, 24)).empty(), "region lock: other bars may change");
        check(refusal(c, [](Composition& x) { x.tracks[1].controls.push_back({4 * kBar, ControlType::ControlChange, 11, 90}); }).empty(),
              "region lock on notes: a controller event may change");
        refusedWith(refusal(c, raise(1, 16)), "region lock rl1 (bars 5-6, reason: approved melody) is set (track 'Lead' would change in bar 5)", "region lock");
        refusedWith(refusal(c, [](Composition& x) { x.metadata.erase(kRegionLocksKey); }), "region lock rl1 (bars 5-6, reason: approved melody) would be lost", "lost region lock");
        refusedWith(refusal(c, [&](Composition& x) { (void)setRegionLocks(x, {region("rl1", 4 * kBar, 5 * kBar, {x.tracks[1].id}, kRegionNotes)}); }),
                    "rl1 (bars 5-6, reason: approved melody) would be lost", "altered region lock");
    }
    {  // region locks that cannot be read
        Composition c = song();
        c.metadata[kRegionLocksKey] = "{broken";
        check(refusal(c, [](Composition&) {}).empty(), "unreadable region locks: an unchanged song passes");
        refusedWith(refusal(c, raise(0, 0)), "cannot be read, so nothing in it may change", "unreadable region locks, change");
        refusedWith(refusal(c, [](Composition& x) { x.metadata.erase(kRegionLocksKey); }), "cannot be read and would be lost", "unreadable region locks, lost");
    }
    {  // tempo, metre and key as they are heard in locked bars (bars 5-8); a change before them that still holds there counts
        Composition c = song();
        c.sections[1].locked = true;
        const std::string head = "section 'Chorus' (bars 5-8) is locked (";
        refusedWith(refusal(c, [](Composition& x) { x.timeMap.setTempo(2 * kBar, 90); }), head + "its tempo would change from bar 5)", "a tempo change in bar 3 still holds in bar 5");
        refusedWith(refusal(c, [](Composition& x) { x.timeMap.setTempo(6 * kBar, 90); }), head + "its tempo would change from bar 7)", "a tempo change in bar 7");
        refusedWith(refusal(c, [](Composition& x) { x.keyChanges.push_back({1, {7, "major"}}); }), head + "its key would change from bar 5)", "a key change in bar 2 still holds in bar 5");
        refusedWith(refusal(c, [](Composition& x) { x.key = {9, "minor"}; }), head + "its key would change from bar 5)", "another key of the song");
        refusedWith(refusal(c, [](Composition& x) { x.keyChanges.push_back({7, {7, "major"}}); }), head + "its key would change from bar 8)", "a key change in bar 8");
        refusedWith(refusal(c, [](Composition& x) { x.timeMap.setMeter(6, 3, 4); }), head + "its metre would change from bar 7)", "a metre change in bar 7");
        refusedWith(refusal(c, [](Composition& x) { x.timeMap.setMeter(0, 3, 4); }), "its metre would change from bar 5", "another metre from the start");
        refusedWith(refusal(c, [](Composition& x) { x.timeMap.setTempo(0, 90); x.key = {9, "minor"}; x.tracks[0].notes[16].pitch += 1; }),
                    head + "track 'Bass' would change in bar 5 and its tempo and key would change from bar 5)", "notes, tempo and key in one part");
        // What is taken back before the locked bars, or starts behind them, does not count.
        check(refusal(c, [](Composition& x) {
                  const double usual = x.timeMap.bpmAt(0);
                  x.timeMap.setTempo(kBar, 90);
                  x.timeMap.setTempo(4 * kBar, usual);
                  x.keyChanges.push_back({1, {7, "major"}});
                  x.keyChanges.push_back({4, x.key});
              }).empty(), "a tempo and a key that are taken back at bar 5");
        check(refusal(c, [](Composition& x) { x.timeMap.setTempo(8 * kBar, 90); x.timeMap.setMeter(8, 3, 4); x.keyChanges.push_back({8, {7, "major"}}); }).empty(),
              "tempo, metre and key behind the locked bars");
        // Eight 2/4 bars last as long as four 4/4 bars, so the locked bars begin and beat as before. (Their number differs, so the
        // entry of the section is refused, but not for its metre.)
        check(refusal(c, [](Composition& x) { x.timeMap.setMeter(0, 2, 4); x.timeMap.setMeter(8, 4, 4); x.sections[0].bars = 8; }).find("metre") == std::string::npos,
              "another metre before the locked bars, with the same bar lines in them");

        Composition r = song();
        check(setRegionLocks(r, {region("rl1", 4 * kBar, 6 * kBar, {r.tracks[1].id}, kRegionNotes)}).ok(), "the region lock is valid");
        refusedWith(refusal(r, [](Composition& x) { x.timeMap.setTempo(0, 90); }), "region lock rl1 (bars 5-6, reason: approved melody) is set (its tempo would change from bar 5)", "region lock, tempo");
        check(refusal(r, [](Composition& x) { x.timeMap.setTempo(6 * kBar, 90); }).empty(), "region lock: the tempo behind it may change");
        r.metadata[kRegionLocksKey] = "{broken";
        refusedWith(refusal(r, [](Composition& x) { x.timeMap.setTempo(6 * kBar, 90); }), "cannot be read, so nothing in it may change", "unreadable region locks, tempo");
    }
    {  // many locks: eight are named
        Composition c = song();
        for (int i = 0; i < 10; ++i) c.tracks[0].notes[static_cast<std::size_t>(i)].locked = true;
        const std::string text = refusal(c, [](Composition& x) { for (auto& n : x.tracks[0].notes) n.pitch += 1; });
        refusedWith(text, " and 2 more", "ten locked notes");
        std::size_t named = 0;
        for (std::size_t at = text.find(" is locked"); at != std::string::npos; at = text.find(" is locked", at + 1)) ++named;
        check(named == 8, "ten locked notes: 8 are named, not " + std::to_string(named));
    }
}

// ---------------- the commands ----------------

const char* kPlan = R"(MGL 1
COMPOSITION "Locks"
TEMPO 100
KEY C_MAJOR
METER 4/4
SECTION A 4 BARS
SECTION B 4 BARS
HARMONY main { C | F | G | C }
TRACK BASS { ROLE bass; ENGINE bass_octave; FOLLOW HARMONY; REGISTER C2..C3 }
TRACK LEAD { ROLE lead; ENGINE contour_arch }
)";

struct Commands {
    std::string exe;
    fs::path dir;
    std::string file(const std::string& name) const { return pathText(dir / name); }
    static std::string pathText(const fs::path& p) {
        const auto u = p.u8string();
        return std::string(u.begin(), u.end());
    }
    mgh::RunResult run(std::vector<std::string> args) const {
        mgh::RunSpec spec;
        spec.program = exe;
        spec.args = std::move(args);
        spec.workingDir = pathText(dir);
        spec.timeoutSeconds = 300;
        return mgh::run(spec);
    }
    void write(const std::string& name, const std::string& text) const { std::ofstream(dir / name, std::ios::binary) << text; }
    std::string read(const std::string& name) const {
        std::ifstream in(dir / name, std::ios::binary);
        std::stringstream s;
        s << in.rdbuf();
        return s.str();
    }
    // Refused: exit 5, the code and the words, and none of the files exists.
    void refused(const std::vector<std::string>& args, const std::string& words, const std::vector<std::string>& files, const std::string& what,
                 const std::string& code = "locks.refused") const {
        const auto r = run(args);
        check(r.exitCode == 5, what + ": exit " + std::to_string(r.exitCode) + ", expected 5; " + r.out + r.err);
        check(has(r.err, "[" + code + "]") && has(r.err, words), what + ": expected [" + code + "] '" + words + "', got '" + r.err + "'");
        for (const auto& f : files) check(!fs::exists(dir / f), what + ": " + f + " was written");
    }
    // Saves a song under a name; the checks after it read the file.
    void save(const std::string& name, const Composition& c) const { check(saveProject(file(name), c).ok(), "save " + name); }
    void done(const std::vector<std::string>& args, const std::string& file, const std::string& what) const {
        const auto r = run(args);
        check(r.exitCode == 0, what + ": exit " + std::to_string(r.exitCode) + "; " + r.out + r.err);
        check(fs::exists(dir / file), what + ": " + file + " is missing");
    }
};

// The four kinds of lock, each in the second half of the song (score bars 5-8) or on one track there.
struct Planted {
    const char* name;
    const char* words;  // what a refusal says
    std::function<void(Composition&)> lock;
};
std::vector<Planted> sectionAndRegion() {
    return {{"section", "section 'B' (bars 5-8) is locked", [](Composition& c) { c.sections.back().locked = true; }},
            {"region", "region lock rl1 (bars 5-6, reason: approved melody)",
             [](Composition& c) { check(setRegionLocks(c, {region("rl1", 4 * kBar, 6 * kBar)}).ok(), "plant a region lock"); }}};
}

bool sameTimes(const Composition& a, const Composition& b) {
    const auto& t = a.timeMap.tempos();
    const auto& u = b.timeMap.tempos();
    const auto& m = a.timeMap.meters();
    const auto& n = b.timeMap.meters();
    return a.timeMap.ppq() == b.timeMap.ppq() &&
           std::equal(t.begin(), t.end(), u.begin(), u.end(), [](const TempoChange& p, const TempoChange& q) { return p.tick == q.tick && p.microsPerQuarter == q.microsPerQuarter; }) &&
           std::equal(m.begin(), m.end(), n.begin(), n.end(),
                      [](const MeterChange& p, const MeterChange& q) { return p.bar == q.bar && p.numerator == q.numerator && p.denominator == q.denominator; });
}

// beat-feel and pipeline have no option for tempo, metre or key. A song with a change of each comes out with the same ones; this
// fails if one of them ever starts to change them.
void timingCases(const Commands& x) {
    Composition c = song();
    c.timeMap.setTempo(0, 100);
    c.timeMap.setTempo(2 * kBar, 90);
    c.timeMap.setMeter(6, 3, 4);
    c.key = {2, "minor"};
    c.keyChanges.push_back({4, {5, "major"}});
    check(saveProject(x.file("times.mgproj"), c).ok(), "save times");
    x.done({"beat-feel", "times.mgproj", "--track", "Lead", "--delay-beats", "1", "--delay-ms", "30", "--out", "times-feel.mgproj"}, "times-feel.mgproj", "beat-feel, times");
    const auto felt = loadProject(x.file("times-feel.mgproj"));
    check(felt.ok() && sameTimes(c, felt.value()) && felt->key == c.key && felt->keyChanges == c.keyChanges, "beat-feel keeps tempo, metre and key");
    // pipeline writes a MIDI file: compared with the MIDI file of the unchanged song.
    x.done({"pipeline", "lead.json", "--project", "times.mgproj", "--out", "times-pipe.mid"}, "times-pipe.mid", "pipeline, times");
    const auto bytes = midi::readFileBytes(x.file("times-pipe.mid"));
    const auto smf = bytes.ok() ? midi::readSmf(bytes.value()) : Result<midi::SmfFile>{bytes.error()};
    const auto plain = midi::readSmf(midi::writeSmf(midi::compositionToSmf(c)));
    check(smf.ok() && plain.ok(), "read the MIDI files");
    if (!smf.ok() || !plain.ok()) return;
    midi::ImportReport report;
    const auto got = midi::smfToComposition(smf.value(), report), want = midi::smfToComposition(plain.value(), report);
    check(got.ok() && want.ok() && sameTimes(want.value(), got.value()) && got->key == want->key && got->keyChanges == want->keyChanges && want->timeMap.tempos().size() == 2 &&
              want->timeMap.meters().size() == 2,
          "pipeline keeps tempo, metre and key");
}

void pipelineCases(const Commands& x) {
    auto pipeline = [](int track, const char* role, const char* strategy) {
        return std::string(R"({"schema":"midigenesis.pipeline","version":1,"seed":7,"startBar":2,"bars":4,"stages":[{"id":"a","op":"generate","strategy":")") + strategy +
               R"(","role":")" + role + R"("}],"outputs":[{"layer":"a","role":")" + role + "\"" + (track ? ",\"track\":" + std::to_string(track) : "") + "}]}";
    };
    const Composition base = song();
    x.write("lead.json", pipeline(static_cast<int>(base.tracks[1].id), "lead", "contour_arch"));
    x.write("drums.json", pipeline(0, "drums", "drums_rock"));  // no drum track in the song: a new one
    check(saveProject(x.file("plain.mgproj"), base).ok(), "save the plain song");
    x.done({"pipeline", "lead.json", "--project", "plain.mgproj", "--out", "plain-lead.mid"}, "plain-lead.mid", "pipeline without locks");
    for (const auto& p : sectionAndRegion()) {
        Composition c = base;
        c.sections.back().label = "B";
        p.lock(c);
        const std::string name = std::string("pipe-") + p.name + ".mgproj";
        check(saveProject(x.file(name), c).ok(), "save " + name);
        x.refused({"pipeline", "lead.json", "--project", name, "--out", "refused.mid"}, p.words, {"refused.mid"}, std::string("pipeline, ") + p.name);
        x.refused({"pipeline", "drums.json", "--project", name, "--out", "refused.mid"}, "track 'Pipeline a' would change", {"refused.mid"},
                  std::string("pipeline with a new track, ") + p.name);
        const auto shown = x.run({"pipeline", "lead.json", "--project", name});
        check(shown.exitCode == 0, std::string("pipeline without --out only prints, ") + p.name);
    }
    {  // FR-009: the look at the locks changes nothing that is written. A lock on bars that the command leaves alone gives the same bytes
       // as no lock at all.
        Composition c = base;
        (void)setRegionLocks(c, {region("elsewhere", 0, 2 * kBar, {base.tracks[0].id})});
        check(saveProject(x.file("elsewhere.mgproj"), c).ok(), "save elsewhere");
        x.done({"pipeline", "lead.json", "--project", "elsewhere.mgproj", "--out", "elsewhere-lead.mid"}, "elsewhere-lead.mid", "pipeline, a lock elsewhere");
        const auto free = midi::readFileBytes(x.file("plain-lead.mid")), locked = midi::readFileBytes(x.file("elsewhere-lead.mid"));
        check(free.ok() && locked.ok() && free.value() == locked.value(), "pipeline writes the same bytes with no lock and with a lock elsewhere");
        for (const char* name : {"plain", "elsewhere"})
            x.done({"beat-feel", std::string(name) + ".mgproj", "--track", "Lead", "--delay-beats", "1", "--delay-ms", "30", "--out", std::string(name) + "-feel.mgproj"},
                   std::string(name) + "-feel.mgproj", std::string("beat-feel, ") + name);
        const auto a = loadProject(x.file("plain-feel.mgproj")), b = loadProject(x.file("elsewhere-feel.mgproj"));
        check(a.ok() && b.ok() && midi::writeSmf(midi::compositionToSmf(a.value())) == midi::writeSmf(midi::compositionToSmf(b.value())) &&
                  midi::writeSmf(midi::compositionToSmf(a.value())) != midi::writeSmf(midi::compositionToSmf(base)),
              "beat-feel writes the same music with no lock and with a lock elsewhere");
    }
    // A locked note is kept (as before), a locked track is refused by the older check.
    Composition note = base;
    note.tracks[1].notes[12].locked = true;
    check(saveProject(x.file("pipe-note.mgproj"), note).ok(), "save pipe-note");
    x.done({"pipeline", "lead.json", "--project", "pipe-note.mgproj", "--out", "pipe-note.mid"}, "pipe-note.mid", "pipeline keeps a locked note");
    Composition track = base;
    track.tracks[1].locked = true;
    check(saveProject(x.file("pipe-track.mgproj"), track).ok(), "save pipe-track");
    const auto r = x.run({"pipeline", "lead.json", "--project", "pipe-track.mgproj", "--out", "refused.mid"});
    check(r.exitCode != 0 && has(r.err, "locked_track") && !fs::exists(x.dir / "refused.mid"), "pipeline refuses a locked track: " + r.err);
}

void planCases(const Commands& x) {
    x.write("plan.mgl", kPlan);
    x.done({"mgl", "compile", "plan.mgl", "--seed", "7", "--out", "p.mid", "--project", "p.mgproj"}, "p.mgproj", "compile the plan");
    auto loaded = loadProject(x.file("p.mgproj"));
    auto plan = mgl::parseAny(kPlan);
    check(loaded.ok() && plan.ok(), "read the compiled song");
    if (!loaded.ok() || !plan.ok()) return;
    const Composition base = loaded.value();

    auto patchFor = [&](const Composition& c, const std::string& op) {
        return R"({"mgl_patch":1,"base_revision":")" + mgl::revisionOf(mgl::Project{*plan.document, c}) + R"(","ops":[)" + op + "]}";
    };
    const std::string louder = R"({"op":"adjust_track","track":"LEAD","velocity_offset":-5})";
    // Without locks the patch is written; the other cases start from the same song.
    x.write("plain-patch.json", patchFor(base, louder));
    x.done({"mgl", "patch", "plan.mgl", "p.mgproj", "plain-patch.json", "--out-plan", "plain2.mgl", "--out-project", "plain2.mgproj"}, "plain2.mgproj", "patch without locks");

    auto cases = sectionAndRegion();
    for (const auto& p : cases) {
        Composition c = base;
        p.lock(c);
        const std::string name = std::string("plan-") + p.name + ".mgproj", tx = std::string(p.name) + "-patch.json";
        check(saveProject(x.file(name), c).ok(), "save " + name);
        const std::string planBefore = x.read("plan.mgl"), songBefore = x.read(name);
        x.write(tx, patchFor(c, louder));
        x.refused({"mgl", "patch", "plan.mgl", name, tx, "--out-plan", "no.mgl", "--out-project", "no.mgproj"}, p.words, {"no.mgl", "no.mgproj"},
                  std::string("patch of a whole track, ") + p.name);
        x.refused({"mgl", "patch", "plan.mgl", name, tx, "--dry-run"}, p.words, {}, std::string("dry run, ") + p.name);
        check(x.read("plan.mgl") == planBefore && x.read(name) == songBefore, std::string("patch: neither the plan nor the song changed, ") + p.name);

        // The same plan and seed again: nothing in the locked bars differs, so it passes and the lock stays.
        const std::string again = std::string("again-") + p.name + ".mgproj";
        x.done({"mgl", "compile", "plan.mgl", "--seed", "7", "--base", name, "--out", "again.mid", "--project", again}, again, std::string("compile --base, same notes, ") + p.name);
        auto kept = loadProject(x.file(again));
        check(kept.ok() && orch::checkLocksBeforeSaving(c, kept.value()).ok(), std::string("compile --base keeps the locked bars and the lock, ") + p.name);
        // Another seed gives other notes in the locked bars.
        x.refused({"mgl", "compile", "plan.mgl", "--seed", "8", "--base", name, "--out", "other.mid", "--project", "other.mgproj"}, p.words, {"other.mid", "other.mgproj"},
                  std::string("compile --base, other notes, ") + p.name);
    }
    {  // a volume before the locked bars: the new song would not have it, and the refusal says what can be done
        Composition c = base;
        c.sections.back().locked = true;
        c.tracks.back().controls.push_back({0, ControlType::ControlChange, 7, 80});
        check(saveProject(x.file("plan-loud.mgproj"), c).ok(), "save plan-loud");
        x.refused({"mgl", "compile", "plan.mgl", "--seed", "7", "--base", "plan-loud.mgproj", "--out", "loud.mid", "--project", "loud.mgproj"},
                  "Unlock it, or change the song with a patch instead: section 'B' (bars 5-8) is locked", {"loud.mid", "loud.mgproj"}, "compile --base over a song with a volume");
    }
    // The same plan in another key. The locked bars would stand in that key, also when every note stayed.
    std::string inG = kPlan;
    inG.replace(inG.find("C_MAJOR"), 7, "G_MAJOR");
    x.write("plan-g.mgl", inG);
    for (const auto& p : cases)
        x.refused({"mgl", "compile", "plan-g.mgl", "--seed", "7", "--base", std::string("plan-") + p.name + ".mgproj", "--out", "g.mid", "--project", "g.mgproj"},
                  "its key would change from bar 5", {"g.mid", "g.mgproj"}, std::string("compile --base in another key, ") + p.name);
    x.done({"mgl", "compile", "plan-g.mgl", "--seed", "7", "--base", "p.mgproj", "--out", "g-free.mid", "--project", "g-free.mgproj"}, "g-free.mgproj", "another key without locks");
    auto patched = loadProject(x.file("plain2.mgproj"));
    check(patched.ok() && sameTimes(base, patched.value()) && patched->key == base.key && patched->keyChanges == base.keyChanges, "mgl patch keeps tempo, metre and key");
    // A patch of bars outside the lock passes.
    {
        Composition c = base;
        cases[0].lock(c);
        x.write("outside.json", patchFor(c, R"({"op":"regenerate_phrase","track":"LEAD","section":"A","seed":3})"));
        x.done({"mgl", "patch", "plan.mgl", "plan-section.mgproj", "outside.json", "--out-plan", "outside.mgl", "--out-project", "outside.mgproj"}, "outside.mgproj",
               "patch outside the locked section");
    }
    // Locked track and locked note: refused or kept by the older rules, and never changed.
    Composition track = base;
    for (auto& t : track.tracks)
        if (t.name == "LEAD") t.locked = true;
    check(saveProject(x.file("plan-track.mgproj"), track).ok(), "save plan-track");
    x.write("track-patch.json", patchFor(track, louder));
    const auto r = x.run({"mgl", "patch", "plan.mgl", "plan-track.mgproj", "track-patch.json", "--out-plan", "no.mgl", "--out-project", "no.mgproj"});
    check(r.exitCode == 5 && has(r.out + r.err, "mgl.tx.locked_track") && !fs::exists(x.dir / "no.mgl"), "patch refuses a locked track");
    Composition note = base;
    for (auto& t : note.tracks)
        if (t.name == "LEAD") t.notes.front().locked = true;
    check(saveProject(x.file("plan-note.mgproj"), note).ok(), "save plan-note");
    x.write("note-patch.json", patchFor(note, louder));
    x.done({"mgl", "patch", "plan.mgl", "plan-note.mgproj", "note-patch.json", "--out-plan", "note2.mgl", "--out-project", "note2.mgproj"}, "note2.mgproj", "patch keeps a locked note");
    x.done({"mgl", "compile", "plan.mgl", "--seed", "8", "--base", "plan-note.mgproj", "--out", "note3.mid", "--project", "note3.mgproj"}, "note3.mgproj", "compile keeps a locked note");
    x.done({"mgl", "compile", "plan.mgl", "--seed", "8", "--base", "plan-track.mgproj", "--out", "track3.mid", "--project", "track3.mgproj"}, "track3.mgproj", "compile keeps a locked track");
    for (const auto& [from, to] : {std::pair<const Composition*, const char*>{&note, "note2.mgproj"}, {&note, "note3.mgproj"}, {&track, "track3.mgproj"}}) {
        auto c = loadProject(x.file(to));
        check(c.ok() && orch::checkLocksBeforeSaving(*from, c.value()).ok(), std::string("the locked material is in ") + to);
    }
}

void beatFeelCases(const Commands& x) {
    const std::vector<std::string> feel{"--track", "Lead", "--delay-beats", "1,4", "--delay-ms", "30"};
    auto run = [&](const std::string& in, const std::string& out) {
        std::vector<std::string> args{"beat-feel", in};
        args.insert(args.end(), feel.begin(), feel.end());
        args.insert(args.end(), {"--out", out});
        return x.run(args);
    };
    Composition base = song();
    // The feel moves a start by about 29 ticks and keeps the end. So only a very short note can be moved into locked material:
    // bar 4 beat 4 lasts 10 ticks, and the region lock below starts 20 ticks after its start.
    const Tick beat44 = 15 * 480;
    base.tracks[1].notes[15].duration = 10;
    base.tracks[1].notes[3].duration = 960;  // bar 1 beat 4: sounds into bar 2
    check(saveProject(x.file("feel.mgproj"), base).ok(), "save feel");
    const auto plain = run("feel.mgproj", "feel-out.mgproj");
    check(plain.exitCode == 0 && !has(plain.out, "locked bars"), "beat-feel without locks prints no note about locks: " + plain.out + plain.err);
    auto moved = loadProject(x.file("feel-out.mgproj"));
    check(moved.ok() && moved->tracks[1].notes[15].start > base.tracks[1].notes[15].start && moved->tracks[1].notes[16].start > base.tracks[1].notes[16].start,
          "beat-feel without locks moves beats 1 and 4");

    struct Case {
        const char* name;
        std::function<void(Composition&)> lock;
        bool lead;    // whether the lock holds bars 5-6 of this track
        bool stayed;  // whether bar 4 beat 4 would move into the locked material
    };
    const std::vector<Case> cases{{"section", [](Composition& c) { c.sections[1].locked = true; }, true, false},
                                  {"region", [=](Composition& c) { (void)setRegionLocks(c, {region("rl1", beat44 + 20, 6 * kBar, {c.tracks[1].id}, kRegionNotes)}); }, true, true},
                                  {"other", [](Composition& c) { (void)setRegionLocks(c, {region("rl1", 4 * kBar, 6 * kBar, {c.tracks[0].id})}); }, false, false}};
    for (const auto& k : cases) {
        Composition c = base;
        k.lock(c);
        const std::string in = std::string("feel-") + k.name + ".mgproj", out = std::string("feel-") + k.name + "-out.mgproj";
        check(saveProject(x.file(in), c).ok(), "save " + in);
        const auto r = run(in, out);
        check(r.exitCode == 0, std::string("beat-feel, ") + k.name + ": " + r.err);
        auto after = loadProject(x.file(out));
        check(after.ok() && orch::checkLocksBeforeSaving(c, after.value()).ok(), std::string("beat-feel keeps the lock, ") + k.name);
        if (!after.ok()) continue;
        check(after->tracks[1].notes[4].start > c.tracks[1].notes[4].start, std::string("beat-feel still moves bar 2, ") + k.name);
        check((after->tracks[1].notes[16] == c.tracks[1].notes[16]) == k.lead, std::string("bar 5 beat 1 stays only when it is locked, ") + k.name);
        check((after->tracks[1].notes[15] == c.tracks[1].notes[15]) == k.stayed, std::string("bar 4 beat 4 stays only when it would move into locked material, ") + k.name);
        check(has(r.out, "note: 1 note would have moved into locked bars and stayed where it was") == k.stayed, std::string("beat-feel says how many notes stayed, ") + k.name + ": " + r.out);
    }
    {  // MG-3496: the line of each region counts the locked notes it left alone, and says when every eighth of it is locked
        Composition c = base;
        for (std::size_t i = 0; i < 16; ++i) {
            Note& n = c.tracks[1].notes[i];  // eighth notes in bars 1 and 2
            n.start = static_cast<Tick>(i) * 240;
            n.duration = 200;
            n.locked = i == 1 || (i > 8 && i % 2 == 1);
        }
        x.save("feel-regions.mgproj", c);
        const auto r = x.run({"beat-feel", "feel-regions.mgproj", "--track", "Lead", "--regions", "1-1:0.6,2-2:0.6,5-5:0.6", "--out", "feel-regions-out.mgproj"});
        check(r.exitCode == 0 && has(r.out, "region 1 bars 1-1 swing 0.6: done (3 moved, 1 locked note left alone)") &&
                  has(r.out, "region 2 bars 2-2 swing 0.6: not done (every off-beat eighth is locked, 4 locked notes left alone)") &&
                  has(r.out, "region 3 bars 5-5 swing 0.6: not done (nothing to swing)"),
              "beat-feel names the locked notes of a region: " + r.out + r.err);
        // MG-4570: the first line counts what the regions moved and the locked notes they left alone.
        check(has(r.out, "delayed=0 swung=3 unchanged=29 locked_kept=5 "), "beat-feel counts the swung notes of its regions: " + r.out);
    }
    {  // MG-4570: a note put back out of locked bars is unchanged, in the first line and in the line of its region
        Composition c = base;
        for (std::size_t i = 0; i < 13; ++i) {
            Note& n = c.tracks[1].notes[i];  // bar 1: eighths; bar 2: the beats and the last eighth
            n.start = i < 8 ? static_cast<Tick>(i) * 240 : i < 12 ? kBar + static_cast<Tick>(i - 8) * 480 : kBar + 1680;
            n.duration = i == 7 || i == 12 ? 10 : 200;
        }
        for (std::size_t i = 13; i < 16; ++i) c.tracks[1].notes[i].start = 2 * kBar + static_cast<Tick>(i - 13) * 480;
        check(setRegionLocks(c, {region("rl1", 1700, kBar, {c.tracks[1].id}, kRegionNotes), region("rl2", kBar + 1700, 2 * kBar, {c.tracks[1].id}, kRegionNotes)}).ok(), "lock the ends of bars 1 and 2");
        x.save("feel-back.mgproj", c);
        const auto r = x.run({"beat-feel", "feel-back.mgproj", "--track", "Lead", "--regions", "1-1:0.6,2-2:0.6", "--out", "feel-back-out.mgproj"});
        check(r.exitCode == 0 && has(r.out, "delayed=0 swung=3 unchanged=29 locked_kept=0 ") && has(r.out, "region 1 bars 1-1 swing 0.6: done (3 moved)") &&
                  has(r.out, "region 2 bars 2-2 swing 0.6: not done (its notes would have moved into locked bars)") &&
                  has(r.out, "note: 2 notes would have moved into locked bars"),
              "beat-feel counts a note that was put back as unchanged: " + r.out + r.err);
        const auto after = loadProject(x.file("feel-back-out.mgproj"));
        int differ = 0;
        for (std::size_t i = 0; after.ok() && i < 32; ++i) differ += after->tracks[1].notes[i].start != c.tracks[1].notes[i].start;
        check(differ == 3, "three notes of the saved song moved: " + std::to_string(differ));
    }
    {  // a note that starts before the locked bars and sounds into them stays
        Composition c = base;
        (void)setRegionLocks(c, {region("rl1", kBar, 2 * kBar)});
        check(saveProject(x.file("feel-into.mgproj"), c).ok(), "save feel-into");
        const auto r = run("feel-into.mgproj", "feel-into-out.mgproj");
        auto after = loadProject(x.file("feel-into-out.mgproj"));
        check(r.exitCode == 0 && after.ok() && after->tracks[1].notes[3] == c.tracks[1].notes[3], "a note that sounds into locked bars stays");
    }
    {  // locked note kept, locked track refused, unreadable region locks refused
        Composition c = base;
        c.tracks[1].notes[8].locked = true;
        check(saveProject(x.file("feel-note.mgproj"), c).ok(), "save feel-note");
        const auto r = run("feel-note.mgproj", "feel-note-out.mgproj");
        auto after = loadProject(x.file("feel-note-out.mgproj"));
        check(r.exitCode == 0 && after.ok() && after->tracks[1].notes[8] == c.tracks[1].notes[8], "beat-feel keeps a locked note");
        Composition t = base;
        t.tracks[1].locked = true;
        check(saveProject(x.file("feel-track.mgproj"), t).ok(), "save feel-track");
        const auto refusedTrack = run("feel-track.mgproj", "no-feel.mgproj");
        check(refusedTrack.exitCode == 5 && has(refusedTrack.err, "beat_feel.locked") && !fs::exists(x.dir / "no-feel.mgproj"), "beat-feel refuses a locked track");
        Composition broken = base;
        broken.metadata[kRegionLocksKey] = "{broken";
        check(saveProject(x.file("feel-broken.mgproj"), broken).ok(), "save feel-broken");
        const auto refusedBroken = run("feel-broken.mgproj", "no-feel.mgproj");
        check(refusedBroken.exitCode == 5 && has(refusedBroken.err, "[locks.refused]") && !fs::exists(x.dir / "no-feel.mgproj"),
              "beat-feel refuses when the region locks cannot be read: " + refusedBroken.err);
    }
}

// ---------------- MG-3936: kick-lock ----------------

// song() with a drum track. The kicks play 30 ticks behind beats 1 of bars 3 and 4, so bass notes 8 and 12 move there.
Composition kickSong(const std::vector<Tick>& kicks = {8 * 480 + 30, 12 * 480 + 30}) {
    Composition c = song();
    Track t;
    t.id = c.allocateId();
    t.name = "Drums";
    t.channel = 9;
    t.role = TrackRole::Drums;
    for (const Tick at : kicks) {
        Note n;
        n.id = c.allocateId();
        n.start = at;
        n.duration = 60;
        n.pitch = 36;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

void kickLockCases(const Commands& x) {
    auto args = [](const std::string& in, const std::string& out, std::vector<std::string> more = {}) {
        std::vector<std::string> a{"kick-lock", in, "--bass", "Bass", "--drums", "Drums", "--out", out};
        a.insert(a.end(), more.begin(), more.end());
        return a;
    };
    auto movedOnly = [&](const Composition& before, const std::string& out, const std::string& what) {
        const auto after = loadProject(x.file(out));
        check(after.ok(), what + ": read " + out);
        if (!after.ok()) return;
        const auto &was = before.tracks[0].notes, &now = after->tracks[0].notes;
        check(was.size() == now.size() && now[8].start == was[8].start + 30 && now[12].start == was[12].start + 30, what + ": bass notes 8 and 12 move to the kick");
        check(orch::checkLocksBeforeSaving(before, after.value()).ok(), what + ": everything locked is as before");
    };
    x.save("kick.mgproj", kickSong());
    x.done(args("kick.mgproj", "kick-out.mgproj"), "kick-out.mgproj", "kick-lock without locks");
    movedOnly(kickSong(), "kick-out.mgproj", "kick-lock without locks");

    struct Case {
        const char* name;
        const char* words;
        std::function<void(Composition&)> onIt;     // the lock covers a note that would move
        std::function<void(Composition&)> outside;  // the same kind of lock elsewhere
    };
    auto regionOn = [](Tick from, Tick to) {
        return [=](Composition& c) { check(setRegionLocks(c, {region("rl1", from, to, {c.tracks[0].id}, kRegionNotes)}).ok(), "plant a region lock"); };
    };
    const std::vector<Case> cases{
        {"track", "track 'Bass' is locked (bars 3-4 would change)", [](Composition& c) { c.tracks[0].locked = true; }, [](Composition& c) { c.tracks[1].locked = true; }},
        {"note", "of track 'Bass' in bar 3 is locked", [](Composition& c) { c.tracks[0].notes[8].locked = true; }, [](Composition& c) { c.tracks[0].notes[20].locked = true; }},
        {"section", "section 'Verse' (bars 1-4) is locked", [](Composition& c) { c.sections[0].locked = true; }, [](Composition& c) { c.sections[1].locked = true; }},
        {"region", "region lock rl1 (bars 3-4, reason: approved melody)", regionOn(2 * kBar, 4 * kBar), regionOn(4 * kBar, 6 * kBar)}};
    for (const auto& k : cases) {
        const std::string what = std::string("kick-lock, ") + k.name;
        Composition c = kickSong();
        k.onIt(c);
        const std::string in = std::string("kick-") + k.name + ".mgproj";
        x.save(in, c);
        const std::string songBefore = x.read(in);
        for (const char* out : {"no-kick.mgproj", "no-kick.mid"}) x.refused(args(in, out), k.words, {out}, what + " to " + out);
        x.refused(args(in, "no-kick.mgchart", {"--dialect", "funk"}), k.words, {"no-kick.mgchart"}, what + " to a chart");
        const auto json = x.run(args(in, "no-kick.mgproj", {"--json"}));
        check(json.exitCode == 5 && json.out.empty(), what + ": a refusal prints no JSON: " + json.out);
        x.write("kick-earlier.mgproj", "an earlier output");
        x.refused(args(in, "kick-earlier.mgproj"), k.words, {}, what + " over an earlier output");
        check(x.read("kick-earlier.mgproj") == "an earlier output" && x.read(in) == songBefore, what + ": the input and an earlier output stay");

        Composition free = kickSong();
        k.outside(free);
        const std::string freeIn = std::string("kick-free-") + k.name + ".mgproj", freeOut = std::string("kick-free-") + k.name + "-out.mgproj";
        x.save(freeIn, free);
        x.done(args(freeIn, freeOut), freeOut, what + " elsewhere");
        movedOnly(free, freeOut, what + " elsewhere");
    }
    {  // a free note that would move into locked bars: a kick on beat 1 of bar 5, the bass 20 ticks before it
        Composition c = kickSong({16 * 480});
        c.sections[1].locked = true;
        auto& bass = c.tracks[0].notes;
        bass.erase(bass.begin() + 16);
        bass[15].start = 16 * 480 - 20;
        bass[15].duration = 10;
        x.save("kick-into.mgproj", c);
        x.refused(args("kick-into.mgproj", "no-kick.mgproj"), "section 'Chorus' (bars 5-8) is locked (track 'Bass' would change in bar 5)", {"no-kick.mgproj"}, "kick-lock, a note moves into locked bars");
    }
    {  // the drums are only read; a locked bass on which nothing moves is not refused
        Composition c = kickSong();
        c.tracks[2].locked = true;
        x.save("kick-drums.mgproj", c);
        x.done(args("kick-drums.mgproj", "kick-drums-out.mgproj"), "kick-drums-out.mgproj", "kick-lock with locked drums");
        movedOnly(c, "kick-drums-out.mgproj", "kick-lock with locked drums");
        Composition still = kickSong({8 * 480, 12 * 480});
        still.tracks[0].locked = true;
        x.save("kick-still.mgproj", still);
        x.done(args("kick-still.mgproj", "kick-still-out.mgproj"), "kick-still-out.mgproj", "kick-lock, a locked bass that stays");
    }
    for (const bool moves : {true, false}) {  // region locks that cannot be read
        Composition c = moves ? kickSong() : kickSong({8 * 480});
        c.metadata[kRegionLocksKey] = "{broken";
        x.save("kick-broken.mgproj", c);
        if (moves) x.refused(args("kick-broken.mgproj", "no-kick.mgproj"), "cannot be read, so nothing in it may change", {"no-kick.mgproj"}, "kick-lock, unreadable region locks");
        else x.done(args("kick-broken.mgproj", "kick-broken-out.mgproj"), "kick-broken-out.mgproj", "kick-lock, unreadable region locks and no move");
    }
}

// ---------------- MG-3937: shape, harmonize and restyle ----------------

// ex_cadence_ritardando moves notes in bars 4 and 8 only and leaves every velocity as it is; with --tempo-map it slows bar 8 and
// moves no note. The song has one chord, so the pedal goes down in bar 1 and up at the end; all notes are equally loud, so the
// expression is written once, in bar 1. The locks in bars 5-6 therefore see no changed note and no event.
void shapeCases(const Commands& x) {
    const std::string code = "shape.lock_violation";
    auto args = [](const std::string& in, const std::string& out, std::vector<std::string> more = {}) {
        std::vector<std::string> a{"shape", in, "--track", "Lead", "--strategy", "ex_cadence_ritardando", "--out", out};
        a.insert(a.end(), more.begin(), more.end());
        return a;
    };
    Composition base = song();
    base.chords.resize(1);
    x.save("shape.mgproj", base);
    for (const char* option : {"--tempo-map", "--pedal", "--expression"}) x.done(args("shape.mgproj", "shape-out.mgproj", {option}), "shape-out.mgproj", std::string("shape without locks, ") + option);

    enum Which { Bass = 0, Lead = 1 };
    auto locked = [&](const std::string& name, Which track, Tick from, Tick to, std::uint8_t kinds, const std::function<void(Composition&)>& also = {}) {
        Composition c = base;
        if (also) also(c);
        check(setRegionLocks(c, {region("rl1", from, to, {c.tracks[track].id}, kinds)}).ok(), "plant a region lock for shape");
        x.save(name, c);
        return c;
    };
    auto refused = [&](const std::string& in, const std::vector<std::string>& options, const std::string& words, const std::string& what) {
        const std::string songBefore = x.read(in);
        for (const char* out : {"no-shape.mgproj", "no-shape.mid"}) x.refused(args(in, out, options), words, {out}, "shape, " + what, code);
        check(x.read(in) == songBefore, "shape, " + what + ": the input is unchanged");
    };
    auto accepted = [&](const Composition& before, const std::string& in, const std::vector<std::string>& options, const std::string& what) {
        std::error_code ec;
        fs::remove(x.dir / "shape-ok.mgproj", ec);
        x.done(args(in, "shape-ok.mgproj", options), "shape-ok.mgproj", "shape, " + what);
        const auto after = loadProject(x.file("shape-ok.mgproj"));
        check(after.ok() && orch::checkLocksBeforeSaving(before, after.value()).ok(), "shape, " + what + ": the locked bars are heard as before");
    };
    // The tempo: every track is heard at it, so a lock on another track counts too.
    locked("shape-tempo.mgproj", Bass, 4 * kBar, 8 * kBar, kRegionNotes);
    refused("shape-tempo.mgproj", {"--tempo-map"}, "region lock rl1 (bars 5-8, reason: approved melody) is set (its tempo would change from bar 8)", "a slower tempo in locked bars");
    accepted(locked("shape-tempo-early.mgproj", Bass, 0, 4 * kBar, kRegionNotes), "shape-tempo-early.mgproj", {"--tempo-map"}, "a slower tempo behind the locked bars");
    // Pedal and expression: set in bar 1 and still held in bar 5.
    const Composition controls = locked("shape-controls.mgproj", Lead, 4 * kBar, 6 * kBar, kRegionControls);
    refused("shape-controls.mgproj", {"--pedal"}, "track 'Lead' would enter bar 5 with another sustain pedal", "a pedal held into locked bars");
    refused("shape-controls.mgproj", {"--expression"}, "track 'Lead' would enter bar 5 with another controller 11", "an expression held into locked bars");
    accepted(controls, "shape-controls.mgproj", {}, "no option");
    accepted(locked("shape-other.mgproj", Bass, 4 * kBar, 6 * kBar, kRegionControls), "shape-other.mgproj", {"--pedal", "--expression"}, "pedal and expression with a lock on another track");
    accepted(locked("shape-notes.mgproj", Lead, 4 * kBar, 6 * kBar, kRegionNotes), "shape-notes.mgproj", {"--pedal", "--expression"}, "pedal and expression with a lock on notes only");
    // The run replaces a value that the track had and that is heard in the locked bars.
    locked("shape-old.mgproj", Lead, 4 * kBar, 6 * kBar, kRegionControls, [](Composition& c) { c.tracks[Lead].controls = {{0, ControlType::ControlChange, 11, 30}}; });
    refused("shape-old.mgproj", {"--expression"}, "track 'Lead' would enter bar 5 with another controller 11", "an old expression is replaced");
    // Notes in locked bars, as before this change.
    locked("shape-bar4.mgproj", Lead, 3 * kBar, 4 * kBar, kRegionNotes);
    refused("shape-bar4.mgproj", {}, "track 'Lead' would change in bar 4", "notes in locked bars");
    Composition broken = base;
    broken.metadata[kRegionLocksKey] = "{broken";
    x.save("shape-broken.mgproj", broken);
    refused("shape-broken.mgproj", {}, "cannot be read, so nothing in it may change", "unreadable region locks");
    // The refusals that come first keep their codes.
    Composition track = base, section = base;
    track.tracks[Lead].locked = true;
    section.sections[1].locked = true;
    x.save("shape-track.mgproj", track);
    x.save("shape-section.mgproj", section);
    x.refused(args("shape-track.mgproj", "no-shape.mgproj"), "is locked", {"no-shape.mgproj"}, "shape, locked track", "shape.locked");
    for (const char* option : {"--tempo-map", "--pedal", "--expression"})
        x.refused(args("shape-section.mgproj", "no-shape.mgproj", {option}), "reach into the locked section", {"no-shape.mgproj"}, std::string("shape, locked section, ") + option, "shape.locked_section");
    accepted(section, "shape-section.mgproj", {}, "a locked section and no option");
    x.refused(args("shape-out.mgproj", "no-shape.mgproj", {"--pedal"}), "was already shaped", {"no-shape.mgproj"}, "shape, a second run", "shape.already_shaped");
}

void harmonizeAndRestyleCases(const Commands& x) {
    auto harmonize = [](const std::string& in, const std::string& out) { return std::vector<std::string>{"harmonize", in, "--melody", "Lead", "--out", out}; };
    auto restyle = [](const std::string& in, const std::string& bars, const std::string& out) {
        return std::vector<std::string>{"restyle", in, "--track", "Lead", "--bars", bars, "--ornament", "1", "--seed", "3", "--out", out};
    };
    auto accepted = [&](const Composition& before, const std::vector<std::string>& args, const std::string& what) {
        std::error_code ec;
        fs::remove(x.dir / args.back(), ec);
        x.done(args, args.back(), what);
        const auto after = loadProject(x.file(args.back()));
        check(after.ok() && orch::checkLocksBeforeSaving(before, after.value()).ok(), what + ": the locked material is as before");
    };
    // Notes of every track in bars 5-6 are locked: a new chord track may not play there.
    Composition notes = song();
    check(setRegionLocks(notes, {region("rl1", 4 * kBar, 6 * kBar, {}, kRegionNotes)}).ok(), "plant a region lock on notes");
    x.save("hr-notes.mgproj", notes);
    const std::string songBefore = x.read("hr-notes.mgproj");
    x.refused(harmonize("hr-notes.mgproj", "no-hr.mgproj"), "region lock rl1 (bars 5-6, reason: approved melody) is set (track 'Harmony' would change in bar", {"no-hr.mgproj"},
              "harmonize over locked notes", "harmonize.lock_violation");
    x.refused(restyle("hr-notes.mgproj", "5-6", "no-hr.mgproj"), "region lock rl1 (bars 5-6, reason: approved melody) is set (track 'Lead' would change in bar", {"no-hr.mgproj"},
              "restyle of locked bars", "restyle.lock_violation");
    check(x.read("hr-notes.mgproj") == songBefore, "harmonize and restyle: the input is unchanged");
    accepted(notes, restyle("hr-notes.mgproj", "1-2", "restyle-ok.mgproj"), "restyle of other bars");
    // The melody ends before the locked bars.
    Composition early = notes;
    early.tracks[1].notes.resize(16);
    x.save("hr-early.mgproj", early);
    accepted(early, harmonize("hr-early.mgproj", "harmonize-ok.mgproj"), "harmonize of other bars");
    // Harmonize leaves out locked sections and locked chords; restyle refuses them itself.
    Composition section = song(), track = song(), note = song();
    section.sections[1].locked = true;
    track.tracks[1].locked = true;
    note.tracks[1].notes[17].locked = true;
    x.save("hr-section.mgproj", section);
    x.save("hr-track.mgproj", track);
    x.save("hr-note.mgproj", note);
    accepted(section, harmonize("hr-section.mgproj", "harmonize-ok.mgproj"), "harmonize with a locked section");
    accepted(track, harmonize("hr-track.mgproj", "harmonize-ok.mgproj"), "harmonize under a locked melody");
    accepted(note, harmonize("hr-note.mgproj", "harmonize-ok.mgproj"), "harmonize with a locked note");
    x.refused(restyle("hr-section.mgproj", "5-6", "no-hr.mgproj"), "section 'Chorus' is locked", {"no-hr.mgproj"}, "restyle, locked section", "restyle.locked_section");
    x.refused(restyle("hr-track.mgproj", "1-2", "no-hr.mgproj"), "is locked", {"no-hr.mgproj"}, "restyle, locked track", "restyle.locked");
    x.refused(restyle("hr-note.mgproj", "5-6", "no-hr.mgproj"), "a locked note lies in the selected bars", {"no-hr.mgproj"}, "restyle, locked note", "restyle.locked");
    accepted(section, restyle("hr-section.mgproj", "1-2", "restyle-ok.mgproj"), "restyle beside a locked section");
    accepted(note, restyle("hr-note.mgproj", "1-2", "restyle-ok.mgproj"), "restyle beside a locked note");
}

// ---------------- MG-3936: the list of functions that write a song ----------------

struct Writer {
    std::string file, function;
    bool checkedFirst = false;  // refuseLocked( stands before the first write
};

// The functions of one source that save a project or turn a song into a MIDI file. A function begins at a line that starts in
// the first column and has a bracket; its name is the word before the bracket.
std::vector<Writer> writersIn(const std::string& file, const std::string& source) {
    std::vector<Writer> found;
    std::istringstream lines(source);
    std::string function;
    bool checked = false, listed = false;
    for (std::string line; std::getline(lines, line);) {
        const std::size_t bracket = line.find('(');
        if (!line.empty() && bracket != std::string::npos && !std::strchr(" \t#/}", line[0])) {
            std::size_t from = bracket;
            while (from > 0 && (std::isalnum(static_cast<unsigned char>(line[from - 1])) || line[from - 1] == '_')) --from;
            function = line.substr(from, bracket - from);
            checked = listed = false;
            continue;
        }
        if (has(line, "refuseLocked(")) checked = true;
        if (!listed && (has(line, "saveAny(") || has(line, "saveProject(") || has(line, "projectText(") || has(line, "savePair(") ||
                        has(line, "savePlanAndProject(") || has(line, "compositionToSmf("))) {
            found.push_back({file, function, checked});
            listed = true;
        }
    }
    return found;
}

// What is wrong between the sources and the list, one text each.
std::vector<std::string> writerProblems(const std::vector<Writer>& writers, const std::string& list) {
    static const std::set<std::string> kinds{"checked", "new_song", "unchanged", "helper", "not_kept"};
    std::vector<std::string> problems;
    std::map<std::pair<std::string, std::string>, std::string> kindOf;
    std::istringstream lines(list);
    std::string line, last;
    std::getline(lines, line);
    if (line != "file\tfunction\tkind\treason") problems.push_back("the first line names the columns file, function, kind and reason");
    while (std::getline(lines, line)) {
        std::vector<std::string> cell(1);
        for (const char ch : line)
            if (ch == '\t') cell.emplace_back();
            else cell.back() += ch;
        if (cell.size() != 4) {
            problems.push_back("a line without four columns: " + line);
            continue;
        }
        const std::string name = cell[0] + " " + cell[1], order = cell[0] + "\t" + cell[1];
        if (!last.empty() && order < last) problems.push_back(name + ": out of order");
        last = order;
        if (!kinds.count(cell[2])) problems.push_back(name + ": unknown kind '" + cell[2] + "'");
        if (cell[2] != "checked" && cell[3].empty()) problems.push_back(name + ": no reason");
        if (!kindOf.emplace(std::pair{cell[0], cell[1]}, cell[2]).second) problems.push_back(name + ": listed twice");
    }
    std::set<std::pair<std::string, std::string>> seen;
    for (const auto& w : writers) {
        const std::string name = w.file + " " + w.function;
        seen.insert({w.file, w.function});
        const auto kind = kindOf.find({w.file, w.function});
        if (kind == kindOf.end()) problems.push_back(name + ": writes a song and is not in the list. Call refuseLocked before the first write and add it as checked, or add it with the reason why it needs no check");
        else if (kind->second == "checked" && !w.checkedFirst) problems.push_back(name + ": listed as checked, but refuseLocked does not come before its first write");
    }
    for (const auto& [key, kind] : kindOf)
        if (!seen.count(key)) problems.push_back(key.first + " " + key.second + ": in the list, but writes no song");
    return problems;
}

void writerCases(const fs::path& sources, const fs::path& list) {
    {  // planted sources: each rule fails on its own
        const std::string good = "int cmdA(const Args& a) {\n    if (int rc = refuseLocked(b, c); rc != 0) return rc;\n    return saveAny(o, c);\n}\nstd::string bytesOf(const C& c) {\n    return f(midi::compositionToSmf(c));\n}\nint cmdNone(int x) {\n    return x;\n}\n";
        const std::string late = "int cmdA(const Args& a) {\n    saveProject(o, c);\n    return refuseLocked(b, c);\n}\n";
        const std::string head = "file\tfunction\tkind\treason\n", a = "a.cpp\tcmdA\tchecked\t\n", b = "a.cpp\tbytesOf\thelper\tthe callers are listed\n";
        auto only = [](const std::vector<std::string>& problems, const std::string& words, const std::string& what) {
            check(problems.size() == 1 && has(problems.front(), words), "list of writers, " + what + ": " + std::to_string(problems.size()) + " problem(s)" + (problems.empty() ? "" : ", first: " + problems.front()));
        };
        const auto writers = writersIn("a.cpp", good);
        check(writers.size() == 2 && writerProblems(writers, head + b + a).empty(), "list of writers, a good list");
        only(writerProblems(writers, head + a), "a.cpp bytesOf: writes a song and is not in the list", "a line is missing");
        only(writerProblems(writers, head + b + a + "a.cpp\tcmdGone\tnew_song\tmade here\n"), "a.cpp cmdGone: in the list, but writes no song", "a line too many");
        only(writerProblems(writers, head + "a.cpp\tbytesOf\tother\tthe callers are listed\n" + a), "unknown kind 'other'", "an unknown kind");
        only(writerProblems(writers, head + "a.cpp\tbytesOf\thelper\t\n" + a), "a.cpp bytesOf: no reason", "no reason");
        only(writerProblems(writers, head + a + b), "a.cpp bytesOf: out of order", "out of order");
        only(writerProblems(writersIn("a.cpp", late), head + a), "a.cpp cmdA: listed as checked, but refuseLocked does not come before its first write", "a late check");
        std::string without = good;
        without.erase(without.find("    if (int rc"), without.find("    return saveAny") - without.find("    if (int rc"));
        only(writerProblems(writersIn("a.cpp", without), head + b + a), "a.cpp cmdA: listed as checked", "a check taken out");
    }
    auto readFile = [](const fs::path& p) {
        std::ifstream in(p, std::ios::binary);
        std::stringstream s;
        s << in.rdbuf();
        std::string text = s.str();
        std::erase(text, '\r');
        return text;
    };
    std::vector<Writer> writers;
    for (const auto& entry : fs::recursive_directory_iterator(sources)) {
        if (entry.path().extension() != ".cpp") continue;
        const auto found = writersIn(Commands::pathText(entry.path().lexically_relative(sources).generic_u8string()), readFile(entry.path()));
        writers.insert(writers.end(), found.begin(), found.end());
    }
    check(writers.size() >= 20, "the sources have " + std::to_string(writers.size()) + " functions that write a song; expected at least 20");
    for (const auto& problem : writerProblems(writers, readFile(list))) check(false, "tests/cli/song_writers.tsv: " + problem);
}

// A song with every kind of lock, written unchanged: nothing is refused.
void unchangedCases(const Commands& x) {
    Composition c = song();
    c.tracks[0].locked = true;
    c.tracks[1].notes[3].locked = true;
    c.chords[2].locked = true;
    c.sections[1].locked = true;
    (void)setRegionLocks(c, {region("rl1", 4 * kBar, 6 * kBar)});
    check(saveProject(x.file("locked.mgproj"), c).ok(), "save locked");
    x.done({"midi-export", "locked.mgproj", "--dir", "exported"}, "exported", "midi-export of a locked song");
    const auto r = x.run({"mgl", "decompile", "locked.mgproj", "--out", "locked.mgl"});
    check(!has(r.err, "locks.refused"), "mgl decompile of a locked song is not refused for its locks: " + r.err);
}

}  // namespace

MG_TEST_MAIN_ARGS(locks_before_saving_check, int argc, char** argv) {
    const std::string part = argc > 1 ? argv[1] : "";
    if (part == "function") {
        functionCases();
    } else if (part == "commands" && argc == 4) {
        Commands x{argv[2], pathFromUtf8(argv[3])};
        std::error_code ec;
        fs::remove_all(x.dir, ec);
        fs::create_directories(x.dir, ec);
        pipelineCases(x);
        timingCases(x);
        planCases(x);
        beatFeelCases(x);
        kickLockCases(x);
        shapeCases(x);
        harmonizeAndRestyleCases(x);
        unchangedCases(x);
    } else if (part == "writers" && argc == 4) {
        writerCases(pathFromUtf8(argv[2]), pathFromUtf8(argv[3]));
    } else {
        std::printf("usage: locks_before_saving_check function | commands EXE WORK_DIR | writers SRC_DIR LIST\n");
        return 2;
    }
    if (g_failed) {
        std::printf("locks_before_saving_check: %d check(s) failed\n", g_failed);
        return 1;
    }
    std::printf("locks_before_saving_check: OK\n");
    return 0;
}
