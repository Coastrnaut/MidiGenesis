// MG-1973: mgl.transition_report (specs/1973-mg-1973-mgl-plan-and-diagnostics-system-interact).
//   transition_report_check <tests/fixtures/mgl/mg1973>
// Cases detect, none, one_section, muted, invalid, set and readonly (hashes of every fixture unchanged; 1,000 in-memory
// copies within 60 s). Information only; reads nothing but the fixture folder. Qt-free, offline.
#include "mg_test_main.h"

#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/mgl/transition_report.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
using namespace mg;
namespace fs = std::filesystem;

std::string readText(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

mgl::TransitionEntry entry(const fs::path& fx, const std::string& name) {
    return mgl::transitionEntry(name, readText(fx / name), gen::GeneratorRegistry::builtin());
}

std::map<std::string, std::string> hashes(const fs::path& fx) {
    std::map<std::string, std::string> out;
    for (const auto& e : fs::recursive_directory_iterator(fx))
        if (e.is_regular_file()) out[e.path().generic_string()] = sha256Hex(readText(e.path()));
    return out;
}
}  // namespace

MG_TEST_MAIN_ARGS(transition_report_check, int argc, char** argv) {
    if (argc < 2) {
        std::printf("usage: transition_report_check <tests/fixtures/mgl/mg1973>\n");
        return 2;
    }
    const fs::path fx = argv[1];
    const auto before = hashes(fx);

    // detect: the riser in the verse carries both changes; the song is not "none".
    const auto d = entry(fx, "with_riser.mgl");
    check(d.checked && d.sections == 3 && d.changes.size() == 2, "detect: 3 sections, 2 changes");
    if (d.changes.size() == 2) {
        check(d.changes[0].from == "intro" && d.changes[0].to == "verse" && d.changes[0].engines == std::vector<std::string>{"riser_build"},
              "detect: intro to verse carries riser_build");
        check(d.changes[1].from == "verse" && d.changes[1].to == "chorus" && d.changes[1].engines == std::vector<std::string>{"riser_build"},
              "detect: verse to chorus carries riser_build");
    }
    check(!d.none, "detect: not none");

    // none: three sections, no transition engine.
    const auto n = entry(fx, "none_a.mgl");
    check(n.checked && n.changes.size() == 2 && n.none, "none: none at 2 changes");
    const std::string text = mgl::transitionReportText({n});
    check(text.find("none_a.mgl: no transition at any of its 2 section changes (information)") != std::string::npos, "none: the information line");
    check(text.find("better") == std::string::npos && text.find("quality") == std::string::npos, "none: no quality claim");

    // one_section: no changes, not none, even with a transition engine.
    const auto o = entry(fx, "one_section.mgl");
    check(o.checked && o.sections == 1 && o.changes.empty() && !o.none, "one_section: 0 changes, not none");

    // muted: a muted transition override does not count.
    const auto m = entry(fx, "muted_riser.mgl");
    check(m.checked && m.none, "muted: a muted riser counts as none");

    // invalid: not checked with the first error code; the others are still reported.
    const auto bad = entry(fx, "invalid.mgl");
    check(!bad.checked && bad.code == "mgl.sem.unknown_engine", "invalid: not checked (mgl.sem.unknown_engine)");
    const std::string all = mgl::transitionReportText({d, n, bad});
    check(all.find("invalid.mgl: not checked (mgl.sem.unknown_engine)") != std::string::npos, "invalid: the not-checked line");
    check(all.find("songs 3, with a transition 1, without 1, not checked 1") != std::string::npos, "invalid: the summary");
    const Json j = mgl::transitionReportJson({d, n, bad});
    check(j["schema"].asString() == mgl::kTransitionReportSchema && j["summary"]["notChecked"].asInt() == 1, "json: schema and summary");

    // readonly: 1,000 in-memory copies within 60 s; no fixture changed.
    const std::string src = readText(fx / "with_riser.mgl");
    const auto t0 = std::chrono::steady_clock::now();
    std::vector<mgl::TransitionEntry> many;
    for (int i = 0; i < 1000; ++i) many.push_back(mgl::transitionEntry("copy" + std::to_string(i), src, gen::GeneratorRegistry::builtin()));
    const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::printf("1000 plans: %.2f s\n", secs);
    check(secs < 60.0 && many.size() == 1000 && !many.back().none, "readonly: 1,000 plans within 60 s");
    check(hashes(fx) == before, "readonly: every fixture's SHA-256 is unchanged");

    if (failures) return 1;
    std::printf("transition_report_check: OK\n");
    return 0;
}
