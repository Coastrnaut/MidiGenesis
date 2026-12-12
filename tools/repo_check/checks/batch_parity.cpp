// batch-parity (CTest governance.r6_repo_check_batch_parity, MG-836, R6-260): the committed parity records of every
// porting batch (tests/repo_check/parity/*.json) agree with the registrations written at configure time
// (<build>/repo_check/registrations.txt, one `<ctest name>\t<subcommand>` line per mg_add_repo_check call).
//   mg_repo_check batch-parity --registrations FILE [--parity-dir DIR]
// Defects (one `DEFECT <file>:<line> <text>` line each, exit 1): a registered test without a record or recorded under
// another subcommand; a recorded test that is not registered (a lost test name); a test in two records; a case whose
// old and new verdicts differ; a record that replaces files without a current-tree case; a replaced file that still
// exists. MG-2738 (extends MG-866; R8-465 AC-3): in the records of the features listed in negativeCoverage(), a check
// that replaces a harness must record at least one negative case (old exit not 0), and every negative case must
// record its failure reason (exit 2, or at least one defect line with a non-empty digest); a check whose retired
// harness had no planted case is named in noNegativeHarness() with the evidence. Exit 2 when the registrations or a
// record cannot be read.
#include <algorithm>
#include <iostream>
#include <map>
#include <set>

#include "repo_check.h"

namespace mg::repo_check {
namespace {

struct Recorded {
    std::string check;
    std::string file;
    int line = 1;
};

int lineOf(const std::string& text, const std::string& needle) {
    const auto pos = text.find(needle);
    if (pos == std::string::npos) return 1;
    int line = 1;
    for (std::size_t i = 0; i < pos; ++i)
        if (text[i] == '\n') ++line;
    return line;
}

bool sameVerdict(const mg::Json& a, const mg::Json& b) {
    return a.isObject() && b.isObject() && a["exit"].isInt() && a["exit"] == b["exit"] && a["defects"] == b["defects"] &&
           a["defects_digest"].isString() && a["defects_digest"] == b["defects_digest"];
}

const char* const kEmptyDigest = "e3b0c44298fc1c14";  // sha256 of no lines, first 16 hex digits

// MG-2738: the features whose parity records must show the retired negatives with their failure reasons.
const std::set<std::string>& negativeCoverage() {
    static const std::set<std::string> s = {"MG-866"};
    return s;
}

// MG-2738: checks whose retired harness had no planted negative case, with the evidence. Their negatives are the
// in-process self-test cases of the C++ check (run by governance.r6_repo_check_helpers).
const std::map<std::string, std::string>& noNegativeHarness() {
    static const std::map<std::string, std::string> m = {
        {"studio-cli",
         "tests/cli/studio/core/studio_cli_check.py (deleted at 5b7781f10) raised Fail on a mismatch and planted no "
         "case; the C++ self-test plants 6 invalid envelopes, each with its expected reason (tools/repo_check/checks/studio_cli.cpp)"},
    };
    return m;
}

// MG-2738: one recorded check (of `checks` or `selftest_only`) of a listed feature must show its retired negatives.
void checkNegatives(const mg::Json& doc, const mg::Json& entry, const std::string& text, const std::string& label,
                    Reporter& rep) {
    if (!negativeCoverage().count(doc["mg"].asString())) return;
    if (!entry["replaces"].isArray() || entry["replaces"].size() == 0) return;
    const std::string check = entry["check"].asString();
    int negatives = 0;
    if (entry["cases"].isArray()) {
        for (const auto& cs : entry["cases"].asArray()) {
            const auto& o = cs["old"];
            if (!o.isObject() || !o["exit"].isInt() || o["exit"].asInt() == 0) continue;
            ++negatives;
            const bool reason = o["exit"].asInt() == 2 ||
                                (o["defects"].isInt() && o["defects"].asInt() >= 1 && o["defects_digest"].isString() &&
                                 o["defects_digest"].asString() != kEmptyDigest);
            const std::string name = cs["case"].asString();
            if (!reason)
                rep.defect(label, lineOf(text, "\"" + name + "\""),
                           "check " + check + " case " + name + ": negative case records no failure reason (no defect line)");
        }
    }
    if (negatives == 0 && !noNegativeHarness().count(check))
        rep.defect(label, lineOf(text, "\"" + check + "\""),
                   "check " + check + " replaces a harness but records no negative case");
}

int run(const Context& ctx) {
    fs::path regFile, parityDir = ctx.root / "tests" / "repo_check" / "parity";
    for (std::size_t i = 0; i + 1 < ctx.args.size(); ++i) {
        if (ctx.args[i] == "--registrations") regFile = pathFromUtf8(ctx.args[++i]);
        else if (ctx.args[i] == "--parity-dir") parityDir = pathFromUtf8(ctx.args[++i]);
    }
    if (regFile.empty()) {
        std::cout << "batch-parity: --registrations FILE is required\n";
        return kExitError;
    }
    const auto regText = readText(regFile);
    if (!regText) {
        std::cout << "batch-parity: cannot read registrations " << utf8(regFile) << "\n";
        return kExitError;
    }
    const std::string regLabel = utf8(regFile.filename());
    Reporter rep;
    std::map<std::string, std::pair<std::string, int>> registered;  // test -> (check, line)
    int n = 0;
    for (const auto& line : splitLines(*regText)) {
        ++n;
        if (trim(line).empty()) continue;
        const auto tab = line.find('\t');
        const std::string name = trim(line.substr(0, tab));
        const std::string check = tab == std::string::npos ? std::string() : trim(line.substr(tab + 1));
        if (!registered.emplace(name, std::make_pair(check, n)).second)
            rep.defect(regLabel, n, "test " + name + " is registered twice");
    }
    std::vector<fs::path> records;
    std::error_code ec;
    for (fs::directory_iterator it(parityDir, ec), end; !ec && it != end; it.increment(ec))
        if (it->is_regular_file() && pySuffix(utf8(it->path())) == ".json") records.push_back(it->path());
    std::sort(records.begin(), records.end());
    std::map<std::string, Recorded> recorded;
    for (const auto& p : records) {
        const std::string label = relPosix(ctx.root, p);
        const auto text = readText(p).value_or(std::string());
        std::string err;
        const auto doc = readJson(p, &err);
        if (!doc) {
            std::cout << "batch-parity: " << err << "\n";
            return kExitError;
        }
        if (!(*doc)["checks"].isArray()) {
            rep.defect(label, 1, "no checks array");
            continue;
        }
        if ((*doc)["selftest_only"].isArray())
            for (const auto& entry : (*doc)["selftest_only"].asArray()) checkNegatives(*doc, entry, text, label, rep);
        for (const auto& entry : (*doc)["checks"].asArray()) {
            const std::string check = entry["check"].asString();
            const int checkLine = lineOf(text, "\"" + check + "\"");
            if (check.empty() || !entry["tests"].isArray() || entry["tests"].size() == 0) {
                rep.defect(label, checkLine, "record without a check name or tests");
                continue;
            }
            for (const auto& t : entry["tests"].asArray()) {
                const std::string name = t.asString();
                const int line = lineOf(text, "\"" + name + "\"");
                if (recorded.count(name)) {
                    rep.defect(label, line, "test " + name + " is also recorded in " + recorded[name].file);
                    continue;
                }
                recorded[name] = Recorded{check, label, line};
            }
            bool currentTree = false;
            if (entry["cases"].isArray())
                for (const auto& cs : entry["cases"].asArray()) {
                    const std::string caseName = cs["case"].asString();
                    currentTree = currentTree || caseName == "current-tree";
                    if (!sameVerdict(cs["old"], cs["new"]))
                        rep.defect(label, lineOf(text, "\"" + caseName + "\""),
                                   "check " + check + " case " + caseName + ": old and new verdicts differ");
                }
            checkNegatives(*doc, entry, text, label, rep);
            if (entry["replaces"].isArray() && entry["replaces"].size() > 0) {
                if (!currentTree) rep.defect(label, checkLine, "check " + check + " replaces files but has no current-tree case");
                for (const auto& r : entry["replaces"].asArray()) {
                    const std::string rel = r.asString();
                    if (fs::exists(ctx.root / pathFromUtf8(rel), ec))
                        rep.defect(label, lineOf(text, "\"" + rel + "\""),
                                   "check " + check + ": replaced file " + rel + " still exists");
                }
            }
        }
    }
    for (const auto& [name, reg] : registered) {
        const auto it = recorded.find(name);
        if (it == recorded.end())
            rep.defect(regLabel, reg.second, "test " + name + " (" + reg.first + ") has no parity record");
        else if (it->second.check != reg.first)
            rep.defect(it->second.file, it->second.line,
                       "test " + name + " is recorded for " + it->second.check + " but registered for " + reg.first);
    }
    for (const auto& [name, rec] : recorded)
        if (!registered.count(name)) rep.defect(rec.file, rec.line, "test " + name + " is not registered (lost test name)");
    const int exit = rep.finish();
    if (exit == kExitOk)
        std::cout << "batch parity: OK (" << registered.size() << " tests, " << records.size() << " records)\n";
    return exit;
}

// ---- planted cases ----

const char* kRecord = R"({"batch": "R0-001", "mg": "MG-000", "checks": [
 {"check": "demo", "tests": ["governance.demo", "governance.demo_negative"], "replaces": ["scripts/demo_check.py"],
  "cases": [{"case": "current-tree", "old": {"exit": 0, "defects": 0, "defects_digest": "e3b0c44298fc1c14"},
                                     "new": {"exit": 0, "defects": 0, "defects_digest": "e3b0c44298fc1c14"}}]},
 {"check": "self-test", "tests": ["governance.helpers"], "replaces": [], "cases": []}]}
)";

std::string swapped(std::string s, std::string_view from, std::string_view to) {
    const auto pos = s.find(from);
    if (pos != std::string::npos) s.replace(pos, from.size(), to);
    return s;
}

void selfTest(Cases& c, const Context&) {
    const std::string regs = "governance.demo\tdemo\ngovernance.demo_negative\tdemo\ngovernance.helpers\tself-test\n";
    const auto runOn = [](const TempTree& t) {
        Context planted;
        planted.root = t.root();
        planted.args = {"--registrations", utf8(t.root() / "registrations.txt")};
        return runCaptured(&run, planted);
    };
    struct Plant {
        const char* name;
        std::string registrations, record, extraRecord, extraFile, needle;
    };
    std::vector<Plant> plants = {
        {"clean", regs, kRecord, "", "", "batch parity: OK (3 tests, 1 records)"},
        {"registered-without-record", regs + "governance.new\tdemo\n", kRecord, "", "",
         "test governance.new (demo) has no parity record"},
        {"lost-test-name", "governance.demo\tdemo\ngovernance.helpers\tself-test\n", kRecord, "", "",
         "test governance.demo_negative is not registered (lost test name)"},
        {"unequal-verdicts", regs, swapped(kRecord, "\"new\": {\"exit\": 0", "\"new\": {\"exit\": 1"), "", "",
         "check demo case current-tree: old and new verdicts differ"},
        {"replaced-file-still-exists", regs, kRecord, "", "scripts/demo_check.py",
         "replaced file scripts/demo_check.py still exists"},
        {"test-in-two-records", regs, kRecord,
         R"({"checks": [{"check": "demo", "tests": ["governance.demo"], "replaces": [], "cases": []}]})", "",
         "test governance.demo is also recorded in"},
        {"registered-under-other-check", swapped(regs, "governance.demo\tdemo", "governance.demo\tother"), kRecord, "", "",
         "test governance.demo is recorded for demo but registered for other"},
        {"no-current-tree-case", regs, swapped(kRecord, "\"case\": \"current-tree\"", "\"case\": \"planted\""), "", "",
         "check demo replaces files but has no current-tree case"},
    };
    // MG-2738: negative coverage in the records of the listed features.
    const auto record = [](const std::string& mgId, const std::string& negative, const std::string& extra) {
        const std::string ok = R"({"exit": 0, "defects": 0, "defects_digest": "e3b0c44298fc1c14"})";
        std::string cases = "{\"case\": \"current-tree\", \"old\": " + ok + ", \"new\": " + ok + "}";
        if (!negative.empty()) cases += ", {\"case\": \"planted\", \"old\": " + negative + ", \"new\": " + negative + "}";
        return "{\"batch\": \"R0-001\", \"mg\": \"" + mgId + "\", \"checks\": [{\"check\": \"demo\", \"tests\": "
               "[\"governance.demo\", \"governance.demo_negative\"], \"replaces\": [\"scripts/demo_check.py\"], "
               "\"cases\": [" + cases + "]}, {\"check\": \"self-test\", \"tests\": [\"governance.helpers\"], "
               "\"replaces\": [], \"cases\": []}]" + extra + "}\n";
    };
    const std::string withReason = R"({"exit": 1, "defects": 1, "defects_digest": "0123456789abcdef"})";
    const std::string noReason = R"({"exit": 1, "defects": 0, "defects_digest": "e3b0c44298fc1c14"})";
    const std::string inputError = R"({"exit": 2, "defects": 0, "defects_digest": "e3b0c44298fc1c14"})";
    const std::string selftestOnly =
        R"(, "selftest_only": [{"check": "helper", "replaces": ["scripts/helper.py"], "cases": []}])";
    const std::string fine = "batch parity: OK (3 tests, 1 records)";
    plants.push_back({"negative-coverage-clean", regs, record("MG-866", withReason, ""), "", "", fine});
    plants.push_back({"negative-coverage-input-error-clean", regs, record("MG-866", inputError, ""), "", "", fine});
    plants.push_back({"negative-coverage-missing", regs, record("MG-866", "", ""), "", "",
                      "check demo replaces a harness but records no negative case"});
    plants.push_back({"negative-coverage-selftest-only", regs, record("MG-866", withReason, selftestOnly), "", "",
                      "check helper replaces a harness but records no negative case"});
    plants.push_back({"negative-coverage-no-reason", regs, record("MG-866", noReason, ""), "", "",
                      "check demo case planted: negative case records no failure reason"});
    plants.push_back({"negative-coverage-other-feature-clean", regs, record("MG-000", noReason, ""), "", "", fine});
    for (const auto& p : plants) {
        TempTree t("parity");
        t.write("registrations.txt", p.registrations);
        t.write("tests/repo_check/parity/r0-001.json", p.record);
        if (!p.extraRecord.empty()) t.write("tests/repo_check/parity/r0-002.json", p.extraRecord);
        if (!p.extraFile.empty()) t.write(p.extraFile, "print('old')\n");
        const auto o = runOn(t);
        const bool wantOk = p.needle.rfind("batch parity: OK", 0) == 0;
        c.expect(p.name, (wantOk ? o.exit == 0 : o.exit == 1) && o.contains(p.needle), "expected: " + p.needle);
    }
    {
        TempTree t("parity_noreg");
        Context planted;
        planted.root = t.root();
        planted.args = {"--registrations", utf8(t.root() / "none.txt")};
        c.expect("missing-registrations-exits-2", runCaptured(&run, planted).exit == 2, "missing registrations did not exit 2");
    }
}

}  // namespace

MG_REPO_CHECK(batch_parity, "batch-parity", "parity records of every batch agree with the registered checks", run,
              selfTest);

}  // namespace mg::repo_check
