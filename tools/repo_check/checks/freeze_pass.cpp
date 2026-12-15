// freeze-pass (CTest governance.r8_freeze_pass; MG-1000, Round 8 R8F01-AC03, owner decision OD-R8-4).
//
// MG-769 (evidence-build freeze) passes only on its original contract: tasks T015..T023 of its own tasks list ticked,
// a gated revision, a non-empty evidence list and the committed freeze records (evidence-build.json and freeze-env.json
// under docs/lab/engineering/rounds/round6/) in the repository file list. A `pass` that misses any of those is a fake
// pass and is refused. A pending or blocked MG-769 is reported with its eligibility and accepted: the check never
// changes or suggests a state. The successor named in the authority matrix (`mg769_successor`, MG-1000's
// tests/governance/repo_structure/authority.json) must be a distinct ledger id; MG-769 keeps exactly one record.
//   mg_repo_check freeze-pass [--root DIR] [--files LIST] [--matrix REL]
// Output: `FAIL: MG-769: <reason>` or `FAIL: successor: <reason>` per defect, then `freeze pass: FAILED (N problems)`
// (exit 1); `freeze pass: OK (...)` (exit 0); `error: <reason>` (exit 2) when the ledger, tasks list or matrix cannot
// be read or MG-769 is absent. Read-only, portable standard C++20; no process start, no network; never reads out/.
#include <algorithm>
#include <array>
#include <iostream>
#include <regex>
#include <set>
#include <string>
#include <vector>

#include "repo_check.h"

namespace mg::repo_check {
namespace {

constexpr std::array<const char*, 9> kTasks = {"T015", "T016", "T017", "T018", "T019",
                                               "T020", "T021", "T022", "T023"};
constexpr std::array<const char*, 2> kRecords = {"docs/lab/engineering/rounds/round6/evidence-build.json",
                                                 "docs/lab/engineering/rounds/round6/freeze-env.json"};
constexpr const char* kDefaultMatrix = "tests/governance/repo_structure/authority.json";
constexpr const char* kLedger = ".autonomy/ledger.json";

struct Result {
    int exit = kExitOk;
    std::vector<std::string> lines;
};

// Task state from the tasks list: 'x' ticked, ' ' unticked, 0 line missing.
char taskMark(const std::string& tasks, const std::string& id) {
    const std::regex re("^\\s*-\\s*\\[([ xX])\\]\\s*" + id + "\\b");
    for (const auto& line : splitLines(tasks)) {
        std::smatch m;
        if (std::regex_search(line, m, re)) return m[1].str() == " " ? ' ' : 'x';
    }
    return 0;
}

bool isHex40(const std::string& s) {
    return s.size() == 40 && std::all_of(s.begin(), s.end(), [](char c) {
               return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
           });
}

Result evaluate(const Context& ctx) {
    Result r;
    std::string matrixRel = kDefaultMatrix;
    for (std::size_t i = 0; i + 1 < ctx.args.size(); ++i)
        if (ctx.args[i] == "--matrix") matrixRel = ctx.args[i + 1];
    auto fail = [&](std::string text) { r.lines.push_back("FAIL: " + std::move(text)); };
    auto error = [&](std::string text) {
        r.lines.push_back("error: " + std::move(text));
        r.exit = kExitError;
        return r;
    };

    std::string err;
    const auto ledger = readJson(ctx.root / pathFromUtf8(kLedger), &err);
    if (!ledger) return error(err);
    const auto matrix = readJson(ctx.root / pathFromUtf8(matrixRel), &err);
    if (!matrix) return error(err);

    const mg::Json* rec = nullptr;
    int records = 0;
    std::set<std::string> ids;
    for (const auto& f : (*ledger)["features"].asArray()) {
        const std::string id = f["id"].asString();
        ids.insert(id);
        if (id == "MG-769") {
            ++records;
            if (!rec) rec = &f;
        }
    }
    if (!rec) return error("MG-769 is absent from the ledger");
    if (records != 1) fail("MG-769: " + std::to_string(records) + " ledger records carry the id (exactly one allowed)");

    // owner decision 97: compaction keeps MG-769 a full row (mg_ledger compact protects it); a stub here is a defect
    if ((*rec)["kind"].isString() && (*rec)["kind"].asString() == "archived")
        return error("MG-769 is an archived row; the freeze record and its tasks must stay a full ledger row");
    const std::string state = (*rec)["state"].asString();
    const std::string specPath = (*rec)["spec_path"].asString();
    const auto tasks = readText(ctx.root / pathFromUtf8(specPath + "/tasks.md"));
    if (!tasks) return error("cannot read " + specPath + "/tasks.md");

    // Missing items of the original contract.
    std::vector<std::string> missing;
    int ticked = 0;
    for (const char* t : kTasks) {
        const char m = taskMark(*tasks, t);
        if (m == 'x') ++ticked;
        else missing.push_back(m == 0 ? std::string("task ") + t + " is missing from the tasks list"
                                      : std::string("task ") + t + " is not ticked");
    }
    if (!isHex40((*rec)["source_revision"].asString())) missing.push_back("no gated source_revision");
    if (!(*rec)["evidence"].isArray() || (*rec)["evidence"].size() == 0) missing.push_back("empty evidence list");
    const auto files = listFiles(ctx.root, ctx.files);
    const std::set<std::string> fileSet(files.begin(), files.end());
    int present = 0;
    for (const char* p : kRecords) {
        if (fileSet.count(p)) ++present;
        else missing.push_back(std::string("committed record ") + p + " is not in the repository file list");
    }

    // Successor named in the authority matrix.
    const std::string successor = (*matrix)["mg769_successor"].asString();
    if (!successor.empty()) {
        if (successor == "MG-769") fail("successor: mg769_successor reuses MG-769's id");
        else if (!ids.count(successor)) fail("successor: " + successor + " is not a ledger id");
    }

    if (state == "pass") {
        for (const auto& m : missing) fail("MG-769: pass recorded but " + m);
    }
    const std::size_t defects = r.lines.size();
    if (defects) {
        r.lines.push_back("freeze pass: FAILED (" + std::to_string(defects) + " problems)");
        r.exit = kExitDefects;
        return r;
    }
    const std::string succ = successor.empty() ? "none" : successor;
    if (state == "pass") {
        r.lines.push_back("freeze pass: OK (MG-769 pass, " + std::to_string(ticked) + "/9 tasks ticked, " +
                          std::to_string(present) + "/2 committed records, successor " + succ + ")");
    } else {
        std::string why;
        for (const auto& m : missing) why += (why.empty() ? "" : "; ") + m;
        r.lines.push_back("freeze pass: OK (MG-769 " + state + ", " +
                          (missing.empty() ? std::string("eligible") : "not eligible: " + why) + ", successor " + succ +
                          ")");
    }
    return r;
}

int run(const Context& ctx) {
    const auto r = evaluate(ctx);
    for (const auto& l : r.lines) std::cout << l << "\n";
    return r.exit;
}

// ---- planted fixtures ----

std::string ledgerText(const std::string& state, const std::string& rev, bool evidence, bool duplicate,
                       bool withMg769 = true) {
    std::string feat = "{\"id\":\"MG-769\",\"state\":\"" + state + "\",\"spec_path\":\"specs/769-x\",\"source_revision\":" +
                       (rev.empty() ? std::string("null") : "\"" + rev + "\"") + ",\"evidence\":" +
                       (evidence ? "[\".autonomy/evidence/MG-769/run/manifest.json\"]" : "[]") + "}";
    std::string out = "{\"features\":[{\"id\":\"MG-768\",\"state\":\"pass\"}";
    if (withMg769) out += "," + feat;
    if (duplicate) out += "," + feat;
    out += ",{\"id\":\"MG-1000\",\"state\":\"pending\"}]}";
    return out;
}

std::string tasksText(const std::string& untick = {}, const std::string& drop = {}) {
    std::string out = "# Tasks\n\n- [X] T014 earlier\n";
    for (const char* t : kTasks) {
        if (drop == t) continue;
        out += std::string("- [") + (untick == t ? " " : (std::string(t) == "T018" ? "x" : "X")) + "] " + t +
               " original task\n";
    }
    return out;
}

void selfTest(Cases& c, const Context&) {
    const std::string rev(40, 'a');
    TempTree t("freeze_pass");
    auto reset = [&]() {
        t.write(kLedger, ledgerText("pass", rev, true, false));
        t.write("specs/769-x/tasks.md", tasksText());
        for (const char* p : kRecords) t.write(p, "{}\n");
        t.write(kDefaultMatrix, "{\"mg769_successor\":\"\"}\n");
    };
    auto runOn = [&](std::optional<fs::path> list = std::nullopt) {
        Context sub;
        sub.root = t.root();
        sub.files = list;
        return runCaptured(&run, sub);
    };

    reset();
    const auto ok = runOn();
    c.expect("complete pass accepted", ok.exit == kExitOk &&
                                           ok.contains("freeze pass: OK (MG-769 pass, 9/9 tasks ticked, 2/2 committed "
                                                       "records, successor none)"));
    t.write("specs/769-x/tasks.md", tasksText("T019"));
    const auto unticked = runOn();
    c.expect("unticked task refused", unticked.exit == kExitDefects &&
                                          unticked.contains("FAIL: MG-769: pass recorded but task T019 is not ticked"));
    t.write("specs/769-x/tasks.md", tasksText({}, "T021"));
    const auto dropped = runOn();
    c.expect("missing task line refused",
             dropped.exit == kExitDefects &&
                 dropped.contains("FAIL: MG-769: pass recorded but task T021 is missing from the tasks list"));
    reset();
    t.remove(kRecords[1]);
    const auto noEnv = runOn();
    c.expect("freeze-env missing refused",
             noEnv.exit == kExitDefects &&
                 noEnv.contains("FAIL: MG-769: pass recorded but committed record "
                                "docs/lab/engineering/rounds/round6/freeze-env.json is not in the repository file list"));
    reset();
    t.write("list.txt", std::string(kLedger) + "\nspecs/769-x/tasks.md\n" + kRecords[0] + "\n" + kDefaultMatrix + "\n");
    const auto untracked = runOn(t.root() / "list.txt");
    c.expect("freeze-env on disk but not in the file list refused",
             untracked.exit == kExitDefects && untracked.contains("freeze-env.json is not in the repository file list"));
    t.remove("list.txt");
    t.write(kLedger, ledgerText("pass", "", true, false));
    const auto noRev = runOn();
    c.expect("pass without gated revision refused",
             noRev.exit == kExitDefects && noRev.contains("FAIL: MG-769: pass recorded but no gated source_revision"));
    t.write(kLedger, ledgerText("pass", rev, false, false));
    const auto noEvidence = runOn();
    c.expect("pass with empty evidence refused",
             noEvidence.exit == kExitDefects &&
                 noEvidence.contains("FAIL: MG-769: pass recorded but empty evidence list"));
    t.write(kLedger, ledgerText("pending", "", false, false));
    t.write("specs/769-x/tasks.md", tasksText("T016"));
    const auto pending = runOn();
    c.expect("incomplete pending stays pending (exit 0, not eligible)",
             pending.exit == kExitOk && pending.contains("freeze pass: OK (MG-769 pending, not eligible: task T016 is "
                                                         "not ticked; no gated source_revision; empty evidence list, "
                                                         "successor none)"));
    reset();
    t.write(kLedger, ledgerText("blocked", rev, true, false));
    const auto blocked = runOn();
    c.expect("complete blocked reported eligible", blocked.exit == kExitOk &&
                                                       blocked.contains("freeze pass: OK (MG-769 blocked, eligible, "
                                                                        "successor none)"));
    t.write(kLedger, ledgerText("pass", rev, true, false, false));
    const auto absent = runOn();
    c.expect("MG-769 absent is an input error",
             absent.exit == kExitError && absent.contains("error: MG-769 is absent from the ledger"));
    t.write(kLedger, ledgerText("pass", rev, true, true));
    const auto dup = runOn();
    c.expect("duplicate MG-769 record refused",
             dup.exit == kExitDefects &&
                 dup.contains("FAIL: MG-769: 2 ledger records carry the id (exactly one allowed)"));
    reset();
    t.write(kDefaultMatrix, "{\"mg769_successor\":\"MG-769\"}\n");
    const auto reuse = runOn();
    c.expect("successor reusing MG-769 refused",
             reuse.exit == kExitDefects && reuse.contains("FAIL: successor: mg769_successor reuses MG-769's id"));
    t.write(kDefaultMatrix, "{\"mg769_successor\":\"MG-1099\"}\n");
    const auto unknown = runOn();
    c.expect("unknown successor refused",
             unknown.exit == kExitDefects && unknown.contains("FAIL: successor: MG-1099 is not a ledger id"));
    t.write(kDefaultMatrix, "{\"mg769_successor\":\"MG-1000\"}\n");
    const auto distinct = runOn();
    c.expect("distinct successor accepted, MG-769 keeps its pass",
             distinct.exit == kExitOk && distinct.contains("records, successor MG-1000)"));
    t.remove(kDefaultMatrix);
    const auto noMatrix = runOn();
    c.expect("missing matrix is an input error", noMatrix.exit == kExitError && noMatrix.contains("error: cannot read"));
}

}  // namespace

MG_REPO_CHECK(freeze_pass, "freeze-pass",
              "MG-1000: MG-769 passes only on its original T015-T023 and committed freeze records; distinct successor",
              run, selfTest);

}  // namespace mg::repo_check
