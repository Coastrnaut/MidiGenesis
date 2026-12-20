// MG-1401 Qt-free check (mgl.compile.no_silent_recorded_only): no plan construct is accepted with a note-level report only.
// One planted plan per construct: FOLLOW TRACK, THEME beside ENGINE (track and IN block), FOLLOW HARMONY on an engine track
// naming another harmony and with a mode, a matching FOLLOW HARMONY (realised: no report), VOICING without a chord track, an
// unplaced PHRASE, and GENRE (the one construct left on the mgl.compile.unrealized note). Each warning is mgl.compile.no_effect at
// the construct's path, on compile and on the one plan check (mgl validate, studio editor); the notes equal those of the same
// plan without the construct. Plans are original.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/parser.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
using namespace mg;

const std::string kHead =
    "MGL 1\nKEY C_MAJOR\nTEMPO 100\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\nHARMONY main { C | F | G | C }\nHARMONY other { Am | Dm | E | Am }\n"
    "THEME T { MOTIF C5 E5 G5 E5; RHYTHM 1/4 1/4 1/4 1/4 }\nTRACK BASS { ENGINE bass_octave; ROLE bass; REGISTER C2..C3 }\n";

mgl::CompileResult compileText(const std::string& text) {
    auto parsed = mgl::parseAny(text);
    check(parsed.ok(), "parses: " + text);
    if (!parsed.ok()) return {};
    return mgl::compile(*parsed.document);
}

std::string notesOf(const mgl::CompileResult& r) { return r.composition ? toJson(*r.composition)["tracks"].dump() : std::string("<none>"); }

// The construct plan must compile, carry exactly one diagnostic of `code` with `severity` at `path` (on compile and on
// checkPlan), no mgl.compile.unrealized unless `code` is it, and produce the notes of `without`.
void expectReport(const char* name, const std::string& with, const std::string& without, const std::string& code, mgl::Severity severity,
                  const std::string& path) {
    const auto r = compileText(with);
    check(r.ok(), std::string(name) + ": compiles");
    int hits = 0;
    for (const auto& d : r.diagnostics) {
        if (d.code == code && d.path == path) {
            ++hits;
            check(d.severity == severity, std::string(name) + ": severity of " + code);
            check(!d.message.empty() && (severity == mgl::Severity::Note || !d.hint.empty()), std::string(name) + ": message and hint");
        }
        if (code != "mgl.compile.unrealized") check(d.code != "mgl.compile.unrealized", std::string(name) + ": no unrealized note (" + d.message + ")");
    }
    check(hits == 1, std::string(name) + ": one " + code + " at " + path + " (got " + std::to_string(hits) + ")");
    if (!without.empty()) check(notesOf(r) == notesOf(compileText(without)), std::string(name) + ": notes equal the plan without the construct");
    if (severity == mgl::Severity::Warning) {
        const auto pc = mgl::checkPlan(with);
        bool seen = false;
        for (const auto& d : pc.diagnostics) seen = seen || (d.code == code && d.path == path && d.severity == severity);
        check(seen, std::string(name) + ": the plan check (mgl validate, studio editor) shows the warning");
    }
}

void expectSilent(const char* name, const std::string& with, const std::string& without) {
    const auto r = compileText(with);
    check(r.ok(), std::string(name) + ": compiles");
    for (const auto& d : r.diagnostics)
        check(d.path.rfind("/tracks/1/follow", 0) != 0, std::string(name) + ": no report for a realised FOLLOW (" + d.code + ")");
    check(notesOf(r) == notesOf(compileText(without)), std::string(name) + ": notes equal the plan without the FOLLOW");
}

}  // namespace

MG_TEST_MAIN(no_silent_recorded_only_check) {
    const auto W = mgl::Severity::Warning;
    const std::string arp = "TRACK ARP { ENGINE arp_up; ROLE ARPEGGIO; REGISTER C4..C6 }\n";
    expectReport("follow_track", kHead + "TRACK ARP { ENGINE arp_up; ROLE ARPEGGIO; REGISTER C4..C6; FOLLOW TRACK BASS }\n", kHead + arp,
                 "mgl.compile.no_effect", W, "/tracks/1/follow");
    expectReport("theme_beside_engine", kHead + "TRACK ARP { ENGINE arp_up; ROLE ARPEGGIO; REGISTER C4..C6; THEME T }\n", kHead + arp,
                 "mgl.compile.no_effect", W, "/tracks/1/theme");
    expectReport("in_block_theme_beside_engine",
                 kHead + "TRACK ARP { ENGINE arp_up; ROLE ARPEGGIO; REGISTER C4..C6; IN B { ENGINE arp_up; THEME T } }\n",
                 kHead + "TRACK ARP { ENGINE arp_up; ROLE ARPEGGIO; REGISTER C4..C6; IN B { ENGINE arp_up } }\n", "mgl.compile.no_effect", W,
                 "/tracks/1/overrides/0/theme");
    expectReport("follow_other_harmony", kHead + "TRACK ARP { ENGINE arp_up; ROLE ARPEGGIO; REGISTER C4..C6; FOLLOW HARMONY other }\n", kHead + arp,
                 "mgl.compile.no_effect", W, "/tracks/1/follow");
    expectReport("follow_mode_on_engine", kHead + "TRACK ARP { ENGINE arp_up; ROLE ARPEGGIO; REGISTER C4..C6; FOLLOW HARMONY main SNAP }\n", kHead + arp,
                 "mgl.compile.no_effect", W, "/tracks/1/follow");
    expectSilent("follow_matching_harmony", kHead + "TRACK ARP { ENGINE arp_up; ROLE ARPEGGIO; REGISTER C4..C6; FOLLOW HARMONY main }\n", kHead + arp);
    expectSilent("follow_default_harmony", kHead + "TRACK ARP { ENGINE arp_up; ROLE ARPEGGIO; REGISTER C4..C6; FOLLOW HARMONY }\n", kHead + arp);
    {
        std::string h = kHead;
        const std::string from = "HARMONY other { Am | Dm | E | Am }\n";
        h.replace(h.find(from), from.size(), "HARMONY other { Am | Dm | E | Am; VOICING DROP2 }\n");
        expectReport("voicing_without_chord_track", h, kHead, "mgl.compile.no_effect", W, "/harmonies/1/voicing");
    }
    expectReport("unplaced_phrase", kHead + "PHRASE P { T; T }\n", kHead, "mgl.compile.no_effect", W, "/phrases/0");
    {
        // A track without ROLE or INSTRUMENT takes no GENRE default (MG-3763), so GENRE stays a recorded-only note.
        std::string g = "MGL 1\nGENRE FUNK\n" + kHead.substr(6);
        const std::string role = "ROLE bass; ";
        g.erase(g.find(role), role.size());
        expectReport("genre_recorded", g, "", "mgl.compile.unrealized", mgl::Severity::Note, "/genre");
    }
    std::printf(failures == 0 ? "no_silent_recorded_only_check: OK\n" : "no_silent_recorded_only_check: %d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}

