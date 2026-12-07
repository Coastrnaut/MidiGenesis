// MG-918 core.r7_mgl_ablate and core.r7_plan_set: the plan-text rewrites of `studio mgl ablate` and `studio plan set`
// (midigenesis/mgl/plan_rewrite.h) against texts pinned from the Python they replace (scripts/experiments/e02/analysis.py
// statements and REWRITES, e03/analysis.py edit_plan), run once on development, synthetic and planted plans only
// (tests/fixtures/r7/plan/expected/oracle.json; script and classes in specs/918-mg-918-studio-mgl-ablate/equivalence.md).
//   ablate: A1 every plan x five kinds: status, section counts and the written text (sha256 and text) equal E02's;
//           A2 the E02 rewrites that raised (ramp or non-number ENERGY in flat/looped, a 0-bar looped pick) are refused;
//           A3 FOLLOW HARMONY survives no-theme; full is always ablated.
//   set:    S1 every D/S plan x five params x 11 levels and the TENSION x ENERGY grid: the text with probe equals
//           edit_plan's (sha256) and the probe track is named exactly when edit_plan's flag is true; S2 without probe the
//           text is the probe text minus its last line (probe cases) or the same text; S3 --section edits only that
//           section; S4 formatG equals Python f"{v:g}"; S5 changed lines carry 1-based numbers and before/after.
// Usage: r7_plan_check ablate|set <oracle.json> <repo root>
#include "mg_test_main.h"

#include <charconv>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <utility>

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/plan_rewrite.h"

namespace {
using namespace mg;
namespace rw = mg::mgl::rewrite;
namespace fs = std::filesystem;

int failures = 0;
void fail(const std::string& what) {
    if (failures < 80) std::printf("FAIL %s\n", what.c_str());
    ++failures;
}
#define EXPECT(cond, what) do { if (!(cond)) fail(what); } while (0)

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

double num(const std::string& t) {
    double v = 0.0;
    std::from_chars(t.data(), t.data() + t.size(), v);
    return v;
}

void runAblate(const Json& o, const fs::path& root) {
    int checked = 0;
    for (const auto& row : o["ablate"].asArray()) {
        const std::string file = row["file"].asString(), kindName = row["kind"].asString();
        const std::string what = file + " " + kindName;
        const auto kind = rw::ablateKindFromName(kindName);
        EXPECT(kind.has_value(), what + ": kind name");
        if (!kind) continue;
        const auto r = rw::ablate(readFile(root / file), *kind);
        ++checked;
        if (row["status"].asString() == "error") {
            EXPECT(!r.ok(), what + ": E02 raised " + row["error"].asString() + ", the rewrite must be refused");
            continue;
        }
        if (!r.ok()) {
            fail(what + ": refused " + r.error().code);
            continue;
        }
        const auto& a = r.value();
        const bool ablated = row["status"].asString() == "ablated";
        EXPECT(a.ablated == ablated, what + ": status");
        EXPECT(a.sectionsBefore == row["sections_before"].asInt() && a.sectionsAfter == row["sections_after"].asInt(), what + ": section counts");
        if (ablated) {
            EXPECT(sha256Hex(a.text) == row["sha256"].asString(), what + ": text sha256");
            EXPECT(a.text == row["text"].asString(), what + ": text");
        }
        if (*kind == rw::AblateKind::Full) EXPECT(a.ablated, what + ": full is always ablated");
    }
    EXPECT(checked >= 50, "A1 at least 50 plan x kind cases (" + std::to_string(checked) + ")");
    // A3 FOLLOW HARMONY is never removed (reference.mgl has it on BASS, s1 on KEYS)
    // (reference.mgl also has a section named THEME, which stays; the theme MAIN and HOOK references go)
    for (const auto& [f, theme] : {std::pair<const char*, const char*>{"tests/fixtures/mgl/compile/reference.mgl", "THEME MAIN"},
                                   {"tests/fixtures/r7/plan/s1_themes.mgl", "THEME HOOK"}}) {
        const auto r = rw::ablate(readFile(root / f), rw::AblateKind::NoTheme);
        EXPECT(r.ok() && r.value().text.find("FOLLOW HARMONY") != std::string::npos && r.value().text.find(theme) == std::string::npos,
               std::string("A3 no-theme keeps FOLLOW HARMONY and drops ") + theme + " in " + f);
    }
    EXPECT(rw::ablateKindFromName("theme") == std::nullopt && rw::ablateKindFromName("no-theme") == rw::AblateKind::NoTheme, "A kind names");
    const auto bad = rw::ablate(readFile(root / "tests/fixtures/r7/plan/p2_bad_energy.mgl"), rw::AblateKind::Flat);
    EXPECT(!bad.ok() && bad.error().code == "mgl.ablate.energy", "A2 non-number ENERGY code");
    const auto zero = rw::ablate(readFile(root / "tests/fixtures/r7/plan/p1_zero_bars.mgl"), rw::AblateKind::Looped);
    EXPECT(!zero.ok() && zero.error().code == "mgl.ablate.zero_bars", "A2 0-bar looped pick code");
}

void runSet(const Json& o, const fs::path& root) {
    int checked = 0;
    for (const auto& row : o["plan_set"].asArray()) {
        const std::string file = row["file"].asString();
        const auto param = rw::planParamFromName(row["param"].asString());
        EXPECT(param.has_value(), file + ": param name");
        if (!param) continue;
        const std::string text = readFile(root / file);
        rw::PlanSetOptions opt;
        opt.param = *param;
        opt.value = num(row["value"].asString());
        if (row["energy"].isString()) opt.energy = num(row["energy"].asString());
        opt.probe = true;
        const std::string what = file + " " + row["param"].asString() + "=" + row["value"].asString() + (opt.energy ? " energy=" + row["energy"].asString() : "");
        const auto withProbe = rw::planSet(text, opt);
        ++checked;
        EXPECT(sha256Hex(withProbe.text) == row["sha256"].asString(), "S1 " + what + ": text equals edit_plan");
        EXPECT(!withProbe.probeTrack.empty() == row["probe"].asBool(), "S1 " + what + ": probe flag");
        opt.probe = false;
        const auto plain = rw::planSet(text, opt);
        if (row["probe"].asBool()) {
            const std::string t = withProbe.text;
            const auto cut = t.rfind('\n', t.size() - 2);
            EXPECT(plain.text == t.substr(0, cut + 1) && plain.probeTrack.empty(), "S2 " + what + ": no probe line without --probe");
        } else {
            EXPECT(plain.text == withProbe.text, "S2 " + what + ": same text without a probe");
        }
    }
    EXPECT(checked >= 400, "S1 at least 400 plan x param x level cases (" + std::to_string(checked) + ")");
    // S3 --section: only SECTION INTRO of reference.mgl changes
    const std::string ref = readFile(root / "tests/fixtures/mgl/compile/reference.mgl");
    rw::PlanSetOptions s;
    s.param = rw::PlanParam::Energy;
    s.value = 0.6;
    s.section = "INTRO";
    const auto one = rw::planSet(ref, s);
    EXPECT(one.changed.size() == 1 && one.changed[0].before.rfind("SECTION INTRO", 0) == 0 &&
               one.changed[0].after == "SECTION INTRO 8 BARS { TYPE intro; TENSION 0.2; ENERGY 0.6 }",
           "S3 --section edits only SECTION INTRO");
    s.section.reset();
    const auto all = rw::planSet(ref, s);
    EXPECT(all.changed.size() == 2, "S3 without --section both SECTION lines change");
    // S5 line numbers: SECTION INTRO is line 7 of reference.mgl
    EXPECT(!one.changed.empty() && one.changed[0].line == 7, "S5 changed line number is 1-based");
    // S4 formatG
    for (const auto& [k, v] : o["format_g"].asObject()) EXPECT(rw::formatG(num(k)) == v.asString(), "S4 formatG(" + k + ") = " + rw::formatG(num(k)) + " want " + v.asString());
}
}  // namespace

MG_TEST_MAIN_ARGS(r7_plan_check, int argc, char** argv) {
    if (argc < 4) {
        std::printf("usage: r7_plan_check ablate|set <oracle.json> <repo root>\n");
        return 2;
    }
    const std::string mode = argv[1];
    auto o = Json::parse(readFile(argv[2]));
    if (!o.ok()) {
        std::printf("FAIL cannot parse %s\n", argv[2]);
        return 1;
    }
    const fs::path root = argv[3];
    if (mode == "ablate") runAblate(o.value(), root);
    else if (mode == "set") runSet(o.value(), root);
    else {
        std::printf("unknown mode %s\n", mode.c_str());
        return 2;
    }
    if (failures) {
        std::printf("r7_plan_check %s: %d failure(s)\n", mode.c_str(), failures);
        return 1;
    }
    std::printf("r7_plan_check: OK (%s)\n", mode.c_str());
    return 0;
}
