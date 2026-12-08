// MG-970 (Round 7 HB): governance.r6_selfcheck_planted, converted from tests/r6/pipeline/selfcheck/test_selfcheck_planted.py.
// `mg_evidence run-all` and `selfcheck --phase all` as subprocesses on a planted root with an evidence-build record: the
// clean run passes and each of the 8 planted defects makes exactly its expected check fail with outcome selfcheck_failed
// and exit 0. The defect list and each defect's expected check come from the sha256-pinned planted-report.json (the old
// harness wrote that report; it is read here, never written); each defect gets a fresh copy of the clean run folder and
// root edits are undone afterwards. The planting of each defect is hand-written below.
// Assertion ids: specs/970-mg-970-convert-bundle-cleanroom-selfcheck/evidence/map-test_selfcheck_planted.md.
//   mg_core_tests r6_selfcheck_planted --mg-evidence EXE --midigenesis EXE --studio-core EXE --python EXE --source DIR
#include "selfcheck_common.h"
#include "mg_test_main.h"
#include "report.h"

#include <fstream>
#include <functional>
#include <map>
#include <system_error>

namespace {

namespace fs = std::filesystem;
using hb::Bins;

mgh::JsonValue readJson(const fs::path& p) {
    try {
        return mgh::parseJson(hb::readText(p));
    } catch (const std::exception&) {
        return mgh::JsonValue();
    }
}

void editJson(const fs::path& p, const std::function<void(mgh::JsonValue&)>& change) {
    auto doc = readJson(p);
    change(doc);
    mgh::writeBytes(p, hb::pyDumps(doc));
}

// Replaces the first `from` in a root file and returns the undo step.
std::function<void()> rootEdit(const fs::path& path, const std::string& from, const std::string& to) {
    const std::string saved = hb::readText(path);
    std::string s = saved;
    const auto at = s.find(from);
    if (at != std::string::npos) s.replace(at, from.size(), to);
    mgh::writeBytes(path, s);
    return [path, saved] { mgh::writeBytes(path, saved); };
}

void attemptsExclusion(const fs::path& run) {
    const fs::path log = run / "E-81" / "attempts.jsonl";
    const std::string text = hb::readText(log);
    int n = 0;
    std::size_t start = 0;
    while (start < text.size()) {
        auto nl = text.find('\n', start);
        const std::string l = text.substr(start, nl == std::string::npos ? std::string::npos : nl - start);
        if (l.find_first_not_of(" \t\r") != std::string::npos) ++n;
        if (nl == std::string::npos) break;
        start = nl + 1;
    }
    std::ofstream out(log, std::ios::binary | std::ios::app);
    out << "{\"seq\": " << (n + 1) << ", \"kind\": \"exclusion\", \"reason\": \"planted\"}\n";
}

struct Plant {
    std::function<std::function<void()>(const fs::path& run)> apply;  // returns the undo step
    fs::path binsRoot;
    bool probe = false;
};

void plantedCases(mgh::Report& rep, const Bins& bins) {
    const auto report = readJson(bins.source / "tests/r6/pipeline/selfcheck/planted-report.json");
    const auto* rows = report.find("rows");
    if (!rep.check(rows && rows->items.size() == 9, "SPL-000", "planted-report.json without its nine rows")) return;
    auto p = selfcheck::planted(bins);
    if (!rep.check(p->ok(), "SPL-003", "planted root: " + p->error())) return;
    const auto [clean, r] = selfcheck::cleanRun(*p);
    if (!rep.check(r.code() == 0 && r.str("selfcheck") == "pass", "SPL-004",
                   "clean run: " + r.str("selfcheck") + " " + selfcheck::failedDetails(r.doc) + r.brief()))
        return;
    const fs::path experiments = p->root() / "docs/lab/round6/experiments-r6.md";
    const fs::path fixtures = p->root() / "tests/fixtures/r6/manifest.json";
    const fs::path swapped = p->tmp() / "swapped";
    std::error_code ec;
    fs::copy(p->binRoot(), swapped, fs::copy_options::recursive, ec);
    // another program of the same build stands in for the studio core
    const fs::path ledger = bins.midigenesis.parent_path() / hb::exeName("mg_ledger", bins.midigenesis);
    const bool haveLedger = fs::is_regular_file(ledger, ec);
    if (haveLedger)
        fs::copy_file(ledger, swapped / "release" / hb::exeName("midigenesis_studio_core", bins.studioCore),
                      fs::copy_options::overwrite_existing, ec);
    rep.check(haveLedger, "SPL-001", "mg_ledger not beside the binaries: the swapped-binary defect cannot be planted");
    auto none = [](const fs::path&) { return std::function<void()>([] {}); };
    const std::map<std::string, Plant> plants = {
        {"clean run", {none, {}, false}},
        {"changed entry", {[&](const fs::path&) { return rootEdit(experiments, "## E81", "## E81 "); }, {}, false}},
        {"changed fixture",
         {[&](const fs::path&) { return rootEdit(fixtures, "\"set_sha256\": \"", "\"set_sha256\": \"0"); }, {}, false}},
        {"swapped binary", {none, swapped, false}},
        {"result without MDE",
         {[](const fs::path& run) {
              editJson(run / "E-81/result.json", [](mgh::JsonValue& d) {
                  if (auto it = d.members.find("primary"); it != d.members.end()) it->second.members.erase("mde");
              });
              return std::function<void()>([] {});
          },
          {}, false}},
        {"missing outcome",
         {[](const fs::path& run) {
              editJson(run / "E-82/result.json", [](mgh::JsonValue& d) { d.members.erase("outcome"); });
              return std::function<void()>([] {});
          },
          {}, false}},
        {"unlisted exclusion",
         {[](const fs::path& run) {
              attemptsExclusion(run);
              return std::function<void()>([] {});
          },
          {}, false}},
        {"stray output file",
         {[](const fs::path& run) {
              mgh::writeBytes(run / "notes.txt", "stray\n");
              return std::function<void()>([] {});
          },
          {}, false}},
        {"outbound attempt", {none, {}, true}},
    };
    std::string wrong;
    int k = 0;
    for (const auto& row : rows->items) {
        const std::string defect = hb::text(row.find("defect"));
        const auto* exp = row.find("expected_check");
        const bool isClean = !exp || exp->kind == mgh::JsonValue::Kind::Null;
        const std::string expected = isClean ? "" : hb::text(exp);
        const auto it = plants.find(defect);
        if (it == plants.end()) {
            wrong += defect + ": no planting for this defect; ";
            continue;
        }
        const fs::path run = p->tmp() / ("d" + std::to_string(k++)) / "run";
        fs::create_directories(run.parent_path(), ec);
        fs::copy(clean, run, fs::copy_options::recursive, ec);
        const auto undo = it->second.apply(run);
        std::vector<std::string> extra;
        if (it->second.probe) extra = {"--probe-cmd", selfcheck::outboundCmd(*p)};
        hb::EvidenceRun x;
        try {
            x = selfcheck::run(*p, run, "all", extra, it->second.binsRoot);
        } catch (...) {
            undo();
            throw;
        }
        undo();
        const auto got = selfcheck::failed(x.doc);
        const std::vector<std::string> want = isClean ? std::vector<std::string>{} : std::vector<std::string>{expected};
        const std::string outcome = x.str("outcome");
        if (!(x.code() == 0 && got == want && outcome == (isClean ? "pass" : "selfcheck_failed")))
            wrong += defect + ": exit " + std::to_string(x.code()) + " outcome " + outcome + " failed " +
                     selfcheck::list(got) + ", want " + selfcheck::list(want) + " " + hb::tail(x.r.err, 200) + "; ";
    }
    rep.check(wrong.empty(), "SPL-002", wrong);
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_selfcheck_planted, int argc, char** argv) {
    mgh::Report rep("r6_selfcheck_planted");
    const Bins bins = hb::parseBins(argc, argv);
    if (!rep.check(bins.error.empty() && !bins.midigenesis.empty() && !bins.studioCore.empty() && !bins.python.empty(),
                   "SPL-005",
                   "usage: r6_selfcheck_planted --mg-evidence --midigenesis --studio-core --python --source (" +
                       bins.error + ")"))
        return rep.finish();
    try {
        plantedCases(rep, bins);
    } catch (const std::exception& e) {  // a crash is a failure, never an OK
        rep.check(false, "SPL-006", std::string("exception: ") + e.what());
    }
    return rep.finish();
}
