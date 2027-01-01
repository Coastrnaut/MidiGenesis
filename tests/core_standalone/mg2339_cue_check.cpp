// MG-2339 (extends MG-152): a plan that ends exactly on a cue time.
//   ac01 backlog.r8_066.ac01 `CUE 42.5 SECONDS` on intro 4 / verse 8 / chorus 8 at 120 BPM (40 s nominal) makes the
//        exported song end within 1 ms of 42.5 s by one tempo change at the first bar of the last section; earlier
//        times, bar counts and meters stay; unreachable cues are refused with mgl.cue.unreachable; the inspect report
//        lists section times and the fit. The byte identity of a plan without CUE (format, JSON, song.mid, inspect) is
//        asserted against pre-feature hashes by tests/mgl/mg2339_cue.cmake, which runs this check afterwards.
// Planted faults (tasks.md PF-1..PF-3): judged by reading (reads-494-c.md); no log of a run is kept.
// Original inline plans; offline, Qt-free.
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/preview.h"

using namespace mg;
namespace mgl = mg::mgl;

namespace {

int g_failures = 0;
void expect(bool cond, const char* what) {
    if (!cond) {
        std::fprintf(stderr, "FAIL %s\n", what);
        ++g_failures;
    }
}

std::string plan(const std::string& cue, const std::string& extraTempo = "") {
    return "MGL 1\nCOMPOSITION \"Cue fixture\"\nPPQ 480\nKEY C_MAJOR\nTEMPO 120\n" + extraTempo + cue + "METER 4/4\n"
           "SECTION intro 4 BARS { ENERGY 0.3 }\nSECTION verse 8 BARS { ENERGY 0.5 }\nSECTION chorus 8 BARS { ENERGY 0.8 }\n"
           "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE LEAD; REGISTER C5..C6 }\n"
           "TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER E1..E3 }\n";
}

std::vector<std::string> codes(const std::vector<mgl::Diagnostic>& ds) {
    std::vector<std::string> v;
    for (const auto& d : ds)
        if (d.severity == mgl::Severity::Error) v.push_back(d.code);
    return v;
}
bool has(const std::vector<mgl::Diagnostic>& ds, const std::string& code, std::string* message = nullptr) {
    for (const auto& d : ds)
        if (d.code == code) {
            if (message) *message = d.message;
            return true;
        }
    return false;
}

struct Compiled {
    std::vector<mgl::Diagnostic> diagnostics;
    std::optional<Composition> song;  // re-read from the exported song.mid
};
Compiled compileText(const std::string& text) {
    Compiled out;
    auto p = mgl::parseText(text);
    out.diagnostics = p.diagnostics;
    if (!p.ok()) return out;
    auto c = mgl::compile(*p.document);
    out.diagnostics = c.diagnostics;
    if (!c.ok()) return out;
    auto smf = midi::readSmf(midi::writeSmf(midi::compositionToSmf(*c.composition)));
    if (!smf.ok()) return out;
    midi::ImportReport rep;
    auto back = midi::smfToComposition(smf.value(), rep);
    if (back.ok()) out.song = back.value();
    return out;
}
double secondsAtBar(const Composition& c, int scoreBar) { return c.timeMap.tickToSeconds(c.timeMap.barToTick(scoreBar)); }

void ac01() {
    // statement, JSON and format
    {
        auto p = mgl::parseText(plan("CUE 42.5 SECONDS\n"));
        expect(p.ok() && p.document->cueSeconds && std::abs(*p.document->cueSeconds - 42.5) < 1e-12, "parse CUE 42.5 SECONDS");
        auto f = mgl::formatSource(plan("CUE 42.5 SECONDS\n"), mgl::OutputForm::Text);
        expect(f.ok() && f.text->find("TEMPO 120\nCUE 42.5 SECONDS\n") != std::string::npos, "format writes CUE after the tempo lines");
        auto j = mgl::formatSource(plan("CUE 42.5 SECONDS\n"), mgl::OutputForm::Json);
        expect(j.ok() && j.text->find("\"cue_seconds\": 42.5") != std::string::npos, "JSON cue_seconds");
        if (j.ok()) {
            auto back = mgl::loadJson(*j.text);
            expect(back.ok() && back.document->cueSeconds && *back.document->cueSeconds == 42.5, "JSON round trip");
        }
        auto nf = mgl::formatSource(plan(""), mgl::OutputForm::Json);
        expect(nf.ok() && nf.text->find("cue") == std::string::npos, "no CUE: no cue_seconds in JSON");
        auto dup = mgl::parseText(plan("CUE 42.5 SECONDS\nCUE 43 SECONDS\n"));
        expect(!dup.ok() && has(dup.diagnostics, "mgl.parse.duplicate_statement"), "a second CUE is refused");
        auto late = mgl::parseText(plan("") + "CUE 42.5 SECONDS\n");
        expect(!late.ok() && has(late.diagnostics, "mgl.parse.expected"), "a CUE after a SECTION is refused");
        for (const char* bad : {"CUE 0 SECONDS\n", "CUE 3600.5 SECONDS\n", "CUE 42.5005 SECONDS\n"}) {
            auto r = compileText(plan(bad));
            expect(has(r.diagnostics, "mgl.sem.range") && !r.song, "a cue outside 0..3600 or with more than 3 decimals is refused");
        }
    }

    // the fit
    const Compiled base = compileText(plan(""));
    const Compiled cue = compileText(plan("CUE 42.5 SECONDS\n"));
    expect(base.song.has_value() && cue.song.has_value(), "both plans compile and export");
    if (!base.song || !cue.song) return;
    const Composition& a = *base.song;
    const Composition& b = *cue.song;
    const double end = secondsAtBar(b, 20);
    std::printf("ac01 nominal end %.6f s, cue end %.6f s\n", secondsAtBar(a, 20), end);
    expect(std::abs(secondsAtBar(a, 20) - 40.0) < 1e-9, "the plan without CUE ends at 40 s");
    expect(std::abs(end - 42.5) <= 0.001, "song.mid ends within 1 ms of the cue");
    for (int bar = 0; bar <= 12; ++bar)
        expect(a.timeMap.barToTick(bar) == b.timeMap.barToTick(bar) && std::abs(secondsAtBar(a, bar) - secondsAtBar(b, bar)) < 1e-9,
               "earlier sections keep their bar positions and times");
    expect(a.timeMap.barToTick(20) == b.timeMap.barToTick(20), "bar counts unchanged");
    expect(b.timeMap.tempos().size() == a.timeMap.tempos().size() + 1, "exactly one tempo change added");
    bool atBar13 = false;
    for (const auto& t : b.timeMap.tempos())
        if (t.tick == b.timeMap.barToTick(12)) atBar13 = std::abs(t.bpm() - 120.0 * 16.0 / 18.5) < 0.01;
    expect(atBar13, "the fit tempo (103.784 BPM) starts at bar 13, the chorus");

    // refusals
    for (const char* bad : {"CUE 60 SECONDS\n", "CUE 20 SECONDS\n"}) {
        auto r = compileText(plan(bad));
        std::string msg;
        expect(!r.song && has(r.diagnostics, "mgl.cue.unreachable", &msg), "an unreachable cue is refused with mgl.cue.unreachable");
        std::printf("ac01 refusal: %s\n", msg.c_str());
        if (std::string(bad).rfind("CUE 60", 0) == 0)
            expect(msg.find("the cue needs 53.333 BPM from bar 13") != std::string::npos && msg.find("18 bars in 'chorus' would fit") != std::string::npos,
                   "the refusal names the tempo and a bar count");
        else
            expect(msg.find("comes before the last section 'chorus' starts (24.000 s)") != std::string::npos, "the refusal names the late start");
    }

    // the bar count in the refusal is one that compiles; where none does, the refusal says so (FR-003)
    {
        auto shortPlan = [](const std::string& cueLine, int bars, const std::string& tempo = "") {
            return "MGL 1\nTEMPO 120\n" + tempo + cueLine + "SECTION intro 4 BARS\nSECTION tail " + std::to_string(bars) + " BARS\n";
        };
        struct Case {
            const char* cue;
            int bars;
            const char* tempo;
            int fits;  // 0: none
        };
        // One bar lasts 2 s. 2.8 s are 1 bar at 86 or 2 at 171 BPM, 1 s is 1 bar at 240 BPM: none fits. 6 s are 3 bars at 120 BPM.
        // With TEMPO 60 from bar 6 the tail has 2 s before the change and 4 s for each bar after it: 6 s are 2 bars.
        for (const Case& c : {Case{"CUE 10.8 SECONDS\n", 1, "", 0}, Case{"CUE 9 SECONDS\n", 1, "", 0}, Case{"CUE 14 SECONDS\n", 1, "", 3},
                              Case{"CUE 14 SECONDS\n", 4, "TEMPO 60 AT BAR 6\n", 2}}) {
            const auto r = compileText(shortPlan(c.cue, c.bars, c.tempo));
            std::string msg;
            expect(!r.song && has(r.diagnostics, "mgl.cue.unreachable", &msg), "a cue that this tail can't reach is refused");
            std::printf("ac01 short tail: %s\n", msg.c_str());
            const std::string want = c.fits ? "; " + std::to_string(c.fits) + " bars in 'tail' would fit" : std::string("; no bar count of 'tail' would fit");
            expect(msg.size() >= want.size() && msg.compare(msg.size() - want.size(), want.size(), want) == 0, "the refusal names a bar count only if it fits");
            for (int n = 1; n <= 6; ++n) {
                if (*c.tempo && n < 2) continue;  // the change at bar 6 needs a second bar
                const auto fit = compileText(shortPlan(c.cue, n, c.tempo));
                const std::vector<mgl::Diagnostic>& ds = fit.diagnostics;
                expect(c.fits != n || !has(ds, "mgl.cue.unreachable"), "the bar count it names compiles");
                expect(c.fits != 0 || has(ds, "mgl.cue.unreachable"), "where it names none, none compiles");
            }
        }
    }

    // a tempo change inside the last section: only the span before it is rescaled
    {
        const std::string inner = "TEMPO 100 AT BAR 17\n";  // chorus bars 13..16 at 120, 17..20 at 100 (9.6 s)
        const Compiled nb = compileText(plan("", inner));
        const Compiled nc = compileText(plan("CUE 43 SECONDS\n", inner));
        expect(nb.song && nc.song, "inner-tempo plans compile");
        if (nb.song && nc.song) {
            std::printf("ac01 inner: nominal %.6f s, cue end %.6f s\n", secondsAtBar(*nb.song, 20), secondsAtBar(*nc.song, 20));
            expect(std::abs(secondsAtBar(*nc.song, 20) - 43.0) <= 0.001, "inner tempo: ends on the cue");
            expect(std::abs((secondsAtBar(*nc.song, 20) - secondsAtBar(*nc.song, 16)) - (secondsAtBar(*nb.song, 20) - secondsAtBar(*nb.song, 16))) < 1e-9,
                   "inner tempo: the span after the change is unchanged");
        }
        auto r = compileText(plan("CUE 42.5 SECONDS\n", "TEMPO 40 AT BAR 15\n"));  // bars 15..20 at 40 BPM take 36 s
        expect(!r.song && has(r.diagnostics, "mgl.cue.unreachable"), "inner tempo that makes the fit impossible is refused");
    }

    // inspect
    {
        auto p = mgl::parseText(plan("CUE 42.5 SECONDS\n"));
        auto rep = mgl::previewCompile(*p.document);
        expect(rep.ok && rep.cue.has_value() && rep.sectionTimes.size() == 3, "inspect: cue object and section times");
        if (rep.cue && rep.sectionTimes.size() == 3) {
            expect(rep.cue->bar == 13 && std::abs(rep.cue->seconds - 42.5) < 1e-12 && std::abs(rep.cue->endSeconds - 42.5) <= 0.001, "inspect: cue fields");
            expect(std::abs(rep.cue->tempoBpm - 103.784) < 0.001, "inspect: fit tempo");
            expect(rep.sectionTimes[2].name == "chorus" && std::abs(rep.sectionTimes[2].startSeconds - 24.0) < 1e-9 &&
                       std::abs(rep.sectionTimes[2].endSeconds - 42.5) <= 0.001,
                   "inspect: the chorus runs from 24 s to the cue");
        }
        auto n = mgl::parseText(plan(""));
        auto nrep = mgl::previewCompile(*n.document);
        expect(!nrep.cue && nrep.sectionTimes.empty(), "inspect without CUE: unchanged report");
    }
    (void)&codes;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg2339_cue_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode != "ac01") {
        std::fprintf(stderr, "usage: mg2339_cue_check ac01\n");
        return 2;
    }
    ac01();
    if (g_failures) {
        std::fprintf(stderr, "mg2339_cue_check: %d failure(s)\n", g_failures);
        return 1;
    }
    std::printf("mg2339_cue_check: OK\n");
    return 0;
}
