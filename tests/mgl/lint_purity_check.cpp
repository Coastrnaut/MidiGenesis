// MG-2591 AC-4: core.mgl_lint_purity. The MG-619 plan lint is a pure function of the plan: for every lint and
// register-planner fixture that parses, the plan's canonical text is the same before and after linting, two calls give
// equal reports, and linting the plans in forward and in reverse order gives each plan the same report. Qt-free (links
// mg_core only); the fixture files are read before linting starts, so linting itself opens no file and uses no network.
// Universal caller ordering (every caller linting before compiling) is out of scope.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/lint.h"
#include "midigenesis/mgl/parser.h"

using namespace mg;
namespace fs = std::filesystem;

#define LP_CHECK(x, what) do { if (!(x)) { std::printf("mgl_lint_purity_check: FAIL %s [%s] (line %d)\n", #x, std::string(what).c_str(), __LINE__); return 1; } } while (0)

namespace {

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

// Everything a report says, in one comparable string.
std::string reportText(const mgl::LintReport& r) { return mgl::lintReportJson(r).dump(); }

}  // namespace

MG_TEST_MAIN_ARGS(mgl_lint_purity_check, int argc, char** argv) {
    if (argc != 2) {
        std::fprintf(stderr, "usage: mgl_lint_purity_check <tests/fixtures/mgl>\n");
        return 2;
    }
    const fs::path root = argv[1];
    std::vector<fs::path> files;
    for (const char* sub : {"lint", "register_planner"})
        for (const auto& e : fs::recursive_directory_iterator(root / sub))
            if (e.is_regular_file() && e.path().extension() == ".mgl") files.push_back(e.path());
    std::sort(files.begin(), files.end());

    struct Plan {
        std::string name;
        mgl::Document doc;
        std::string canonical;
    };
    std::vector<Plan> plans;
    for (const auto& f : files) {
        auto parsed = mgl::parseAny(readFile(f));
        if (!parsed.ok()) continue;  // parse-error fixtures have nothing to lint
        plans.push_back({f.filename().string(), *parsed.document, mgl::dumpCanonical(*parsed.document)});
    }
    LP_CHECK(plans.size() >= 20, "fixture count");

    // Forward order: canonical text unchanged, two calls equal.
    std::vector<std::string> forward;
    std::size_t findings = 0;
    for (const auto& p : plans) {
        const auto a = mgl::lintPlan(p.doc);
        LP_CHECK(mgl::dumpCanonical(p.doc) == p.canonical, p.name);
        const auto b = mgl::lintPlan(p.doc);
        LP_CHECK(a.findings == b.findings && a.rulesRun == b.rulesRun && a.rulesSkipped == b.rulesSkipped, p.name);
        LP_CHECK(reportText(a) == reportText(b), p.name);
        forward.push_back(reportText(a));
        findings += a.findings.size();
    }
    // Reverse order: each plan's report is the one it had in forward order.
    for (std::size_t i = plans.size(); i-- > 0;) {
        const auto r = mgl::lintPlan(plans[i].doc);
        LP_CHECK(reportText(r) == forward[i], plans[i].name);
        LP_CHECK(mgl::dumpCanonical(plans[i].doc) == plans[i].canonical, plans[i].name);
    }
    std::printf("mgl_lint_purity_check: OK plans=%zu findings=%zu\n", plans.size(), findings);
    return 0;
}
