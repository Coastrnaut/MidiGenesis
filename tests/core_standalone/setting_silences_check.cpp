// MG-4183 Qt-free check: a setting that leaves a part without notes is named (specs/4183-mg-4183-setting-that-silences-a-part).
// Each mode prints "setting_silences_check: OK" or "N failures".
//   named    US1/US4: DENSITY 0 (track and IN override) named by compile and by checkPlan (the check of mgl validate, MCP
//            mgl_validate and the studio) with the same text and the track's line; ARRANGE ENERGY thinning and DENSITY 0.01
//            named by compile only, with the engine's count
//   same     US2: the note is a note; the plan compiles, and its notes are those of the same plan with the silent cells
//            muted (no note of any track moves); a plan without a silenced cell has the diagnostics of the same plan
//            compiled without this check
//   rest     US3: MUTE, not in SECTIONS, rested by ARRANGE ENERGY, a THEME cell, an engine that writes nothing under a
//            DENSITY above 0, a section where a PATCH adds a note to the track: no note; DENSITY 0 is named whatever the engine writes (FR-002), on both surfaces alike
//   planted  the planted fault (today's silence: the notes filtered out) fails the named checks
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/silent_cells.h"

namespace {
using namespace mg;
int failures = 0;
bool quiet = false;
void check(bool ok, const std::string& what) {
    if (ok) return;
    if (!quiet) std::printf("FAIL %s\n", what.c_str());
    ++failures;
}

using Diags = std::vector<mgl::Diagnostic>;
using Filter = std::function<Diags(Diags)>;
const Filter asIs = [](Diags d) { return d; };
const Filter silent = [](Diags d) {  // the planted fault: today's compile, which names nothing
    std::erase_if(d, [](const mgl::Diagnostic& x) { return x.code == mgl::kSettingSilencesCode; });
    return d;
};

struct Compiled {
    std::optional<Composition> song;
    Diags diags;
};
Compiled compileText(const std::string& text, const Filter& f = asIs) {
    Compiled out;
    auto p = mgl::parseText(text);
    if (!p.document) {
        for (const auto& d : p.diagnostics) std::printf("parse: %s %s\n", d.code.c_str(), d.message.c_str());
        return out;
    }
    auto r = mgl::compile(*p.document);
    for (const auto& d : r.diagnostics)
        if (d.severity == mgl::Severity::Error) std::printf("compile: %s %s\n", d.code.c_str(), d.message.c_str());
    out.song = r.composition;
    out.diags = f(r.diagnostics);
    return out;
}
Diags validated(const std::string& text, const Filter& f = asIs) { return f(mgl::checkPlan(text).diagnostics); }

std::vector<const mgl::Diagnostic*> named(const Diags& ds) {
    std::vector<const mgl::Diagnostic*> out;
    for (const auto& d : ds)
        if (d.code == mgl::kSettingSilencesCode) out.push_back(&d);
    return out;
}
const Track* trackOf(const Composition& c, const std::string& name) {
    for (const auto& t : c.tracks)
        if (t.name == name) return &t;
    return nullptr;
}

const std::string kHead =
    "MGL 1\nKEY C_MAJOR\nTEMPO 100\nMETER 4/4\nSECTION VERSE 4 BARS { HARMONY h }\nSECTION CHORUS 4 BARS { HARMONY h }\n"
    "HARMONY h { C | Am | F | G }\n";
const std::string kLead = "TRACK LEAD { ENGINE arp_up; ROLE lead; REGISTER C4..C6 }\n";
// The BASS line is line 8 of every plan below.
const std::string kTrackDensity0 = kHead + "TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2; DENSITY 0 }\n" + kLead;
const std::string kChorusDensity0 = kHead + "TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2; IN CHORUS { DENSITY 0 } }\n" + kLead;
// ARRANGE ENERGY: a one-bar section with one chord and ENERGY 0.45 keeps 0.94 of the pad's onsets, so its single onset goes.
const std::string kEnergyThin =
    "MGL 1\nARRANGE ENERGY\nKEY C_MAJOR\nTEMPO 100\nMETER 4/4\nSECTION A 1 BAR { HARMONY h; ENERGY 0.45 }\nHARMONY h { C }\n"
    "TRACK PAD { ENGINE pad_voice_led; ROLE PAD }\n" + kLead;

// US1 and US4.
void namedCells(const Filter& f) {
    for (const auto& [text, sections] : std::vector<std::pair<std::string, std::vector<std::string>>>{
             {kTrackDensity0, {"VERSE", "CHORUS"}}, {kChorusDensity0, {"CHORUS"}}}) {
        const auto c = compileText(text, f);
        const auto v = validated(text, f);
        check(c.song.has_value(), "the plan compiles");
        const auto cn = named(c.diags), vn = named(v);
        check(cn.size() == sections.size() && vn.size() == sections.size(),
              "compile names " + std::to_string(cn.size()) + " and validate " + std::to_string(vn.size()) + " cells, want " + std::to_string(sections.size()));
        for (std::size_t i = 0; i < std::min({cn.size(), vn.size(), sections.size()}); ++i) {
            const std::string want = "track BASS in section " + sections[i] + ": DENSITY 0 leaves it without notes";
            check(cn[i]->message == want, "compile text: '" + cn[i]->message + "', want '" + want + "'");
            check(vn[i]->message == cn[i]->message && vn[i]->hint == cn[i]->hint, "validate gives the same text as compile");  // US4
            check(cn[i]->location.line == 8 && vn[i]->location.line == 8, "the note points at the BASS line 8, got " + std::to_string(cn[i]->location.line));
            check(cn[i]->severity == mgl::Severity::Note, "the note is a note");
        }
        if (c.song)
            if (const Track* bass = trackOf(*c.song, "BASS"))
                check(sections.size() == 1 || bass->notes.empty(), "DENSITY 0 on the track leaves BASS empty, as today");
    }
    const auto e = compileText(kEnergyThin, f);
    check(e.song.has_value(), "the ARRANGE ENERGY plan compiles");
    const Track* pad = e.song ? trackOf(*e.song, "PAD") : nullptr;
    check(pad && pad->notes.empty(), "the test plan's pad is thinned away (fixture)");
    const auto en = named(e.diags);
    check(en.size() == 1 && en[0]->message.rfind("track PAD in section A: ARRANGE ENERGY 0.45 leaves it without notes (the engine wrote ", 0) == 0,
          "compile names the pad thinned by ARRANGE ENERGY: " + (en.empty() ? std::string("nothing") : en[0]->message));
    check(en.size() == 1 && en[0]->hint == "give the section ENERGY 0.5 or more, or MUTE the track in this section if it is meant to rest",
          "the ENERGY case names ENERGY as the way out, not DENSITY: " + (en.empty() ? std::string("nothing") : en[0]->hint));
    check(named(validated(kEnergyThin, f)).empty(), "validate runs no engine, so it does not name the ENERGY case");
    // A DENSITY above 0 that keeps no note: 0.01 of the bass's notes in a section (fewer than 100) is none.
    const std::string small = kHead + "TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2; DENSITY 0.01 }\n" + kLead;
    const auto s = compileText(small, f);
    const Track* bass = s.song ? trackOf(*s.song, "BASS") : nullptr;
    check(bass && bass->notes.empty(), "DENSITY 0.01 leaves the test plan's bass without notes (fixture)");
    const auto sn = named(s.diags);
    check(sn.size() == 2, "compile names the DENSITY 0.01 bass in " + std::to_string(sn.size()) + " sections, want 2");
    for (std::size_t i = 0; i < sn.size() && i < 2; ++i) {
        const std::string want = std::string("track BASS in section ") + (i == 0 ? "VERSE" : "CHORUS") + ": DENSITY 0.01 leaves it without notes (the engine wrote ";
        check(sn[i]->message.rfind(want, 0) == 0 && sn[i]->message.back() == ')' && sn[i]->location.line == 8 && sn[i]->severity == mgl::Severity::Note,
              "compile text for DENSITY 0.01: '" + sn[i]->message + "'");
        check(sn[i]->message.find("(the engine wrote 0)") == std::string::npos, "the count is what the engine wrote, above 0");
    }
    check(named(validated(small, f)).empty(), "validate runs no engine, so it does not name the DENSITY 0.01 case");
}

// US2: nothing else changes.
void same() {
    const auto c = compileText(kTrackDensity0);
    const std::string muted = kHead + "TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2; IN VERSE { MUTE }; IN CHORUS { MUTE } }\n" + kLead;
    const auto m = compileText(muted);
    check(c.song && m.song, "both plans compile (the value stays allowed, the exit code stays 0)");
    if (c.song && m.song) {
        const Track *a = trackOf(*c.song, "LEAD"), *b = trackOf(*m.song, "LEAD");
        check(a && b && a->notes == b->notes, "the other track's notes are those of the plan with BASS muted");
        const Track* bass = trackOf(*c.song, "BASS");
        check(bass && bass->notes.empty(), "BASS stays without notes");
    }
    for (const auto* d : named(c.diags)) check(d->severity == mgl::Severity::Note, "never a warning or an error");
    const std::string plain = kHead + "TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2; DENSITY 0.8 }\n" + kLead;
    const auto p = compileText(plain);
    check(p.song && named(p.diags).empty() && named(validated(plain)).empty(), "a plan without a silenced cell gets no note");
    check(p.diags.size() == silent(p.diags).size(), "its diagnostics are those without this check");
}

// US3: a part meant to rest.
void rest() {
    const std::vector<std::pair<std::string, std::string>> plans = {
        {"MUTE in the verse", kHead + "TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2; DENSITY 0; IN VERSE { MUTE } }\n" + kLead},
        {"not in SECTIONS", kHead + "TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2; DENSITY 0; SECTIONS CHORUS }\n" + kLead},
        {"rested by ARRANGE ENERGY",
         "MGL 1\nARRANGE ENERGY\nKEY C_MAJOR\nTEMPO 100\nSECTION A 4 BARS { ENERGY 0.2 }\nHARMONY main { I | IV | V | I }\n"
         "TRACK PAD { ENGINE pad_voice_led; ROLE PAD; DENSITY 0 }\n" + kLead},
        {"a THEME cell", kHead + "THEME T { MOTIF C5 E5 G5 E5; RHYTHM 1/4 1/4 1/4 1/4 }\nTRACK MEL { ROLE lead; THEME T; DENSITY 0 }\n" + kLead},
    };
    for (const auto& [what, text] : plans) {
        const auto c = compileText(text);
        check(c.song.has_value(), what + ": compiles");
        // MUTE and SECTIONS: only the chorus plays, so one note at most (the chorus); the others name nothing.
        const std::size_t want = what == "MUTE in the verse" || what == "not in SECTIONS" ? 1 : 0;
        const auto cn = named(c.diags), vn = named(validated(text));
        check(cn.size() == want && vn.size() == want, what + ": " + std::to_string(cn.size()) + " named, want " + std::to_string(want));
        for (const auto* d : cn) check(d->message.find("section CHORUS") != std::string::npos, what + ": only the chorus is named");
    }
    // A PATCH that adds a note to the track in the verse: that part isn't silent, so only the chorus is named. DENSITY 0 on both
    // surfaces, DENSITY 0.01 by compile (validate runs no engine).
    for (const std::string density : {"0", "0.01"}) {
        const std::string text = kHead + "TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2; DENSITY " + density + " }\n" + kLead +
                                 "PATCH TRACK BASS BAR 1 { NOTE A1 AT BAR 1 LENGTH 1/4 }\n";
        const auto c = compileText(text);
        const Diags v = validated(text);
        const Track* bass = c.song ? trackOf(*c.song, "BASS") : nullptr;
        check(bass && bass->notes.size() == 1, "DENSITY " + density + " with a PATCH note: the bass has that one note (fixture)");
        const auto cn = named(c.diags), vn = named(v);
        check(cn.size() == 1 && cn[0]->message.find("section CHORUS") != std::string::npos,
              "DENSITY " + density + " with a PATCH note in the verse: compile names " + std::to_string(cn.size()) + " cells, want the chorus only");
        check(vn.size() == (density == "0" ? 1u : 0u), "DENSITY " + density + " with a PATCH note: validate names " + std::to_string(vn.size()) + " cells");
    }
    // An engine that writes nothing in a section is not silenced by its setting: no note whatever DENSITY says.
    // call_response needs room for a call and its answer: in a section of one bar it writes no note.
    const std::string shortHead = "MGL 1\nKEY C_MAJOR\nTEMPO 100\nMETER 4/4\nSECTION VERSE 1 BARS { HARMONY h }\nSECTION CHORUS 1 BARS { HARMONY h }\n"
                                  "HARMONY h { C }\n";
    const std::string quietEngine = shortHead + "TRACK LINE { ENGINE call_response; ROLE LEAD; REGISTER C5..C6; DENSITY 0.5 }\n" + kLead;
    const std::string fullEngine = shortHead + "TRACK LINE { ENGINE call_response; ROLE LEAD; REGISTER C5..C6 }\n" + kLead;
    const auto full = compileText(fullEngine);
    const Track* line = full.song ? trackOf(*full.song, "LINE") : nullptr;
    check(line && line->notes.empty(), "the test engine writes nothing in one bar (fixture)");
    const auto quiet05 = compileText(quietEngine);
    check(quiet05.song && named(quiet05.diags).empty(), "an engine that writes nothing is not named");
    // FR-002 over FR-004: DENSITY 0 is the setting known without the engine, so it is named even when the engine would write nothing,
    // and compile and validate agree.
    const std::string quietZero = shortHead + "TRACK LINE { ENGINE call_response; ROLE LEAD; REGISTER C5..C6; DENSITY 0 }\n" + kLead;
    const auto quietCompiled = compileText(quietZero);
    const Diags quietValidated = validated(quietZero);
    const auto qc = named(quietCompiled.diags), qv = named(quietValidated);
    check(qc.size() == 2 && qv.size() == 2, "DENSITY 0 on an engine that writes nothing: compile names " + std::to_string(qc.size()) +
                                                " and validate " + std::to_string(qv.size()) + " cells, want 2 and 2");
    for (const auto* d : qc) check(d->message.find("(the engine wrote") == std::string::npos, "DENSITY 0 carries no count: " + d->message);
}

void runPlanted() {
    const int before = failures;
    quiet = true;
    namedCells(silent);
    quiet = false;
    const int caught = failures - before;
    failures = before;
    std::printf("planted silent: %d failing checks\n", caught);
    if (caught == 0) {
        std::printf("FAIL planted fault not caught: silent\n");
        ++failures;
    }
}
}  // namespace

MG_TEST_MAIN_ARGS(setting_silences_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "named";
    if (mode == "named") namedCells(asIs);
    else if (mode == "same") same();
    else if (mode == "rest") rest();
    else if (mode == "planted") runPlanted();
    else {
        std::printf("setting_silences_check: unknown mode %s\n", mode.c_str());
        return 2;
    }
    if (failures) { std::printf("setting_silences_check: %d failures\n", failures); return 1; }
    std::printf("setting_silences_check: OK\n");
    return 0;
}
