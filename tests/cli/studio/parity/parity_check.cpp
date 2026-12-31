// MG-732: CLI-GUI service-seam parity map, golden tests and repeat identity. Qt-free; offline (no provider,
// no network). Verification checks by construction: reported in the paper's method section, never counted as claim
// support. Contract: specs/732-mg-732-cli-gui-service-seam-parity-map-golden-tests-and/contracts/parity-check.md.
//   r6_cli_parity_check map <root> [--write]                                  governance.r6_cli_parity
//   r6_cli_parity_check planted <root> <scratch>                              governance.r6_cli_parity_planted
//   r6_cli_parity_check golden <root> <scratch> <transcript>                  cli.r6_parity_golden
//   r6_cli_parity_check execute <midigenesis_ws|none> <root> <scratch>        cli.r6_parity_execute
//   r6_cli_parity_check repeat <midigenesis_ws|none> <root> <scratch> <transcript>   cli.r6_studio_repeat_identity
//   r6_cli_parity_check golden-planted <root> <scratch> <transcript>          backlog.r8_420.ac03 (MG-2693)
// Prints "PARITY <kind> <detail>" per map defect and "r6_cli_parity_check: OK <mode> ..." on success; modes execute and
// repeat print "skip: ..." first when midigenesis_ws is absent (Qt-free core build).
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/generators/lyric_fit.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/private_marks.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/provenance_rights.h"
#include "midigenesis/workspace/private_present.h"
#include "midigenesis/core/score.h"
#include "midigenesis/arrange/region_locks.h"
#include "midigenesis/export/package.h"
#include "midigenesis/analysis/hook_recurrence.h"
#include "midigenesis/theory/low_tuning.h"
#include "midigenesis/workspace/branch_switch.h"
#include "midigenesis/workspace/consent_store.h"
#include "midigenesis/workspace/candidate_promotion.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/history_search.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/revision_restore.h"
#include "midigenesis/workspace/selective_merge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/storage_budget.h"
#include "midigenesis/workspace/store.h"
#include "midigenesis/workspace/utc_time.h"
#include "midigenesis/workspace/workbench_bridge.h"
#include "studio_core.h"

namespace fs = std::filesystem;
using mg::Json;
namespace st = mg::studio;
namespace ws = mg::ws;

namespace {

int g_failures = 0;
// MG-2693: the golden-planted mode adds this to the plan-apply direct seed (0 otherwise) and reads the DIFFERENT cases.
std::uint64_t g_plantSeedOffset = 0;
std::vector<std::string> g_different;
#define EXPECT(cond, what)                                                                    \
    do {                                                                                      \
        if (!(cond)) {                                                                        \
            ++g_failures;                                                                     \
            std::printf("FAIL %s (%s:%d)\n", std::string(what).c_str(), __FILE__, __LINE__); \
        }                                                                                     \
    } while (0)

constexpr const char* kMapPath = "tests/cli/studio/parity/parity-map.json";
constexpr const char* kReportPath = "tests/resources/generated/reference/cli/parity-report.md";
constexpr const char* kIaPath = "resources/ux/ia-catalogue.json";
constexpr const char* kAuditMapPath = "tests/cli/studio/audit/coverage-map.json";
constexpr const char* kScriptsDir = "tests/cli/studio/parity/scripts";
constexpr const char* kClock = "2026-01-01T00:00:00Z";

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}
void writeFile(const fs::path& p, const std::string& s) {
    std::ofstream o(p, std::ios::binary);
    o << s;
}
std::string noCr(std::string s) {
    std::string o;
    o.reserve(s.size());
    for (char c : s)
        if (c != '\r') o += c;
    return o;
}
Json loadJson(const fs::path& p) {
    auto j = Json::parse(readFile(p));
    if (!j.ok()) {
        ++g_failures;
        std::printf("FAIL cannot parse %s: %s\n", mg::pathToUtf8(p).c_str(), j.error().message.c_str());
        return Json::object();
    }
    return j.value();
}

// ============================ mode map ============================
int g_defects = 0;
void defect(const std::string& kind, const std::string& detail) {
    ++g_defects;
    std::printf("PARITY %s %s\n", kind.c_str(), detail.c_str());
}

const std::set<std::string> kCommandKinds = {"seam", "cli_only", "divergent"};
const std::set<std::string> kIaKinds = {"seam", "divergent", "exempt"};

std::string hopText(const Json& hops) {
    std::string o;
    for (const auto& h : hops.asArray()) {
        if (!o.empty()) o += "; ";
        o += "`" + h["file"].asString() + "`:";
        for (const auto& c : h["calls"].asArray()) o += " `" + c.asString() + "`";
    }
    return o.empty() ? "-" : o;
}
std::string cell(std::string s) {
    for (auto& c : s)
        if (c == '|' || c == '\n') c = ' ';
    return s;
}

// Every hop names an existing file that contains each named call token exactly.
void scanHops(const fs::path& root, const std::string& item, const char* side, const Json& hops, bool required,
              std::map<std::string, std::string>& cache) {
    if (!hops.isArray() || hops.size() == 0) {
        if (required) defect("field", item + ": `" + side + "` hops are required");
        return;
    }
    for (const auto& h : hops.asArray()) {
        const std::string file = h["file"].asString();
        if (file.empty() || !h["calls"].isArray() || h["calls"].size() == 0) {
            defect("field", item + ": every `" + side + "` hop needs a file and at least one call");
            continue;
        }
        auto it = cache.find(file);
        if (it == cache.end()) {
            const fs::path p = root / mg::pathFromUtf8(file);
            std::error_code ec;
            it = cache.emplace(file, fs::is_regular_file(p, ec) ? readFile(p) : std::string("\x01missing")).first;
        }
        if (it->second == "\x01missing") {
            defect("scan", item + ": " + side + " file " + file + " does not exist");
            continue;
        }
        for (const auto& c : h["calls"].asArray())
            if (it->second.find(c.asString()) == std::string::npos)
                defect("scan", item + ": " + side + " file " + file + " does not call " + c.asString());
    }
}

// `mapFile` and `reportFile` default to the committed map and report (planted runs pass their own).
int modeMap(const fs::path& root, bool write, fs::path mapFile = {}, fs::path reportFile = {}) {
    if (mapFile.empty()) mapFile = root / kMapPath;
    if (reportFile.empty()) reportFile = root / kReportPath;
    const Json map = loadJson(mapFile);
    const Json ia = loadJson(root / kIaPath);
    const Json audit = loadJson(root / kAuditMapPath);
    if (g_failures) return 1;
    if (map["schema"].asString() != "mg.cli_parity.map/1") defect("field", "schema must be mg.cli_parity.map/1");
    const Json& classes = map["exemption_classes"];
    const Json& commands = map["commands"];
    const Json& items = map["ia"];
    std::map<std::string, std::string> cache;

    // ---- completeness against the live command table and the IA catalogue ----
    std::set<std::string> liveCommands;
    for (const auto& r : st::builtinRegistry().rows()) liveCommands.insert(r.name);
    std::set<std::string> liveIa;
    for (const auto& it : ia["items"].asArray()) {
        const std::string k = it["kind"].asString();
        if (k == "action" || k == "dialog") liveIa.insert(it["id"].asString());
    }
    for (const auto& c : liveCommands)
        if (!commands.contains(c)) defect("unmapped", "studio:" + c + " has no parity map entry");
    for (const auto& [c, v] : commands.asObject())
        if (!liveCommands.count(c)) defect("stale", "studio:" + c + " is not a studio command any more");
    for (const auto& i : liveIa)
        if (!items.contains(i)) defect("unmapped", i + " has no parity map entry");
    for (const auto& [i, v] : items.asObject())
        if (!liveIa.count(i)) defect("stale", i + " is not an IA action or dialog any more");

    // ---- command entries ----
    std::map<std::string, int> commandCounts, iaCounts;
    for (const auto& [c, v] : commands.asObject()) {
        const std::string kind = v["kind"].asString();
        const std::string item = "studio:" + c;
        if (!kCommandKinds.count(kind)) {
            defect("field", item + ": kind '" + kind + "' (want seam, cli_only or divergent)");
            continue;
        }
        ++commandCounts[kind];
        scanHops(root, item, "cli", v["cli"], true, cache);
        if (kind == "seam") {
            scanHops(root, item, "gui", v["gui"], true, cache);
            if (v["seam"].asString().empty()) defect("field", item + ": a seam command names its entry point (`seam`)");
            if (!v["golden"].asBool(false)) defect("field", item + ": a seam command has a golden case (`golden`: true)");
        } else if (kind == "divergent") {
            scanHops(root, item, "gui", v["gui"], true, cache);
            if (v["reason"].asString().empty()) defect("field", item + ": a divergent entry gives its reason");
        } else if (v.contains("gui")) {
            defect("field", item + ": a cli_only command has no GUI counterpart (`gui` must be absent)");
        }
    }
    // ---- IA entries ----
    for (const auto& [i, v] : items.asObject()) {
        const std::string kind = v["kind"].asString();
        if (!kIaKinds.count(kind)) {
            defect("field", i + ": kind '" + kind + "' (want seam, divergent or exempt)");
            continue;
        }
        ++iaCounts[kind];
        const std::string cmd = v["command"].asString();
        if (kind == "seam") {
            if (commands[cmd]["kind"].asString() != "seam") defect("field", i + ": a seam IA item names a seam command (got '" + cmd + "')");
        } else if (kind == "divergent") {
            if (!cmd.empty() && !commands.contains(cmd)) defect("stale", i + ": names the unknown studio command '" + cmd + "'");
            scanHops(root, i, "gui", v["gui"], true, cache);
            if (v["reason"].asString().empty()) defect("field", i + ": a divergent entry gives its reason");
        } else {
            const std::string cls = v["class"].asString();
            if (!classes.contains(cls) || classes[cls].asString().empty()) defect("class", i + ": unknown exemption class '" + cls + "'");
        }
    }

    // ---- studio action audit rows the parity map disagrees with (the audit keeps its own input). MG-893: every such
    // row carries `audit_reason` on its parity map entry; a reason on an entry that agrees is stale. ----
    std::vector<std::string> disagreements;
    std::set<std::string> disagreeing;
    for (const auto& [i, cov] : audit["ia"].asObject()) {
        if (!items.contains(i)) continue;
        const std::string a = cov.asString();
        const Json& v = items[i];
        const std::string kind = v["kind"].asString();
        const std::string mapped = kind == "exempt" ? "exempt:" + v["class"].asString() : kind + ":" + v["command"].asString();
        const bool auditStudio = a.rfind("studio:", 0) == 0;
        bool agree = true;
        if (kind == "seam") agree = a == "studio:" + v["command"].asString();
        else if (kind == "divergent") agree = !auditStudio;  // the audit counts a CLI route the parity map shows reaches other code
        else agree = !auditStudio;
        if (agree) continue;
        disagreeing.insert(i);
        const std::string why = v["audit_reason"].isString() ? v["audit_reason"].asString() : std::string();
        if (why.empty())
            defect("audit", i + ": the audit names " + a + " but the map shows " + mapped + "; correct a map or give `audit_reason`");
        disagreements.push_back("| " + i + " | `" + a + "` | `" + mapped + "` | " + cell(why) + " |");
    }
    for (const auto& [i, v] : items.asObject())
        if (v.contains("audit_reason") && !disagreeing.count(i))
            defect("audit", i + ": `audit_reason` is stale (the audit and the parity map agree)");

    // ---- report ----
    std::ostringstream r;
    r << "# CLI-GUI service-seam parity report (MG-732)\n\n"
      << "Generated by `mg_core_tests r6_cli_parity_check map <root> --write` from `" << kMapPath
      << "` (hand-edited); do not edit this page. The check (`governance.r6_cli_parity`) fails when an IA action or dialog or a "
         "studio command has no entry, when an entry names one that no longer exists, when a field or exemption class is "
         "missing, when a named file does not contain its named call (static scan) or when this page is stale. These are "
         "verification checks by construction: report them in the method section, never as claim support.\n\n";
    r << "## Counts\n\n| scope | seam | cli_only | divergent | exempt | total |\n|---|---|---|---|---|---|\n";
    r << "| studio commands | " << commandCounts["seam"] << " | " << commandCounts["cli_only"] << " | " << commandCounts["divergent"]
      << " | - | " << commands.size() << " |\n";
    r << "| IA actions and dialogs | " << iaCounts["seam"] << " | - | " << iaCounts["divergent"] << " | " << iaCounts["exempt"] << " | "
      << items.size() << " |\n\n";
    r << "## Seam commands (golden and repeat-identity tested)\n\n| command | shared entry point | CLI route | GUI route |\n|---|---|---|---|\n";
    for (const auto& [c, v] : commands.asObject())
        if (v["kind"].asString() == "seam")
            r << "| `" << c << "` | " << cell(v["seam"].asString()) << " | " << hopText(v["cli"]) << " | " << hopText(v["gui"]) << " |\n";
    r << "\n## Divergent pairs (known gaps, engineering follow-ups; never counted as parity)\n\n| item | studio command | GUI route | CLI route | reason |\n|---|---|---|---|---|\n";
    for (const auto& [c, v] : commands.asObject())
        if (v["kind"].asString() == "divergent")
            r << "| `studio:" << c << "` | `" << c << "` | " << hopText(v["gui"]) << " | " << hopText(v["cli"]) << " | " << cell(v["reason"].asString()) << " |\n";
    for (const auto& [i, v] : items.asObject())
        if (v["kind"].asString() == "divergent") {
            const std::string cmd = v["command"].asString();
            r << "| `" << i << "` | " << (cmd.empty() ? std::string("-") : "`" + cmd + "`") << " | " << hopText(v["gui"]) << " | "
              << (cmd.empty() ? std::string("-") : hopText(commands[cmd]["cli"])) << " | " << cell(v["reason"].asString()) << " |\n";
        }
    r << "\n## Studio action audit rows the parity map disagrees with\n\n"
      << "The studio action audit (`" << kAuditMapPath << "`, MG-694) keeps its own input. Rows where it names a studio command "
      << "that the parity map shows reaches different code, or no command, are kept here with the reason both readings stand "
      << "(`audit_reason` in the parity map, MG-893): the audit counts whether a headless command does the same user task, the "
         "parity map whether the same code runs. A row without a reason, or a reason without a row, fails the check.\n\n"
      << "| IA item | audit coverage | parity map | reason |\n|---|---|---|---|\n";
    for (const auto& d : disagreements) r << d << "\n";
    if (disagreements.empty()) r << "| - | - | - | - |\n";
    r << "\n## Exempt IA items by class\n\n| class | items | reason |\n|---|---|---|\n";
    for (const auto& [cls, why] : classes.asObject()) {
        int n = 0;
        for (const auto& [i, v] : items.asObject())
            if (v["kind"].asString() == "exempt" && v["class"].asString() == cls) ++n;
        r << "| " << cls << " | " << n << " | " << cell(why.asString()) << " |\n";
    }
    r << "\n## cli_only commands\n\n";
    {
        std::string line;
        for (const auto& [c, v] : commands.asObject())
            if (v["kind"].asString() == "cli_only") line += (line.empty() ? "`" : ", `") + c + "`";
        r << line << "\n";
    }
    const std::string report = r.str();
    const fs::path reportPath = reportFile;
    if (write) {
        writeFile(reportPath, report);
        std::printf("written: %s\n", kReportPath);
    } else if (noCr(readFile(reportPath)) != report) {
        defect("report", std::string(kReportPath) + " is stale: regenerate it with `r6_cli_parity_check map <root> --write`");
    }
    if (g_defects || g_failures) {
        std::printf("r6_cli_parity_check: FAILED map (%d defects)\n", g_defects);
        return 1;
    }
    std::printf("r6_cli_parity_check: OK map commands=%zu ia=%zu divergent=%d seam=%d exempt=%d audit_disagreements=%zu\n", commands.size(),
                items.size(), commandCounts["divergent"] + iaCounts["divergent"], commandCounts["seam"], iaCounts["exempt"], disagreements.size());
    return 0;
}

// ============================ mode planted (US1 scenarios 2-4) ============================
// Each planted map copies the committed one with one defect; the map check must fail naming the defect kind.
int modePlanted(const fs::path& root, const fs::path& scratch) {
    const Json real = loadJson(root / kMapPath);
    if (g_failures) return 1;
    struct Plant {
        std::string kind;
        std::function<void(Json&)> edit;
    };
    std::vector<Plant> plants = {
        {"scan", [](Json& m) { m["commands"]["branch merge"]["gui"].mutArray()[0]["calls"].mutArray()[0] = Json("noSuchSeamCall("); }},
        {"unmapped", [](Json& m) { m["commands"].mutObject().erase("history search"); }},
        {"stale", [](Json& m) {
             Json e = Json::object();
             e["kind"] = "cli_only";
             e["cli"] = m["commands"]["info"]["cli"];
             m["commands"]["no such command"] = e;
         }},
        {"class", [](Json& m) {
             for (auto& [k, v] : m["ia"].mutObject())
                 if (v["kind"].asString() == "exempt") {
                     v["class"] = "no_such_class";
                     break;
                 }
         }},
        {"field", [](Json& m) { m["commands"]["role run"]["reason"] = Json(""); }},
        // MG-893: a disagreement row without its reason, and a reason on an entry that agrees.
        {"audit-missing", [](Json& m) { m["ia"]["action:actionUndo"].mutObject().erase("audit_reason"); }},
        {"audit-stale", [](Json& m) { m["ia"]["action:actionRestoreVersion"]["audit_reason"] = Json("planted stale reason"); }},
    };
    int n = 0;
    for (const auto& p : plants) {
        Json m = real;
        p.edit(m);
        const fs::path file = scratch / ("planted-" + p.kind + ".json");
        writeFile(file, m.dump(2));
        g_defects = 0;
        std::printf("-- planted %s:\n", p.kind.c_str());
        // The report is compared with the committed one only for an unchanged map; give each plant its own report file.
        const fs::path report = scratch / ("planted-" + p.kind + ".md");
        modeMap(root, true, file, report);  // write mode: only the map defects count
        const int defects = g_defects;
        EXPECT(defects > 0, "planted " + p.kind + ": the map check fails");
        ++n;
    }
    g_defects = 0;
    if (g_failures) return 1;
    std::printf("r6_cli_parity_check: OK planted %d\n", n);
    return 0;
}

// ============================ fixtures (golden and in-process repeat) ============================
mg::Composition song(int bar1, int bar2) {
    mg::Composition c;
    c.title = "Parity check";
    for (int i = 0; i < 2; ++i) {
        mg::Section s;
        s.label = i == 0 ? "verse" : "chorus";
        s.type = s.label;
        s.startBar = i * 4;
        s.bars = 4;
        c.sections.push_back(s);
    }
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = mg::TrackRole::Lead;
    for (int bar = 0; bar < 8; ++bar) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = bar * 1920;
        n.duration = 960;
        n.pitch = 60 + bar + (bar == 1 ? bar1 : 0) + (bar == 2 ? bar2 : 0);
        n.velocity = 90;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

// A workspace whose ids and times derive from a fixed seed and clock, so two fixtures built the same way are identical
// (same revision ids), and the direct route and the CLI route start from equal stores.
struct Fixture {
    std::shared_ptr<ws::MemoryWorkspaceStore> store = std::make_shared<ws::MemoryWorkspaceStore>();
    std::uint64_t state = 0x5EED;
    std::int64_t ms = 1767225600000;  // 2026-01-01T00:00:00Z
    ws::IdGenerator ids{[this] { return ms++; },
                        [this](std::uint8_t* out, std::size_t n) {
                            for (std::size_t i = 0; i < n; ++i) {
                                state = state * 6364136223846793005ull + 1442695040888963407ull;
                                out[i] = static_cast<std::uint8_t>(state >> 33);
                            }
                            return true;
                        }};
    ws::WorkspaceService::Clock clock = [] { return ws::parseUtc("2026-01-01T00:00:00.000Z").value(); };
    std::string candidate, candidateHash, firstRevision;

    ws::WorkspaceService service() { return ws::WorkspaceService::open(*store, ids, clock).value(); }
    bool commit(const std::string& branch, const mg::Composition& c) {
        auto svc = service();
        auto head = svc.snapshot(branch);
        if (!head.ok()) return false;
        ws::ChangeRequest r;
        r.branch = branch;
        r.baseToken = head->token.str();
        r.proposed = ws::envelopeFromScore(c).value();
        r.kind = ws::ChangeKind::ManualEdit;
        r.reason = "fixture edit";
        return svc.commit(r, ws::Actor::user()).ok();
    }
    // main: base song, then bar 2 changed; draft `idea` forked from the base with bar 1 changed (a clean merge); an
    // assistant candidate (bar 1 up by 5) on its own draft branch, saved as the studio saves candidates.
    explicit Fixture(bool withCandidate = true) {
        auto created = ws::WorkspaceService::create(*store, "Parity check", ids, clock);
        if (!created.ok()) return;
        commit("main", song(0, 0));
        firstRevision = service().snapshot("main").value().revision.id.str();
        auto svc = service();
        svc.createBranch("idea", ws::BranchKind::Draft, "main", ws::Actor::user());
        commit("idea", song(3, 0));
        if (withCandidate) {
            auto head = svc.snapshot("main").value();
            auto saved = ws::saveCandidate(svc, head, "assistant/c", ws::envelopeFromScore(song(5, 0)).value(), "assistant", "assistant candidate");
            if (saved.ok()) {
                candidate = saved->revision.str();
                candidateHash = saved->hash;
            }
        }
        commit("main", song(0, 2));
    }
    ws::Snapshot head(const std::string& branch = "main") { return service().snapshot(branch).value(); }
    std::string hashAt(const std::string& revision) {
        auto s = service().snapshotAt(revision);
        return s.ok() ? s->revision.envelopeHash : std::string("?");
    }
};

st::Host hostFor(const std::shared_ptr<ws::MemoryWorkspaceStore>& store) {
    st::Host h;
    h.askPerson = [](const std::string&) { return std::optional<std::string>("yes"); };  // the person, as in the window
    h.program = "r6_cli_parity_check";
    h.openProject = [store](const std::string& dir, bool, bool) -> mg::Result<st::ProjectAccess> {
        if (dir != "p") return mg::Result<st::ProjectAccess>::fail("ws.cli.not_found", "no such test project");
        st::ProjectAccess a;
        a.store = store;
        return a;
    };
    return h;
}

struct RunOut {
    int code = -1;
    std::string out, err;
    Json env;
    const Json& result() const { return env["result"]; }
};
RunOut studio(std::vector<std::string> args, const std::shared_ptr<ws::MemoryWorkspaceStore>& store) {
    std::ostringstream out, err;
    std::istringstream in;
    RunOut r;
    for (const char* a : {"--project", "p", "--clock", kClock, "--seed", "1", "--json"}) args.push_back(a);
    r.code = st::run(args, hostFor(store), out, err, in);
    r.out = out.str();
    r.err = err.str();
    auto j = Json::parse(r.out);
    if (j.ok()) r.env = j.value();
    return r;
}
std::string describe(const RunOut& r) { return "exit " + std::to_string(r.code) + " " + r.out.substr(0, 600) + " " + r.err.substr(0, 300); }

std::map<std::string, std::string> fileHashes(const fs::path& dir) {
    std::map<std::string, std::string> out;
    std::error_code ec;
    if (!fs::is_directory(dir, ec)) return out;
    for (const auto& e : fs::recursive_directory_iterator(dir, ec))
        if (e.is_regular_file()) out[mg::pathToUtf8(fs::relative(e.path(), dir).generic_string())] = mg::sha256Hex(readFile(e.path()));
    return out;
}

// ============================ mode golden ============================
// One case per golden seam command: the CLI route (studio::run, the command core of midigenesis_ws) on fixture A and
// the GUI's seam calls (as src/gui/document.cpp, history_search_dialog.cpp and mainwindow.cpp make them) on an equal
// fixture B; the compared values must be equal.
// MG-2107: the region locks of a song as `id|scope|start|end|tracks|kinds|reason` lines (the compared lock state).
std::string regionLockLines(const mg::Composition& c) {
    std::string out;
    auto locks = mg::regionLocksOf(c);
    if (!locks.ok()) return "malformed";
    for (const auto& l : locks.value()) {
        std::string tracks;
        for (auto id : l.tracks) tracks += (tracks.empty() ? "" : ",") + std::to_string(id);
        out += l.id + "|" + l.scope + "|" + std::to_string(l.start) + "|" + std::to_string(l.end) + "|" + tracks + "|" +
               std::to_string(int(l.kinds)) + "|" + l.reason + "\n";
    }
    return out;
}

// MG-2107: the five region locks of the Region Lock panel (section, track, chord, note, range) as `studio lock add`
// arguments and as the request the panel builds (bars 0-based, end exclusive; the fixture's track id is 1).
struct RegionCase {
    std::vector<std::string> args;
    mg::arrange::RegionLockRequest request;
};
std::vector<RegionCase> regionCases() {
    using mg::arrange::RegionScope;
    std::vector<RegionCase> v;
    auto req = [](RegionScope s, std::size_t section, int a, int b, std::vector<mg::StableId> tracks, const char* reason) {
        mg::arrange::RegionLockRequest r;
        r.scope = s;
        r.section = section;
        r.startBar = a;
        r.endBar = b;
        r.tracks = std::move(tracks);
        r.reason = reason;
        return r;
    };
    v.push_back({{"--scope", "section", "--section", "chorus", "--reason", "approved chorus"}, req(RegionScope::Section, 1, 0, 0, {}, "approved chorus")});
    v.push_back({{"--scope", "track", "--start-bar", "0", "--end-bar", "2", "--tracks", "1", "--reason", "lead intro"},
                 req(RegionScope::Track, 0, 0, 2, {1}, "lead intro")});
    v.push_back({{"--scope", "chord", "--start-bar", "2", "--end-bar", "4", "--reason", "chords fixed"}, req(RegionScope::Chord, 0, 2, 4, {}, "chords fixed")});
    v.push_back({{"--scope", "note", "--start-bar", "4", "--end-bar", "6", "--tracks", "1", "--reason", "hook notes"},
                 req(RegionScope::Note, 0, 4, 6, {1}, "hook notes")});
    v.push_back({{"--scope", "range", "--start-bar", "6", "--end-bar", "8", "--reason", "outro"}, req(RegionScope::Range, 0, 6, 8, {}, "outro")});
    return v;
}

struct GoldenCase {
    std::string command;
    std::function<std::pair<std::string, std::string>()> run;  // {cli value, direct value}
};

int modeGolden(const fs::path& root, const fs::path& scratch, const fs::path& transcriptFile) {
    const Json map = loadJson(root / kMapPath);
    if (g_failures) return 1;
    std::vector<GoldenCase> cases;
    cases.push_back({"branch merge", [] {
                         Fixture a, b;
                         RunOut r = studio({"studio", "branch", "merge", "--branch", "main", "--from", "idea", "--base-revision",
                                            a.head().revision.id.str()},
                                           a.store);
                         EXPECT(r.code == 0, "merge through the CLI " + describe(r));
                         auto svc = b.service();
                         auto bridge = ws::DocumentBridge::attach(svc, "main");
                         auto staged = ws::stageMerge(svc, bridge->head().branch.id.str(), "idea", ws::MergeScope{});
                         std::string direct = "?";
                         if (staged.ok()) {
                             auto c = ws::commitMerge(bridge.value(), staged.value(), "Merge from idea");
                             if (c.ok()) direct = b.hashAt(c->revision.str());
                         }
                         return std::make_pair(r.result()["result"]["envelope_hash"].asString(), direct);
                     }});
    cases.push_back({"branch promote", [] {
                         Fixture a, b;
                         RunOut r = studio({"studio", "branch", "promote", "--branch", "main", "--promote", "--candidate", a.candidate, "--hash",
                                            a.candidateHash, "--base-revision", a.head().revision.id.str()},
                                           a.store);
                         EXPECT(r.code == 0, "promote through the CLI " + describe(r));
                         auto svc = b.service();
                         auto bridge = ws::DocumentBridge::attach(svc, "main");
                         auto staged = ws::stagePromotion(svc, bridge->head().branch.id.str(), b.candidate, b.candidateHash);
                         std::string direct = "?";
                         if (staged.ok()) {
                             auto c = ws::commitPromotion(bridge.value(), staged.value(), "promote candidate");
                             if (c.ok()) direct = b.hashAt(c->revision.str());
                         }
                         return std::make_pair(r.result()["result"]["envelope_hash"].asString(), direct);
                     }});
    cases.push_back({"revision restore", [] {
                         Fixture a, b;
                         RunOut r = studio({"studio", "revision", "restore", "--target", a.firstRevision, "--base-revision", a.head().revision.id.str()},
                                           a.store);
                         EXPECT(r.code == 0, "restore through the CLI " + describe(r));
                         auto svc = b.service();
                         auto bridge = ws::DocumentBridge::attach(svc, "main");
                         std::string direct = "?";
                         auto p = ws::previewRestore(svc, bridge->head().branch.id.str(), b.firstRevision);
                         if (p.ok()) {
                             auto c = ws::restoreVersion(bridge.value(), b.firstRevision, "restore " + b.firstRevision);
                             if (c.ok()) direct = b.hashAt(c->revision.str());
                         }
                         return std::make_pair(r.result()["content_hash"].asString(), direct);
                     }});
    cases.push_back({"plan apply", [root] {
                         Fixture a, b;
                         const fs::path mgl = root / "tests/fixtures/r6/main/songs/main-02.mgl";
                         RunOut r = studio({"studio", "plan", "apply", "--mgl", mg::pathToUtf8(mgl), "--replace", "--base-revision",
                                            a.head().revision.id.str()},
                                           a.store);
                         EXPECT(r.code == 0, "plan apply through the CLI " + describe(r));
                         auto svc = b.service();
                         auto bridge = ws::DocumentBridge::attach(svc, "main");
                         ws::CompileRequest req{readFile(mgl), static_cast<std::uint64_t>(r.result()["seed"].asInt(1)) + g_plantSeedOffset, bridge->token(),
                                                "compile MGL plan"};
                         auto c = ws::compilePlan(bridge.value(), req);
                         return std::make_pair(r.result()["content_hash"].asString(), c.ok() ? b.hashAt(c->revision.str()) : std::string("?"));
                     }});
    cases.push_back({"branch switch", [] {
                         Fixture a, b;
                         RunOut r = studio({"studio", "branch", "switch", "--branch", "idea"}, a.store);
                         EXPECT(r.code == 0, "switch through the CLI " + describe(r));
                         auto svc = b.service();
                         auto t = ws::resolveSwitchTarget(svc, "idea");
                         Json direct = Json::object();
                         if (t.ok()) {
                             direct["revision"] = t->head.revision.id.str();
                             direct["content_hash"] = t->head.revision.envelopeHash;
                             direct["undo_depth"] = Json(static_cast<std::uint64_t>(t->undo.undoDepth));
                             direct["redo_depth"] = Json(static_cast<std::uint64_t>(t->undo.redoDepth));
                         }
                         Json cli = Json::object();
                         cli["revision"] = r.result()["head"]["revision"];
                         cli["content_hash"] = r.result()["head"]["content_hash"];
                         cli["undo_depth"] = r.result()["undo"]["undo_depth"];
                         cli["redo_depth"] = r.result()["undo"]["redo_depth"];
                         return std::make_pair(cli.dump(), direct.dump());
                     }});
    // MG-3549: Edit > Tuning applies theory::setSongTuning to the shown song as one gesture (StudioDocument::apply, then
    // the autosave's DocumentBridge::edit); the CLI applies it and commits the same envelope. The labels differ by
    // design, so the score hash is compared.
    cases.push_back({"edit tuning", [] {
                         Fixture a, b;
                         RunOut r = studio({"studio", "edit", "tuning", "--tuning", "drop_c", "--base-revision", a.head().revision.id.str()}, a.store);
                         EXPECT(r.code == 0, "edit tuning through the CLI " + describe(r));
                         auto svc = b.service();
                         auto bridge = ws::DocumentBridge::attach(svc, "main");
                         std::string direct = "?";
                         if (bridge.ok()) {
                             mg::Composition next = bridge->head().envelope.score;
                             if (mg::theory::setSongTuning(next, "drop_c").ok())
                                 if (auto c = bridge->edit(std::move(next), "Set tuning"); c.ok())
                                     if (auto s = b.service().snapshotAt(c->revision.str()); s.ok()) direct = s->revision.scoreHash;
                         }
                         return std::make_pair(r.result()["score_hash"].asString(), direct);
                     }});
    // MG-3831: Edit > Mark selection as hook applies analysis::markHook to the shown song as one gesture; the CLI commits
    // the same envelope.
    cases.push_back({"edit hook", [] {
                         Fixture a, b;
                         const auto part = a.head().envelope.score.tracks.front().id;
                         RunOut r = studio({"studio", "edit", "hook", "--track", std::to_string(part), "--start-bar", "0", "--end-bar", "4", "--base-revision",
                                            a.head().revision.id.str()}, a.store);
                         EXPECT(r.code == 0, "edit hook through the CLI " + describe(r));
                         auto svc = b.service();
                         auto bridge = ws::DocumentBridge::attach(svc, "main");
                         std::string direct = "?";
                         if (bridge.ok()) {
                             mg::Composition next = bridge->head().envelope.score;
                             if (mg::analysis::markHook(next, part, 0, 4).ok())
                                 if (auto c = bridge->edit(std::move(next), "Mark hook"); c.ok())
                                     if (auto s = b.service().snapshotAt(c->revision.str()); s.ok()) direct = s->revision.scoreHash;
                         }
                         return std::make_pair(r.result()["score_hash"].asString(), direct);
                     }});
    // MG-4123: Edit > Fit words to melody saves gen::fitLyricToTrack on the shown song as one gesture; the CLI commits the
    // same envelope. The labels differ by design, so the score hash is compared.
    cases.push_back({"lyric fit", [] {
                         Fixture a, b;
                         const auto part = a.head().envelope.score.tracks.front().id;
                         RunOut r = studio({"studio", "lyric", "fit", "--track", std::to_string(part), "--lyrics", "'la-la 'la", "--base-revision",
                                            a.head().revision.id.str()}, a.store);
                         EXPECT(r.code == 0, "lyric fit through the CLI " + describe(r));
                         auto svc = b.service();
                         auto bridge = ws::DocumentBridge::attach(svc, "main");
                         std::string direct = "?";
                         if (bridge.ok()) {
                             mg::Composition next = bridge->head().envelope.score;
                             if (mg::gen::fitLyricToTrack(next, part, "'la-la 'la").ok())
                                 if (auto c = bridge->edit(std::move(next), "Fit words to melody"); c.ok())
                                     if (auto s = b.service().snapshotAt(c->revision.str()); s.ok()) direct = s->revision.scoreHash;
                         }
                         return std::make_pair(r.result()["score_hash"].asString(), direct);
                     }});
    // MG-4341: Edit > Private parts and `studio private` give the same change to WorkspaceService::changePrivateMarks. The compared
    // value is the list of marks in words; who set a mark and when is left out.
    auto markWords = [](Fixture& f) {
        const auto c = f.head().envelope.score;
        const mg::PrivateMarks marks = mg::privateMarksOf(c);
        std::string out = "state " + std::to_string(static_cast<int>(marks.state));
        for (const auto& m : marks.marks) out += "; " + m.id + " " + mg::describePrivateMark(m, c);
        return out;
    };
    auto markBars = [](Fixture& a, Fixture& b) {
        const auto part = a.head().envelope.score.tracks.front().id;
        RunOut r = studio({"studio", "private", "add", "--kind", "bars", "--tracks", std::to_string(part), "--start-bar", "0", "--end-bar", "2"}, a.store);
        EXPECT(r.code == 0, "private add through the CLI " + describe(r));
        mg::PrivateMarkPlace place;
        place.kind = mg::PrivateMarkKind::Bars;
        place.tracks = {part};
        place.startBar = 0;
        place.endBar = 2;
        ws::PrivateMarksChange step;
        step.branch = "main";
        if (auto m = mg::privateMarkFor(b.head().envelope.score, place); m.ok()) step.add = std::move(m).take();
        EXPECT(step.add && b.service().changePrivateMarks(step, ws::Actor::user()).ok(), "private add through the service");
    };
    cases.push_back({"private add", [markWords, markBars] {
                         Fixture a, b;
                         markBars(a, b);
                         return std::make_pair(markWords(a), markWords(b));
                     }});
    cases.push_back({"private remove", [markWords, markBars] {
                         Fixture a, b;
                         markBars(a, b);
                         RunOut r = studio({"studio", "private", "remove", "--mark", "pm1", "--confirm-visible-to-ai"}, a.store);
                         EXPECT(r.code == 0, "private remove through the CLI " + describe(r));
                         ws::PrivateMarksChange step;
                         step.remove = {"pm1"};
                         EXPECT(b.service().changePrivateMarks(step, ws::Actor::user()).ok(), "private remove through the service");
                         return std::make_pair(markWords(a), markWords(b));
                     }});
    cases.push_back({"private settle", [markWords, markBars] {
                         Fixture a, b;
                         markBars(a, b);
                         RunOut r = studio({"studio", "private", "settle"}, a.store);
                         EXPECT(r.code == 0, "private settle through the CLI " + describe(r));
                         ws::PrivateMarksChange step;
                         step.settle = true;
                         EXPECT(b.service().changePrivateMarks(step, ws::Actor::user()).ok(), "private settle through the service");
                         return std::make_pair(markWords(a), markWords(b));
                     }});
    // MG-2107: the Region Lock panel adds each lock with arrange::addRegionLock (StudioDocument::apply, then the
    // autosave's DocumentBridge::edit) and removes it with arrange::removeRegionLock; `studio lock add|remove --kind region`
    // commits the same change. The compared value is the song's region locks after five adds, and after five removes.
    auto lockState = [](bool remove) {
        Fixture a, b;
        std::string cli, direct;
        for (const auto& rc : regionCases()) {
            std::vector<std::string> args = {"studio", "lock", "add", "--kind", "region"};
            args.insert(args.end(), rc.args.begin(), rc.args.end());
            args.insert(args.end(), {"--base-revision", a.head().revision.id.str()});
            RunOut r = studio(args, a.store);
            EXPECT(r.code == 0, "lock add --scope " + rc.args[1] + " through the CLI " + describe(r));
            auto svc = b.service();
            auto bridge = ws::DocumentBridge::attach(svc, "main");
            if (bridge.ok()) {
                mg::Composition next = bridge->head().envelope.score;
                if (mg::arrange::addRegionLock(next, rc.request).ok()) (void)bridge->edit(std::move(next), "Lock region");
            }
        }
        if (remove)
            for (const char* id : {"rl2", "rl4", "rl1", "rl5", "rl3"}) {
                RunOut r = studio({"studio", "lock", "remove", "--kind", "region", "--lock", id, "--allow-lock-override", "--base-revision",
                                   a.head().revision.id.str()},
                                  a.store);
                EXPECT(r.code == 0, std::string("lock remove ") + id + " through the CLI " + describe(r));
                auto svc = b.service();
                auto bridge = ws::DocumentBridge::attach(svc, "main");
                if (bridge.ok()) {
                    mg::Composition next = bridge->head().envelope.score;
                    if (mg::arrange::removeRegionLock(next, id).ok()) (void)bridge->edit(std::move(next), "Remove region lock");
                }
                // the state after each removal, so the compared value is never empty
                cli += std::string("after remove ") + id + ":\n" + regionLockLines(a.head().envelope.score);
                direct += std::string("after remove ") + id + ":\n" + regionLockLines(b.head().envelope.score);
            }
        const std::string cliEnd = regionLockLines(a.head().envelope.score);
        EXPECT(remove ? cliEnd.empty() : std::count(cliEnd.begin(), cliEnd.end(), '\n') == 5, "lock state after the CLI steps: " + cliEnd);
        if (!remove) {
            cli = cliEnd;
            direct = regionLockLines(b.head().envelope.score);
        }
        return std::make_pair(cli, direct);
    };
    cases.push_back({"lock add", [lockState] { return lockState(false); }});
    cases.push_back({"lock remove", [lockState] { return lockState(true); }});
    // MG-4263: the preview and the removal of one assistant's draft: the code of the plan, then what is left.
    cases.push_back({"storage cleanup", [] {
                         Fixture a, b;
                         RunOut shown = studio({"studio", "storage", "cleanup", "--drafts", a.candidate}, a.store);
                         EXPECT(shown.code == 0, "storage cleanup preview through the CLI " + describe(shown));
                         const std::string code = shown.result()["plan"]["code"].asString();
                         RunOut gone = studio({"studio", "storage", "cleanup", "--drafts", a.candidate, "--confirm", code}, a.store);
                         EXPECT(gone.code == 0 && gone.result()["removed"].asBool(), "storage cleanup through the CLI " + describe(gone));
                         const std::string cli = code + (a.hashAt(a.candidate) == "?" ? " removed" : " kept");
                         std::string direct;
                         auto svc = b.service();
                         {
                             auto rd = b.store->read();
                             if (rd.ok())
                                 if (auto plan = ws::previewCleanup(*rd.value(), {ws::RevisionId::parse(b.candidate).value()}, true); plan.ok()) direct = plan->code;
                         }
                         const auto done = svc.cleanupCandidates({ws::RevisionId::parse(b.candidate).value()}, direct, ws::Actor::user());
                         EXPECT(done.ok(), "the window's removal");
                         direct += b.hashAt(b.candidate) == "?" ? " removed" : " kept";
                         return std::make_pair(cli, direct);
                     }});
    cases.push_back({"history search", [] {
                         Fixture a, b;
                         RunOut r = studio({"studio", "history", "search", "--author", "user"}, a.store);
                         EXPECT(r.code == 0, "history search through the CLI " + describe(r));
                         auto svc = b.service();
                         auto index = ws::HistoryIndex::build(svc);
                         ws::HistoryQuery q;
                         q.authorType = ws::ActorKind::User;
                         Json direct = Json::array();
                         if (index.ok())
                             if (auto page = index->query(q); page.ok())
                                 for (const auto& e : page->entries) {
                                     Json j = Json::object();
                                     j["sequence"] = Json(e.sequence);
                                     j["revision"] = e.revision.str();
                                     j["operation"] = e.operation;
                                     j["summary"] = e.summary;
                                     direct.push(j);
                                 }
                         Json cli = Json::array();
                         for (const auto& e : r.result()["entries"].asArray()) {
                             Json j = Json::object();
                             j["sequence"] = e["sequence"];
                             j["revision"] = e["revision"];
                             j["operation"] = e["operation"];
                             j["summary"] = e["summary"];
                             cli.push(j);
                         }
                         EXPECT(direct.size() >= 3, "the fixture has user versions to find");
                         return std::make_pair(cli.dump(), direct.dump());
                     }});

    // MG-896: `studio consent record` and the studio window record and read consent through the one per-user store
    // (ws::recordSongConsent / findSongConsent / ConsentStoreFile provider grants; src/qt/consent.cpp is the window's
    // facade). The compared value is the grant as read back from the store (project id and anchor differ by song).
    auto grantText = [](ws::WorkspaceService& svc, const std::string& scope) {
        ws::ConsentStoreFile store(ws::resolveConsentStorePath());
        auto g = ws::findSongConsent(store, svc, scope, true, ws::parseUtc("2026-01-01T00:00:00.000Z").value());
        if (!g.ok() || !g.value()) return std::string("none");
        Json j = Json::object();
        j["scope"] = g.value()->scope;
        j["actor"] = g.value()->actor;
        j["recorded_at"] = g.value()->recordedAt;
        j["source"] = g.value()->source;
        return j.dump();
    };
    cases.push_back({"consent record", [grantText] {
                         Fixture a, b;
                         RunOut r = studio({"studio", "consent", "record", "--scope", "mock", "--i-agree"}, a.store);
                         EXPECT(r.code == 0, "consent record through the CLI " + describe(r));
                         auto sa = a.service();
                         auto sb = b.service();
                         ws::ConsentStoreFile store(ws::resolveConsentStorePath());
                         EXPECT(ws::recordSongConsent(store, sb, "mock", "cli", ws::parseUtc("2026-01-01T00:00:00.000Z").value()).ok(), "the direct song grant");
                         return std::make_pair(grantText(sa, "mock"), grantText(sb, "mock"));
                     }});
    // MG-1290: the answer about imported material, written by the CLI and by the window's facade call.
    cases.push_back({"consent rights", [] {
                         Fixture a, b;
                         for (Fixture* f : {&a, &b}) {
                             mg::Composition c = song(0, 0);
                             c.metadata[mg::kSourceKey] = "smf-import";
                             EXPECT(f->commit("main", c), "the imported fixture song");
                         }
                         RunOut r = studio({"studio", "consent", "rights", "--answer", "no"}, a.store);
                         EXPECT(r.code == 0, "consent rights through the CLI " + describe(r));
                         auto sa = a.service();
                         auto sb = b.service();
                         ws::ConsentStoreFile store(ws::resolveConsentStorePath());
                         EXPECT(ws::recordRightsAnswer(store, sb, "smf-import", false, "cli", ws::parseUtc("2026-01-01T00:00:00.000Z").value()).ok(), "the direct answer");
                         auto read = [&store](ws::WorkspaceService& svc) {
                             auto found = ws::findRightsAnswer(store, svc, "smf-import");
                             if (!found.ok() || !found.value()) return std::string("none");
                             return std::string(found.value()->yes ? "yes " : "no ") + found.value()->statement + " " + found.value()->actor + " " + found.value()->recordedAt;
                         };
                         const std::string cli = read(sa);
                         EXPECT(cli != "none", "the answer is in the store");
                         return std::make_pair(cli, read(sb));
                     }});
    // MG-4365: one command and the window's Revoke all write the same kind of entry; neither consent counts afterwards.
    cases.push_back({"consent withdraw", [grantText] {
                         Fixture a, b;
                         ws::ConsentStoreFile store(ws::resolveConsentStorePath());
                         const auto give = [&](Fixture& f) {
                             auto svc = f.service();
                             EXPECT(ws::recordSongConsent(store, svc, "mock", "cli", ws::parseUtc("2026-01-01T00:00:00.000Z").value()).ok(), "the song grant");
                             EXPECT(grantText(svc, "mock") != "none", "the grant counts before the withdrawal");
                         };
                         give(a);
                         RunOut r = studio({"studio", "consent", "withdraw"}, a.store);
                         EXPECT(r.code == 0 && r.result()["withdrawn"].asBool(false), "consent withdraw through the CLI " + describe(r));
                         auto sa = a.service();
                         const std::string cli = grantText(sa, "mock");
                         give(b);
                         EXPECT(store.withdraw(ws::Withdrawal::all("studio")).stored.ok(), "the direct withdrawal");
                         auto sb = b.service();
                         return std::make_pair(cli, grantText(sb, "mock"));
                     }});
    cases.push_back({"consent show", [grantText] {
                         Fixture a;
                         ws::ConsentStoreFile store(ws::resolveConsentStorePath());
                         // A persistent grant of the studio window (ConsentStore::grant -> recordProvider).
                         EXPECT(store.recordProvider("parity@example.invalid", "https://example.invalid:443", "m", "studio", ws::parseUtc("2026-01-01T00:00:00.000Z").value()).ok(),
                                "the window's provider grant");
                         RunOut r = studio({"studio", "consent", "show"}, a.store);
                         EXPECT(r.code == 0, "consent show through the CLI " + describe(r));
                         Json cli = Json::object();
                         cli["mock"] = r.result()["consents"].asArray()[0]["recorded"];
                         Json grants = Json::array();
                         for (const auto& g : r.result()["provider_grants"].asArray())
                             if (g["provider"].asString() == "parity@example.invalid") grants.push(g);
                         cli["provider_grants"] = grants;
                         auto sa = a.service();
                         Json direct = Json::object();
                         direct["mock"] = grantText(sa, "mock") != "none";
                         Json dg = Json::array();
                         for (const auto& g : store.providerGrants().value()) {
                             if (g.provider != "parity@example.invalid") continue;
                             Json e = Json::object();
                             e["provider"] = g.provider;
                             e["destination"] = g.destination;
                             e["model"] = g.model;
                             e["actor"] = g.actor;
                             e["recorded_at"] = g.recordedAt;
                             dg.push(e);
                         }
                         direct["provider_grants"] = dg;
                         EXPECT(dg.size() == 1, "the window's grant is in the store");
                         return std::make_pair(cli.dump(), direct.dump());
                     }});

    // MG-893: `studio export --format package --originality-screen` and the studio window's bundle export
    // (MainWindow::exportBundleTo: originalityScreen, no reference sources, no compose request in a workspace revision)
    // write the same bundle: every file's sha256 must be equal.
    cases.push_back({"export", [scratch] {
                         Fixture a, b;
                         const fs::path cliDir = scratch / "seam-export-cli", guiDir = scratch / "seam-export-gui";
                         std::error_code ec;
                         fs::remove_all(cliDir, ec);
                         fs::remove_all(guiDir, ec);
                         fs::create_directories(cliDir, ec);
                         fs::create_directories(guiDir, ec);
                         RunOut r = studio({"studio", "export", "--format", "package", "--originality-screen", "--out", mg::pathToUtf8(cliDir)},
                                           a.store);
                         EXPECT(r.code == 0, "export package --originality-screen through the CLI " + describe(r));
                         mg::exporter::BundleOptions opt;
                         opt.originalityScreen = true;
                         auto bb = mg::exporter::exportBundle(b.head().envelope.score, nullptr, mg::pathToUtf8(guiDir), "song", opt);
                         EXPECT(bb.ok(), "the studio window's bundle export");
                         auto dumpHashes = [](const std::map<std::string, std::string>& m) {
                             std::string s;
                             for (const auto& [k, v] : m) s += k + "=" + v + "\n";
                             return s;
                         };
                         const auto hc = fileHashes(cliDir / "song"), hg = fileHashes(guiDir / "song");
                         EXPECT(hc.count("originality_screen.json") == 1, "the CLI bundle has originality_screen.json");
                         return std::make_pair(dumpHashes(hc), dumpHashes(hg));
                     }});

    std::ostringstream t;
    t << "# cli.r6_parity_golden transcript (MG-732): command -> CLI value, direct (GUI seam) value, equal\n";
    std::set<std::string> covered;
    int n = 0;
    for (auto& c : cases) {
        auto [cli, direct] = c.run();
        const bool equal = !cli.empty() && cli == direct;
        covered.insert(c.command);
        ++n;
        const std::string shortCli = cli.size() > 80 ? mg::sha256Hex(cli) : cli;
        const std::string shortDirect = direct.size() > 80 ? mg::sha256Hex(direct) : direct;
        std::printf("GOLDEN %s cli=%s direct=%s %s\n", c.command.c_str(), shortCli.c_str(), shortDirect.c_str(), equal ? "equal" : "DIFFERENT");
        t << c.command << " -> cli " << shortCli << ", direct " << shortDirect << ", " << (equal ? "equal" : "DIFFERENT") << "\n";
        if (!equal) g_different.push_back(c.command);
        EXPECT(equal, "golden " + c.command + ": the CLI and the direct seam call give equal content");
    }
    for (const auto& [cmd, v] : map["commands"].asObject())
        if (v["kind"].asString() == "seam" && !covered.count(cmd)) {
            std::printf("PARITY golden_missing studio:%s has no golden case\n", cmd.c_str());
            ++g_failures;
        }

    // Default-options probe: `studio export --format package` without --originality-screen keeps its earlier output, so
    // against the window's bundle exactly the screen report and its manifest entry differ (FR-002).
    {
        Fixture a;
        const fs::path cliDir = scratch / "export-cli", guiDir = scratch / "export-gui";
        std::error_code ec;
        fs::create_directories(cliDir, ec);
        fs::create_directories(guiDir, ec);
        RunOut r = studio({"studio", "export", "--format", "package", "--out", mg::pathToUtf8(cliDir)}, a.store);
        EXPECT(r.code == 0, "export package through the CLI " + describe(r));
        mg::exporter::BundleOptions opt;
        opt.originalityScreen = true;  // MainWindow::exportBundleTo (no reference sources, no compose request in a workspace revision)
        auto b = mg::exporter::exportBundle(a.head().envelope.score, nullptr, mg::pathToUtf8(guiDir), "song", opt);
        EXPECT(b.ok(), "the studio window's bundle export");
        const auto hc = fileHashes(cliDir / "song"), hg = fileHashes(guiDir / "song");
        std::vector<std::string> same, differ;
        std::set<std::string> names;
        for (const auto& [k, v] : hc) names.insert(k);
        for (const auto& [k, v] : hg) names.insert(k);
        for (const auto& k : names) {
            auto x = hc.find(k), y = hg.find(k);
            (x != hc.end() && y != hg.end() && x->second == y->second ? same : differ).push_back(k);
        }
        std::string d;
        for (const auto& k : differ) d += (d.empty() ? "" : ",") + k;
        std::printf("PROBE export default options: %zu files equal, differ: %s\n", same.size(), d.c_str());
        t << "export (default-options probe) -> " << same.size() << " files byte-equal; differ: " << d << "\n";
        EXPECT(d == "manifest.json,originality_screen.json", "without the option exactly the originality screen and its manifest entry differ: " + d);
    }
    writeFile(transcriptFile, t.str());
    if (g_failures) return 1;
    std::printf("r6_cli_parity_check: OK golden %d\n", n);
    return 0;
}

// MG-2693: per-command parity proven by a plant. The plan-apply direct call compiles with seed + 1 (the CLI side is
// unchanged), so exactly plan apply must be DIFFERENT; then the planted map faults (unmapped, missing call, ...) run.
int modeGoldenPlanted(const fs::path& root, const fs::path& scratch, const fs::path& transcriptFile) {
    g_plantSeedOffset = 1;
    g_different.clear();
    std::printf("-- golden with the plan-apply direct seed + 1:\n");
    (void)modeGolden(root, scratch / "golden", transcriptFile);
    g_plantSeedOffset = 0;
    const std::vector<std::string> different = g_different;
    g_failures = 0;
    EXPECT(different == std::vector<std::string>{"plan apply"}, "planted divergence: exactly plan apply is DIFFERENT");
    if (g_failures) return 1;
    std::error_code ec;
    fs::create_directories(scratch / "map", ec);
    if (modePlanted(root, scratch / "map") != 0) return 1;
    std::printf("r6_cli_parity_check: OK golden-planted different=plan apply planted=map\n");
    return 0;
}

// ============================ processes (execute, repeat) ============================
std::string quoteArg(const std::string& s) {
    std::string o = "\"";
    for (char ch : s) {
        if (ch == '"') o += "\\\"";
        else o += ch;
    }
    return o + "\"";
}
struct Proc {
    int exit = -1;
    std::string out;
    Json env;
};
// Runs exe in `cwd` (fresh process); standard error goes to errFile.
Proc runProc(const std::string& exe, const std::vector<std::string>& args, const fs::path& cwd, const fs::path& errFile) {
    std::string cmd = quoteArg(exe);
    for (const auto& a : args) cmd += " " + quoteArg(a);
    Proc r;
    std::error_code ec;
    const fs::path before = fs::current_path(ec);
    fs::current_path(cwd, ec);
#ifdef _WIN32
    FILE* p = _popen(("\"" + cmd + " 2>" + quoteArg(errFile.string()) + "\"").c_str(), "rb");
#else
    FILE* p = popen((cmd + " 2>" + quoteArg(errFile.string())).c_str(), "r");
#endif
    if (p) {
        char buf[8192];
        std::size_t n;
        while ((n = std::fread(buf, 1, sizeof buf, p)) > 0) r.out.append(buf, n);
#ifdef _WIN32
        r.exit = _pclose(p);
#else
        const int s = pclose(p);
        r.exit = WIFEXITED(s) ? WEXITSTATUS(s) : -1;
#endif
    }
    fs::current_path(before, ec);
    auto j = Json::parse(r.out);
    if (j.ok()) r.env = j.value();
    return r;
}

// scripts.json: [{command, script, exit, files[]}]: the seam command, its script, the documented exit code and the
// fixture files copied beside the script.
struct ScriptRun {
    std::string command, script;
    int exit = 0;
    Json files;
};
std::vector<ScriptRun> loadScripts(const fs::path& root) {
    std::vector<ScriptRun> out;
    const Json m = loadJson(root / kScriptsDir / "scripts.json");
    for (const auto& s : m["scripts"].asArray())
        out.push_back({s["command"].asString(), s["script"].asString(), static_cast<int>(s["exit"].asInt(0)), s["files"]});
    return out;
}

// Fresh run folder: the script, its ops and fixture files, the seed song and an empty output folder `pkg`.
fs::path prepareRun(const fs::path& root, const fs::path& dir, const ScriptRun& s) {
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir / "ops", ec);
    fs::create_directories(dir / "pkg", ec);
    const fs::path src = root / kScriptsDir;
    fs::copy_file(src / s.script, dir / s.script, fs::copy_options::overwrite_existing, ec);
    for (const auto& e : fs::directory_iterator(src / "ops", ec)) fs::copy_file(e.path(), dir / "ops" / e.path().filename(), fs::copy_options::overwrite_existing, ec);
    for (const auto& f : s.files.asArray()) {
        const fs::path from = root / mg::pathFromUtf8(f.asString());
        fs::copy_file(from, dir / from.filename(), fs::copy_options::overwrite_existing, ec);
    }
    mg::saveProject(mg::pathToUtf8(dir / "seed.mgproj"), song(0, 0));
    return dir;
}
Proc runScript(const std::string& wsExe, const fs::path& dir, const ScriptRun& s) {
    return runProc(wsExe,
                   {"studio", "run", "--script", s.script, "--transcript", "transcript.jsonl", "--input", "seed.mgproj", "--clock", kClock, "--seed", "1",
                    "--json"},
                   dir, dir / "stderr.txt");
}

bool absent(const std::string& wsExe) {
    std::error_code ec;
    if (wsExe == "none" || !fs::exists(wsExe, ec)) {
        std::printf("skip: midigenesis_ws is not built in this configuration (Qt-free core build)\n");
        return true;
    }
    return false;
}

std::set<std::string> seamCommands(const fs::path& root) {
    std::set<std::string> out;
    const Json map = loadJson(root / kMapPath);
    for (const auto& [cmd, v] : map["commands"].asObject())
        if (v["kind"].asString() == "seam") out.insert(cmd);
    return out;
}

int modeExecute(const std::string& wsExe, const fs::path& root, const fs::path& scratch) {
    if (absent(wsExe)) {
        std::printf("r6_cli_parity_check: OK execute\n");
        return 0;
    }
    const auto scripts = loadScripts(root);
    std::set<std::string> seams = seamCommands(root), covered;
    for (const auto& s : scripts) {
        covered.insert(s.command);
        const fs::path dir = prepareRun(root, scratch / s.command.substr(0, s.command.find(' ')) / s.script, s);
        const Proc p = runScript(wsExe, dir, s);
        const std::string code = p.env["error"]["code"].asString();
        std::printf("EXECUTE %s (%s) -> exit %d%s\n", s.command.c_str(), s.script.c_str(), p.exit, code.empty() ? "" : (" " + code).c_str());
        EXPECT(p.exit == s.exit, s.script + ": exit " + std::to_string(p.exit) + " want the documented " + std::to_string(s.exit) + " " + p.out.substr(0, 400));
        if (s.exit == 0) EXPECT(p.env["result"]["outcome"].asString() == "completed", s.script + ": every line ok");
    }
    for (const auto& c : seams)
        if (!covered.count(c)) {
            std::printf("PARITY golden_missing studio:%s has no script fixture\n", c.c_str());
            ++g_failures;
        }
    if (g_failures) return 1;
    std::printf("r6_cli_parity_check: OK execute %zu\n", scripts.size());
    return 0;
}

// In process: the dry run's proposed content hash equals the committed one for every writing seam command. A command that also gives
// a report (`report`) is compared by that too: what it says would happen is what happens (MG-5347).
struct DryCase {
    std::string command;
    std::function<std::vector<std::string>(Fixture&)> args;
    std::function<std::string(const RunOut&)> hash;
    std::function<void(Fixture&)> prepare = {};  // done to the song and to its copy first
    std::function<std::string(const RunOut&)> report = {};
};

int modeRepeat(const std::string& wsExe, const fs::path& root, const fs::path& scratch, const fs::path& transcriptFile) {
    std::ostringstream t;
    t << "# cli.r6_studio_repeat_identity transcript (MG-732): script -> run 1 and run 2 exit, stdout sha256, identical; "
         "then dry-run vs committed content hash\n";
    int scripts = 0;
    if (!absent(wsExe)) {
        for (const auto& s : loadScripts(root)) {
            std::string outs[2];
            int exits[2] = {-1, -1};
            const fs::path dir = scratch / "repeat";
            for (int i = 0; i < 2; ++i) {
                prepareRun(root, dir, s);  // the same folder both times: paths in the output are equal
                const Proc p = runScript(wsExe, dir, s);
                outs[i] = p.out;
                exits[i] = p.exit;
            }
            const bool same = !outs[0].empty() && outs[0] == outs[1];
            ++scripts;
            std::printf("REPEAT %s -> exit %d/%d %s\n", s.script.c_str(), exits[0], exits[1], same ? "identical" : "DIFFERENT");
            t << s.script << " (" << s.command << ") -> exit " << exits[0] << "/" << exits[1] << ", stdout " << mg::sha256Hex(outs[0]) << " "
              << (same ? "identical" : "DIFFERENT " + mg::sha256Hex(outs[1])) << "\n";
            EXPECT(same && exits[0] == exits[1], s.script + ": two fresh runs with fixed --clock and --seed give byte-identical standard output");
        }
    }
    std::vector<DryCase> dry;
    auto mergeHash = [](const RunOut& r) { return r.result()["result"]["envelope_hash"].asString(); };
    auto contentHash = [](const RunOut& r) { return r.result()["content_hash"].asString(); };
    auto frameHash = [](const RunOut& r) { return r.env["content_hash"].asString(); };  // private add, remove and settle name the hash only there
    dry.push_back({"branch merge", [](Fixture&) { return std::vector<std::string>{"studio", "branch", "merge", "--branch", "main", "--from", "idea"}; },
                   mergeHash});
    dry.push_back({"branch promote",
                   [](Fixture& f) {
                       return std::vector<std::string>{"studio", "branch", "promote", "--branch", "main", "--promote", "--candidate", f.candidate, "--hash",
                                                       f.candidateHash};
                   },
                   mergeHash});
    dry.push_back({"revision restore", [](Fixture& f) { return std::vector<std::string>{"studio", "revision", "restore", "--target", f.firstRevision}; },
                   contentHash});
    const std::string mgl = mg::pathToUtf8(root / "tests/fixtures/r6/main/songs/main-02.mgl");
    dry.push_back({"plan apply", [mgl](Fixture&) { return std::vector<std::string>{"studio", "plan", "apply", "--mgl", mgl, "--replace"}; }, contentHash});
    dry.push_back({"edit tuning", [](Fixture&) { return std::vector<std::string>{"studio", "edit", "tuning", "--tuning", "drop_c"}; }, contentHash});
    dry.push_back({"edit hook", [](Fixture& f) {
                       return std::vector<std::string>{"studio", "edit", "hook", "--track", std::to_string(f.head().envelope.score.tracks.front().id), "--start-bar", "0", "--end-bar", "4"};
                   }, contentHash});
    // Locks and private marks (what a person protects), and the words fitted to a part.
    auto firstPart = [](Fixture& f) { return std::to_string(f.head().envelope.score.tracks.front().id); };
    auto lockArgs = [](Fixture&) {
        std::vector<std::string> args = {"studio", "lock", "add", "--kind", "region"};
        const auto cases = regionCases();
        args.insert(args.end(), cases.front().args.begin(), cases.front().args.end());
        return args;
    };
    auto withBase = [](Fixture& f, std::vector<std::string> args) {
        args.insert(args.end(), {"--base-revision", f.head().revision.id.str()});
        const RunOut r = studio(args, f.store);
        EXPECT(r.code == 0, "dry-run preparation " + args[1] + " " + args[2] + ": " + describe(r));
    };
    auto markArgs = [firstPart](Fixture& f) {
        return std::vector<std::string>{"studio", "private", "add", "--kind", "bars", "--tracks", firstPart(f), "--start-bar", "0", "--end-bar", "2"};
    };
    auto reportText = [](const RunOut& r) {  // the answer without the names of the stored version, which a dry run does not have
        static const std::set<std::string> stored = {"revision", "token", "sequence", "content_hash", "score_hash"};
        std::string text;
        if (r.result().isObject())
            for (const auto& [key, value] : r.result().asObject())
                if (!stored.count(key)) text += key + "=" + value.dump() + ";";
        return text;
    };
    auto lockFirst = [lockArgs, withBase](Fixture& f) { withBase(f, lockArgs(f)); };
    auto markFirst = [markArgs, withBase](Fixture& f) { withBase(f, markArgs(f)); };
    dry.push_back({"lock add", lockArgs, contentHash});
    dry.push_back({"lock remove", [](Fixture&) { return std::vector<std::string>{"studio", "lock", "remove", "--kind", "region", "--lock", "rl1", "--allow-lock-override"}; },
                   contentHash, lockFirst});
    dry.push_back({"lyric fit", [firstPart](Fixture& f) { return std::vector<std::string>{"studio", "lyric", "fit", "--track", firstPart(f), "--lyrics", "'la-la 'la"}; },
                   contentHash, {}, reportText});
    dry.push_back({"private add", markArgs, frameHash, {}, reportText});
    dry.push_back({"private remove", [](Fixture&) { return std::vector<std::string>{"studio", "private", "remove", "--mark", "pm1", "--confirm-visible-to-ai"}; },
                   frameHash, markFirst, reportText});
    dry.push_back({"private settle", [](Fixture&) { return std::vector<std::string>{"studio", "private", "settle"}; }, frameHash, markFirst, reportText});
    for (const auto& c : dry) {
        // midigenesis_ws serves a dry run a scratch copy of the song folder; here the copy is an equal fixture.
        Fixture f, copy;
        if (c.prepare) {
            c.prepare(f);
            c.prepare(copy);
        }
        const std::string before = f.head().revision.id.str();
        auto args = c.args(f);
        auto d = args;
        d.push_back("--dry-run");
        RunOut dr = studio(d, copy.store);
        EXPECT(dr.code == 0 && dr.env["dry_run"].asBool() && f.head().revision.id.str() == before, c.command + ": dry run exits 0 " + describe(dr));
        args.push_back("--base-revision");
        args.push_back(before);
        RunOut cr = studio(args, f.store);
        EXPECT(cr.code == 0, c.command + ": commit " + describe(cr));
        const std::string a = c.hash(dr), b = c.hash(cr), stored = f.hashAt(f.head().revision.id.str());
        const bool equal = !a.empty() && a == b && b == stored && stored != f.hashAt(before);  // the old version's hash would be no answer
        std::printf("DRYRUN %s proposed=%s committed=%s %s\n", c.command.c_str(), a.c_str(), b.c_str(), equal ? "equal" : "DIFFERENT");
        t << c.command << " -> dry-run " << a << ", committed " << b << ", stored head " << stored << ", " << (equal ? "equal" : "DIFFERENT") << "\n";
        EXPECT(equal, c.command + ": the dry run's proposed content hash equals the committed one");
        if (c.report) EXPECT(!c.report(dr).empty() && c.report(dr) == c.report(cr), c.command + ": the dry run's report equals the committed one");
    }
    writeFile(transcriptFile, t.str());
    if (g_failures) return 1;
    std::printf("r6_cli_parity_check: OK repeat scripts=%d dry_run=%zu\n", scripts, dry.size());
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_cli_parity_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    std::error_code ec;
    try {
        if (mode == "map" && (argc == 3 || (argc == 4 && std::string(argv[3]) == "--write"))) return modeMap(mg::pathFromUtf8(argv[2]), argc == 4);
        if (mode == "planted" && argc == 4) {
            const fs::path scratch = mg::pathFromUtf8(argv[3]);
            fs::remove_all(scratch, ec);
            fs::create_directories(scratch, ec);
            return modePlanted(mg::pathFromUtf8(argv[2]), scratch);
        }
        if (mode == "golden" && argc == 5) {
            const fs::path scratch = mg::pathFromUtf8(argv[3]);
            fs::remove_all(scratch, ec);
            fs::create_directories(scratch, ec);
            return modeGolden(mg::pathFromUtf8(argv[2]), scratch, mg::pathFromUtf8(argv[4]));
        }
        if (mode == "golden-planted" && argc == 5) {
            const fs::path scratch = mg::pathFromUtf8(argv[3]);
            fs::remove_all(scratch, ec);
            fs::create_directories(scratch / "golden", ec);
            return modeGoldenPlanted(mg::pathFromUtf8(argv[2]), scratch, mg::pathFromUtf8(argv[4]));
        }
        if ((mode == "execute" && argc == 5) || (mode == "repeat" && argc == 6)) {
            const fs::path scratch = mg::pathFromUtf8(argv[4]);
            fs::remove_all(scratch, ec);
            fs::create_directories(scratch, ec);
            if (mode == "execute") return modeExecute(argv[2], mg::pathFromUtf8(argv[3]), scratch);
            return modeRepeat(argv[2], mg::pathFromUtf8(argv[3]), scratch, mg::pathFromUtf8(argv[5]));
        }
    } catch (const std::exception& e) {
        std::printf("FAIL exception: %s\n", e.what());
        return 1;
    }
    std::printf(
        "usage: r6_cli_parity_check map <root> [--write] | planted <root> <scratch> | golden <root> <scratch> <transcript> | execute <midigenesis_ws|none> <root> <scratch> | "
        "repeat <midigenesis_ws|none> <root> <scratch> <transcript> | golden-planted <root> <scratch> <transcript>\n");
    return 2;
}
