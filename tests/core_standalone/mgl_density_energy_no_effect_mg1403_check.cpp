// MG-1403 (AC-5, specs/1403-mg-1403-mgl-plan-and-diagnostics-musician-guard-part-2): a DENSITY or section ENERGY that
// cannot change a note is warned as having no effect, in validate (lint.directive.no_effect) and compile
// (mgl.compile.no_effect), naming the directive and the section; the notes equal those of the plan without it. Plans
// whose directives act get no such warning. Qt-free, offline.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <optional>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/lint.h"
#include "midigenesis/mgl/parser.h"

using namespace mg;
using namespace mg::mgl;

namespace {

int g_failures = 0;
void expect(bool ok, const std::string& what) {
    if (!ok) {
        ++g_failures;
        std::fprintf(stderr, "FAIL %s\n", what.c_str());
    }
}

const std::string kHead =
    "MGL 1\nKEY C_MAJOR\nTEMPO 110\n"
    "SECTION VERSE 4 BARS { HARMONY h }\nSECTION CHORUS 4 BARS { HARMONY h }\n"
    "HARMONY h { C | F | G | C }\n"
    "THEME HOOK { MOTIF C5 D5 E5 G5; RHYTHM 1/4 1/4 1/4 1/4 }\n";

std::optional<Document> parse(const std::string& text) {
    auto r = parseAny(text);
    if (!r.ok()) {
        for (const auto& d : r.diagnostics) std::fprintf(stderr, "%s\n", formatDiagnostic(d).c_str());
        return std::nullopt;
    }
    return *r.document;
}

std::vector<LintFinding> lintNoEffect(const std::string& text) {
    std::vector<LintFinding> out;
    auto d = parse(text);
    if (!d) return out;
    for (const auto& f : lintPlan(*d).findings)
        if (f.rule == "lint.directive.no_effect") out.push_back(f);
    return out;
}

struct Compiled {
    bool ok = false;
    std::vector<Diagnostic> noEffect;
    std::vector<std::tuple<std::string, Tick, Tick, int, int>> notes;
};

Compiled compileText(const std::string& text) {
    Compiled c;
    auto d = parse(text);
    if (!d) return c;
    CompileOptions o;
    o.seed = 7;
    auto r = compile(*d, o);
    if (!r.ok()) {
        for (const auto& x : r.diagnostics) std::fprintf(stderr, "%s\n", formatDiagnostic(x).c_str());
        return c;
    }
    c.ok = true;
    for (const auto& x : r.diagnostics)
        if (x.code == "mgl.compile.no_effect") c.noEffect.push_back(x);
    for (const auto& t : r.composition->tracks)
        for (const auto& n : t.notes) c.notes.emplace_back(t.name, n.start, n.duration, n.pitch, n.velocity);
    std::sort(c.notes.begin(), c.notes.end());
    return c;
}

bool has(const std::string& s, const std::string& part) { return s.find(part) != std::string::npos; }

// One dead directive: validate and compile give exactly one matching warning at `path`, and the plan without the
// directive (`withoutDirective`) compiles to the same notes.
void dead(const std::string& name, const std::string& plan, const std::string& withoutDirective, const std::string& path,
          const std::vector<std::string>& parts) {
    const auto lint = lintNoEffect(plan);
    std::size_t hits = 0;
    for (const auto& f : lint) {
        bool all = f.path == path;
        for (const auto& p : parts) all = all && has(f.message, p);
        if (all) ++hits;
    }
    expect(hits == 1, name + ": one lint.directive.no_effect warning at " + path + " (got " + std::to_string(hits) + " of " +
                          std::to_string(lint.size()) + (lint.empty() ? std::string() : ": " + lint.front().path + " " + lint.front().message) + ")");
    const auto with = compileText(plan);
    const auto without = compileText(withoutDirective);
    expect(with.ok && without.ok, name + ": both plans compile");
    std::size_t compileHits = 0;
    for (const auto& d : with.noEffect)
        if (d.path == path) ++compileHits;
    expect(compileHits == 1, name + ": one mgl.compile.no_effect warning at " + path);
    expect(with.ok && with.notes == without.notes, name + ": the notes equal those of the plan without the directive");
    std::printf("%s: warned at %s\n", name.c_str(), path.c_str());
}

}  // namespace

MG_TEST_MAIN(mgl_density_energy_no_effect_mg1403_check) {
    const std::string bass = "TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER C2..C3 }\n";

    // US1: track DENSITY on a track that plays only a theme
    dead("theme-only track DENSITY", kHead + bass + "TRACK LEAD { THEME HOOK; ROLE LEAD; REGISTER C4..C6; DENSITY 0.5 }\n",
         kHead + bass + "TRACK LEAD { THEME HOOK; ROLE LEAD; REGISTER C4..C6 }\n", "/tracks/1/density",
         {"track LEAD: DENSITY has no effect", "no section of the track plays ENGINE material"});
    // US1: track DENSITY whose every ENGINE section sets its own DENSITY
    dead("all-overridden track DENSITY",
         kHead + "TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER C2..C3; DENSITY 0.3; IN VERSE { DENSITY 0.6 }; IN CHORUS { DENSITY 0.8 } }\n",
         kHead + "TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER C2..C3; IN VERSE { DENSITY 0.6 }; IN CHORUS { DENSITY 0.8 } }\n",
         "/tracks/0/density", {"track BASS: DENSITY has no effect", "every ENGINE section of the track sets its own DENSITY"});
    // An IN override on a section the track does not play is already the error mgl.arr.inactive_section (no new rule).
    {
        auto d = parse(kHead + "TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER C2..C3; SECTIONS VERSE; IN CHORUS { DENSITY 0.5 } }\n");
        bool refused = false;
        if (d)
            for (const auto& x : compile(*d).diagnostics) refused = refused || x.code == "mgl.arr.inactive_section";
        expect(refused, "IN DENSITY on a section the track does not play is refused by mgl.arr.inactive_section");
    }
    // US1: IN DENSITY on a muted section
    dead("IN DENSITY muted", kHead + "TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER C2..C3; IN CHORUS { MUTE; DENSITY 0.5 } }\n",
         kHead + "TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER C2..C3; IN CHORUS { MUTE } }\n", "/tracks/0/overrides/0/density",
         {"track BASS in CHORUS: DENSITY has no effect", "is muted"});
    // US1: IN DENSITY on a theme section of a drum track (the AC-5 drum case)
    dead("drum IN DENSITY on a theme section",
         kHead + bass + "TRACK DRUMS { ENGINE drums_four_on_floor; ROLE DRUMS; IN CHORUS { THEME HOOK; DENSITY 0.5 } }\n",
         kHead + bass + "TRACK DRUMS { ENGINE drums_four_on_floor; ROLE DRUMS; IN CHORUS { THEME HOOK } }\n", "/tracks/1/overrides/0/density",
         {"track DRUMS in CHORUS: DENSITY has no effect", "plays a theme, not an ENGINE"});
    // US2: ENERGY on a section that nothing plays
    const std::string withBreak = "MGL 1\nKEY C_MAJOR\nTEMPO 110\nSECTION VERSE 4 BARS { HARMONY h }\nSECTION BREAK 2 BARS { HARMONY h; ENERGY 0.9 }\n"
                                  "HARMONY h { C | F | G | C }\n";
    const std::string withBreakNeutral = "MGL 1\nKEY C_MAJOR\nTEMPO 110\nSECTION VERSE 4 BARS { HARMONY h }\nSECTION BREAK 2 BARS { HARMONY h }\n"
                                         "HARMONY h { C | F | G | C }\n";
    const std::string verseOnly = "TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER C2..C3; SECTIONS VERSE }\n";
    dead("silent-section ENERGY", withBreak + verseOnly, withBreakNeutral + verseOnly, "/sections/1/energy",
         {"section BREAK: ENERGY has no effect", "no track plays the section"});

    // US2: neutral ENERGY and a PATCH note in the section are not warned
    {
        const std::string neutral = "MGL 1\nKEY C_MAJOR\nTEMPO 110\nSECTION VERSE 4 BARS { HARMONY h }\nSECTION BREAK 2 BARS { HARMONY h; ENERGY 0.5 }\n"
                                    "HARMONY h { C | F | G | C }\n" + verseOnly;
        expect(lintNoEffect(neutral).empty(), "neutral ENERGY 0.5 on a silent section: no warning");
        const std::string patched = withBreak + verseOnly + "PATCH TRACK BASS BARS 5..5 { NOTE C3 AT BAR 5 LENGTH 1/4 VELOCITY 80 }\n";
        const auto lint = lintNoEffect(patched);
        expect(std::none_of(lint.begin(), lint.end(), [](const LintFinding& f) { return f.path == "/sections/1/energy"; }),
               "ENERGY on a section with a PATCH note: no warning");
    }
    // US3: acting directives give no no-effect warning
    {
        const std::string acting = kHead +
                                   "SECTION BRIDGE 2 BARS { HARMONY h; ENERGY 0.8 }\n"
                                   "TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER C2..C3; DENSITY 0.6; IN CHORUS { DENSITY 0.9 } }\n"
                                   "TRACK DRUMS { ENGINE drums_four_on_floor; ROLE DRUMS; IN VERSE { DENSITY 0.7 } }\n";
        const auto lint = lintNoEffect(acting);
        expect(lint.empty(), "acting DENSITY, IN DENSITY and ENERGY: no no-effect warning" +
                                 (lint.empty() ? std::string() : " (" + lint.front().path + ": " + lint.front().message + ")"));
        const auto c = compileText(acting);
        expect(c.ok && c.noEffect.empty(), "acting directives: no mgl.compile.no_effect");
    }

    if (g_failures) {
        std::printf("mgl_density_energy_no_effect_mg1403_check: %d failure(s)\n", g_failures);
        return 1;
    }
    std::printf("mgl_density_energy_no_effect_mg1403_check: OK\n");
    return 0;
}
