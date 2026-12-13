// MG-3558: every command that writes a song checks all locks before saving.
// Contract: specs/3558-mg-3558-locks-checked-before-saving/contracts/lock-refusal.md.
//   function       checkLocksBeforeSaving: each kind of lock kept and broken, the words of each part, what else locked
//                  bars protect (controller, bend, program, chord), a lost and an unreadable region lock, many locks.
//   commands EXE   the command line on planted songs: beat-feel keeps; pipeline, mgl patch (with dry run) and
//                  mgl compile --base refuse with exit 5 and leave no file; songs without locks and commands that write
//                  an unchanged song are not refused.
// Usage: mg_core_tests locks_before_saving_check function
//        mg_core_tests locks_before_saving_check commands EXE WORK_DIR
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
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
    check(has(st.error().message, "nothing was saved") && has(st.error().message, "Unlock it first, or leave it out of the change."),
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
            check(refusal(c, at(4 * kBar - 1)).empty(), "locked section: a controller event before it may be added");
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
    void refused(const std::vector<std::string>& args, const std::string& words, const std::vector<std::string>& files, const std::string& what) const {
        const auto r = run(args);
        check(r.exitCode == 5, what + ": exit " + std::to_string(r.exitCode) + ", expected 5; " + r.out + r.err);
        check(has(r.err, "[locks.refused]") && has(r.err, words), what + ": expected '" + words + "', got '" + r.err + "'");
        for (const auto& f : files) check(!fs::exists(dir / f), what + ": " + f + " was written");
    }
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
        planCases(x);
        beatFeelCases(x);
        unchangedCases(x);
    } else {
        std::printf("usage: locks_before_saving_check function | commands EXE WORK_DIR\n");
        return 2;
    }
    if (g_failed) {
        std::printf("locks_before_saving_check: %d check(s) failed\n", g_failed);
        return 1;
    }
    std::printf("locks_before_saving_check: OK\n");
    return 0;
}
