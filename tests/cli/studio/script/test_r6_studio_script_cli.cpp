// MG-697 (R6-070) cli.r6_studio_script and cli.r6_studio_replay: `midigenesis_ws studio run|replay` (in process through
// mg::wscli::run, the code of midigenesis_ws) on real SQLite project folders and plan item 004 fixtures. Runs with the census
// folder (tests/cli/studio/script/census) as working directory, so the scripts' relative op files resolve.
//   script  for three songs: a passing atomic script adds exactly one version to main; the same script with a failing
//           line planted at line 3 leaves main's head and version count unchanged and keeps the draft; every transcript
//           record validates against docs/cli/schema/studio-script.schema.json ($defs header, record, summary); a record
//           without request_sha256, result_sha256 or exit is rejected by the schema.
//   replay  for three songs: a pinned (--seed, --clock) run on the --input fixture replays with outcome identical and
//           identity rate 1; a transcript whose line 3 result hash was altered replays as differs naming line 3 and
//           result_sha256; replay on a project without --dry-run is refused (exit 2); replay on a project copy with
//           --dry-run from another start is refused (exit 7).
// Usage: r6_studio_script_cli <script|replay> <repo root> <work dir>. Transcripts stay in the work dir (evidence).
// Prints "r6_studio_script_cli: OK". Offline: no provider, no network.
#include "mg_test_main.h"
#include <QCoreApplication>

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/mcp/schema_validator.h"
#include "midigenesis/workspace/legacy_import.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "ws_cli.h"

using mg::Json;
using namespace mg::ws;
namespace fs = std::filesystem;

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                                    \
    do {                                                                                      \
        if (!(cond)) {                                                                        \
            ++g_failures;                                                                     \
            std::printf("FAIL %s (%s:%d)\n", std::string(what).c_str(), __FILE__, __LINE__); \
        }                                                                                     \
    } while (0)

fs::path g_root, g_work;

struct Out {
    int code = -1;
    Json env;
};

Out ws(std::vector<std::string> args) {
    args.insert(args.begin(), "studio");
    args.push_back("--json");
    std::ostringstream o, e;
    std::istringstream in;
    Out r;
    r.code = mg::wscli::run(args, o, e, in);
    auto j = Json::parse(o.str());
    if (j.ok()) r.env = j.value();
    return r;
}

std::string song(const std::string& nn) { return (g_root / "tests/fixtures/r6/main/songs" / ("main-" + nn + ".mgl")).string(); }
std::string script(const std::string& nn) { return (g_root / "tests/cli/studio/script/census" / ("main-" + nn + ".jsonl")).string(); }

std::vector<std::string> readLines(const std::string& path) {
    std::vector<std::string> out;
    std::ifstream f(path, std::ios::binary);
    for (std::string l; std::getline(f, l);) {
        if (!l.empty() && l.back() == '\r') l.pop_back();
        if (!l.empty()) out.push_back(l);
    }
    return out;
}

void writeLines(const std::string& path, const std::vector<std::string>& lines) {
    std::ofstream o(path, std::ios::binary);
    for (const auto& l : lines) o << l << "\n";
}

bool makeProject(const std::string& dir, const std::string& nn) {
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir, ec);
    auto opened = openWorkspaceDirectory(dir, "r6_studio_script_cli");
    if (!opened.ok() || opened->readOnly) return false;
    auto read = readLegacy(song(nn), *legacyFormatForPath(song(nn)), 1);
    if (!read.ok()) return false;
    auto svc = WorkspaceService::create(*opened->store, "script cli");
    if (!svc.ok()) return false;
    return importLegacy(svc.value(), read.value(), std::nullopt, Actor::user()).ok();
}

std::size_t mainVersions(const std::string& dir) {
    return ws({"history", "list", "--branch", "main", "--limit", "1000", "--project", dir}).env["result"]["revisions"].size();
}

Json mainHead(const std::string& dir) { return ws({"info", "--project", dir}).env["result"]["head"]; }

Json g_schema;

std::size_t issues(const Json& record) {
    const std::string kind = record["kind"].asString();
    const Json& def = g_schema["$defs"][kind == "line" ? "record" : kind];
    if (!def.isObject()) return 1;
    return mg::mcp::validate(def, record).size();
}

void validateTranscript(const std::string& path, const std::string& what) {
    const auto lines = readLines(path);
    EXPECT(lines.size() >= 3, what + ": transcript lines");
    for (std::size_t i = 0; i < lines.size(); ++i) {
        auto j = Json::parse(lines[i]);
        EXPECT(j.ok() && issues(j.value()) == 0, what + ": record " + std::to_string(i + 1) + " validates against the schema");
    }
    // A line record without one of its hashes or its exit code is rejected.
    auto rec = Json::parse(lines[1]);
    if (!rec.ok()) return;
    for (const char* key : {"request_sha256", "result_sha256", "exit", "content_hash"}) {
        Json bad = Json::object();
        for (const auto& [k, v] : rec.value().asObject())
            if (k != key) bad[k] = v;
        EXPECT(issues(bad) > 0, what + ": a record without " + key + " is rejected");
    }
}

void scriptMode() {
    for (const std::string nn : {"02", "11", "20"}) {
        const std::string dir = (g_work / ("project-" + nn)).string();
        EXPECT(makeProject(dir, nn), "project " + nn);
        const std::size_t n0 = mainVersions(dir);
        const std::string t1 = (g_work / ("pass-" + nn + ".jsonl")).string();
        auto pass = ws({"run", "--script", script(nn), "--transcript", t1, "--overwrite", "--atomic", "--project", dir});
        EXPECT(pass.code == 0 && pass.env["result"]["outcome"].asString() == "committed", "song " + nn + ": passing atomic script commits (exit " +
                                                                                               std::to_string(pass.code) + ")");
        EXPECT(mainVersions(dir) == n0 + 1, "song " + nn + ": exactly one new version on main");
        validateTranscript(t1, "song " + nn + " pass");

        auto lines = readLines(script(nn));
        lines.insert(lines.begin() + 2, R"({"command":"lock remove","params":{"kind":"region","lock":"rl99"}})");
        const std::string plantedFile = (g_work / ("planted-" + nn + ".jsonl")).string();
        writeLines(plantedFile, lines);
        const Json before = mainHead(dir);
        const std::size_t n1 = mainVersions(dir);
        const std::string t2 = (g_work / ("fail-" + nn + ".jsonl")).string();
        auto failed = ws({"run", "--script", plantedFile, "--transcript", t2, "--overwrite", "--atomic", "--project", dir});
        EXPECT(failed.code == 2 && failed.env["result"]["first_failed"].asInt() == 3, "song " + nn + ": planted line fails the run (exit " +
                                                                                          std::to_string(failed.code) + ")");
        EXPECT(mainHead(dir) == before && mainVersions(dir) == n1, "song " + nn + ": main unchanged after the failing atomic run");
        validateTranscript(t2, "song " + nn + " fail");
    }
}

void replayMode() {
    const std::vector<std::string> pins = {"--seed", "20261203", "--clock", "2026-12-03T00:00:00Z"};
    for (const std::string nn : {"01", "08", "16"}) {
        const std::string t = (g_work / ("replay-" + nn + ".jsonl")).string();
        std::vector<std::string> run = {"run", "--script", script(nn), "--transcript", t, "--overwrite", "--atomic", "--input", song(nn)};
        run.insert(run.end(), pins.begin(), pins.end());
        auto r = ws(run);
        EXPECT(r.code == 0, "song " + nn + ": pinned run (exit " + std::to_string(r.code) + ")");
        std::vector<std::string> rep = {"replay", "--transcript", t, "--input", song(nn)};
        rep.insert(rep.end(), pins.begin(), pins.end());
        auto same = ws(rep);
        EXPECT(same.code == 0 && same.env["result"]["outcome"].asString() == "identical" && same.env["result"]["identity_rate"].asDouble() == 1.0 &&
                   same.env["result"]["identical"].asInt() == 5,
               "song " + nn + ": replay identical (exit " + std::to_string(same.code) + " " + same.env["result"].dump() + ")");
        // Altered result hash of line 3.
        auto lines = readLines(t);
        auto rec = Json::parse(lines[3]);
        if (rec.ok()) {
            Json bad = rec.value();
            bad["result_sha256"] = std::string(64, '0');
            lines[3] = bad.dump();
        }
        const std::string altered = (g_work / ("altered-" + nn + ".jsonl")).string();
        writeLines(altered, lines);
        std::vector<std::string> rep2 = {"replay", "--transcript", altered, "--input", song(nn)};
        rep2.insert(rep2.end(), pins.begin(), pins.end());
        auto diff = ws(rep2);
        const Json& d = diff.env["result"]["differing"];
        EXPECT(diff.code == 0 && diff.env["result"]["outcome"].asString() == "differs" && d.size() == 1 && d.asArray()[0]["line"].asInt() == 3 &&
                   d.asArray()[0]["fields"].asArray()[0].asString() == "result_sha256",
               "song " + nn + ": altered transcript differs at line 3 (" + diff.env["result"].dump() + ")");
    }
    // Project replays: refused without --dry-run; another start refused with exit 7.
    const std::string dir = (g_work / "replay-project").string();
    EXPECT(makeProject(dir, "05"), "replay project");
    const std::string t = (g_work / "replay-01.jsonl").string();
    std::vector<std::string> a = {"replay", "--transcript", t, "--project", dir};
    a.insert(a.end(), pins.begin(), pins.end());
    auto noDry = ws(a);
    EXPECT(noDry.code == 2 && noDry.env["error"]["code"].asString() == "studio.usage.replay_project", "replay on a project needs --dry-run");
    a.push_back("--dry-run");
    auto other = ws(a);
    EXPECT(other.code == 7 && other.env["error"]["code"].asString() == "studio.replay.start", "replay from another start refused (exit " +
                                                                                                std::to_string(other.code) + ")");
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_studio_script_cli, int argc, char** argv) {
    QCoreApplication app(argc, argv);  // the SQLite store (Qt SQL) needs an application object
    if (argc < 4) {
        std::printf("usage: r6_studio_script_cli <script|replay> <repo root> <work dir>\n");
        return 2;
    }
    const std::string mode = argv[1];
    g_root = argv[2];
    g_work = argv[3];
    std::error_code ec;
    fs::create_directories(g_work, ec);
    std::ifstream sf(g_root / "docs/cli/schema/studio-script.schema.json", std::ios::binary);
    std::stringstream ss;
    ss << sf.rdbuf();
    auto schema = Json::parse(ss.str());
    if (!schema.ok()) {
        std::printf("FAIL the schema does not parse\n");
        return 1;
    }
    g_schema = schema.value();
    for (const char* def : {"header", "record", "summary"}) {
        mg::mcp::SchemaRules rules;
        rules.requireBounds = false;
        const auto found = mg::mcp::checkSchema(g_schema["$defs"][def], rules);
        EXPECT(found.empty(), std::string("schema $defs/") + def + " uses the bounded subset" +
                                  (found.empty() ? std::string() : ": " + found.front().path + " " + found.front().message));
    }
    if (mode == "script") {
        scriptMode();
    } else if (mode == "replay") {
        replayMode();
    } else {
        std::printf("unknown mode %s\n", mode.c_str());
        return 2;
    }
    if (g_failures) {
        std::printf("r6_studio_script_cli: %d failure(s)\n", g_failures);
        return 1;
    }
    std::printf("r6_studio_script_cli: OK\n");
    return 0;
}
