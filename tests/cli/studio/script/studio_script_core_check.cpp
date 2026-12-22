// MG-697 (R6-070) core.r6_studio_script_atomic and core.r6_studio_script_refs: Qt-free checks of `studio run` and
// `studio replay` on in-memory song workspaces (MemoryWorkspaceStore; every preset including core-only). A test host maps
// a project name to a store into which the plan item 004 song main-01 was imported; a dry run opens a fresh copy.
//   atomic  passing script commits exactly one version; a planted failing line at positions 1, 3, 5 commits nothing and
//           keeps the draft; --continue-on-error runs every line and still commits nothing; a script that changes
//           nothing commits nothing; per-line mode keeps the versions of the lines before the failure; a target that
//           moved before the commit is refused as stale; pre-checks (blank line, non-object, nested, unknown command,
//           existing transcript) run nothing; an atomic line naming another branch fails; a dry run writes no transcript;
//           every transcript record has its hashes and exit code; replay reports identical.
//   refs    a reference to an earlier line resolves; same line, later line, line 0, missing path, a failed line and a
//           malformed reference fail with studio.usage.script_ref (exit 2); an array index resolves.
//   pinned  MG-2669: the transaction rule again and studio replay --require-build (see pinnedChecks).
// Usage: r6_studio_script_check <atomic|refs|pinned> <song.mgl> <work dir>. Prints "r6_studio_script_check: OK".
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/legacy_import.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "midigenesis/workspace/utc_time.h"
#include "studio_core.h"

using mg::Json;
using namespace mg::ws;
namespace st = mg::studio;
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

std::string g_song;
fs::path g_work;
std::map<std::string, std::shared_ptr<MemoryWorkspaceStore>> g_stores;

// Every import is identical (fixed clock, seeded ids), so a dry-run copy starts exactly where the project started.
std::shared_ptr<MemoryWorkspaceStore> importSong() {
    auto store = std::make_shared<MemoryWorkspaceStore>();
    auto read = readLegacy(g_song, *legacyFormatForPath(g_song), 1);
    if (!read.ok()) return nullptr;
    auto state = std::make_shared<std::uint64_t>(0x5eedull);
    IdGenerator ids([] { return std::int64_t(1767225600000); },
                    [state](std::uint8_t* buf, std::size_t n) {
                        for (std::size_t i = 0; i < n; ++i) {
                            *state = *state * 6364136223846793005ull + 1442695040888963407ull;
                            buf[i] = static_cast<std::uint8_t>(*state >> 56);
                        }
                        return true;
                    });
    const UtcTime at{1767225600000};
    auto svc = WorkspaceService::create(*store, "script check", ids, [at] { return at; });
    if (!svc.ok()) return nullptr;
    if (!importLegacy(svc.value(), read.value(), std::nullopt, Actor::user()).ok()) return nullptr;
    return store;
}

st::Host testHost() {
    st::Host h;
    h.program = "r6_studio_script_check";
    h.openProject = [](const std::string& dir, bool, bool dryRun) -> mg::Result<st::ProjectAccess> {
        auto it = g_stores.find(dir);
        if (it == g_stores.end()) return mg::Error{"ws.cli.not_found", "no such test project"};
        st::ProjectAccess a;
        a.store = dryRun ? importSong() : it->second;
        return a;
    };
    return h;
}

struct RunOut {
    int code = -1;
    Json env;
};

RunOut studio(std::vector<std::string> args, const std::string& project) {
    args.insert(args.begin(), "studio");
    args.push_back("--project");
    args.push_back(project);
    args.push_back("--json");
    std::ostringstream out, err;
    std::istringstream in;
    RunOut r;
    r.code = st::run(args, testHost(), out, err, in);
    auto j = Json::parse(out.str());
    if (j.ok()) r.env = j.value();
    return r;
}

RunOut studioInput(std::vector<std::string> args, const std::string& input) {
    args.insert(args.begin(), "studio");
    args.push_back("--input");
    args.push_back(input);
    args.push_back("--json");
    std::ostringstream out, err;
    std::istringstream in;
    RunOut r;
    r.code = st::run(args, testHost(), out, err, in);
    auto j = Json::parse(out.str());
    if (j.ok()) r.env = j.value();
    return r;
}

std::string newProject(const std::string& name) {
    g_stores[name] = importSong();
    return name;
}

Json head(const std::string& project, const std::string& branch = "main") {
    return studio({"info", "--branch", branch}, project).env["result"]["head"];
}

std::size_t versions(const std::string& project, const std::string& branch = "main") {
    return studio({"history", "list", "--branch", branch, "--limit", "1000"}, project).env["result"]["revisions"].size();
}

bool branchExists(const std::string& project, const std::string& name) {
    const RunOut info = studio({"info"}, project);  // kept alive: the loop reads into it
    for (const auto& b : info.env["result"]["branches"].asArray())
        if (b["name"].asString() == name) return true;
    return false;
}

std::string writeFile(const std::string& name, const std::string& text) {
    const fs::path p = g_work / name;
    std::ofstream(p, std::ios::binary) << text;
    return p.generic_string();
}

std::vector<Json> readLines(const std::string& path) {
    std::vector<Json> out;
    std::ifstream f(path, std::ios::binary);
    for (std::string line; std::getline(f, line);) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        auto j = Json::parse(line);
        out.push_back(j.ok() ? j.value() : Json());
    }
    return out;
}

std::string g_opsA, g_opsB;

std::vector<std::string> censusLines() {
    return {
        R"({"command":"info"})",
        R"({"command":"lock add","params":{"kind":"region","start_bar":"4","end_bar":"6","reason":"script check"},"base_revision":{"$ref":"1.revision"}})",
        R"({"command":"edit apply","params":{"ops":")" + g_opsA + R"("},"base_revision":{"$ref":"2.revision"}})",
        R"({"command":"lock add","params":{"kind":"region","start_bar":"6","end_bar":"8","reason":"script check"},"base_revision":{"$ref":"3.revision"}})",
        R"({"command":"edit apply","params":{"ops":")" + g_opsB + R"("},"base_revision":{"$ref":"4.revision"}})",
    };
}
const std::string kFailLine = R"({"command":"lock remove","params":{"kind":"region","lock":"rl99"}})";

std::string script(const std::string& name, const std::vector<std::string>& lines) {
    std::string t;
    for (const auto& l : lines) t += l + "\n";
    return writeFile(name, t);
}

int g_n = 0;
std::string transcriptPath() { return (g_work / ("t" + std::to_string(++g_n) + ".jsonl")).generic_string(); }

// Each run gets its own seed: seeded ids repeat for a repeated seed, and a persistent project keeps earlier ids.
std::vector<std::string> pins() { return {"--seed", std::to_string(1000 + g_n), "--clock", "2026-01-01T00:00:00Z"}; }

RunOut runScript(const std::string& project, const std::string& scriptFile, std::vector<std::string> extra, std::string* transcript = nullptr) {
    const std::string t = transcriptPath();
    if (transcript) *transcript = t;
    std::vector<std::string> args = {"run", "--script", scriptFile, "--transcript", t};
    for (auto& e : extra) args.push_back(e);
    for (auto& p : pins()) args.push_back(p);
    return studio(args, project);
}

void checkTranscript(const std::string& path, const std::string& what) {
    auto recs = readLines(path);
    EXPECT(recs.size() >= 3, what + ": transcript has header, records and summary");
    if (recs.size() < 3) return;
    EXPECT(recs.front()["kind"].asString() == "header" && recs.front()["schema"].asString() == "mg.studio.script.transcript/1", what + ": header");
    EXPECT(recs.front()["build"]["compiler"].isString() && recs.front()["script_sha256"].isString() && recs.front()["start"]["content_hash"].isString(),
           what + ": header identity");
    EXPECT(recs.back()["kind"].asString() == "summary", what + ": summary last");
    for (std::size_t i = 1; i + 1 < recs.size(); ++i) {
        const Json& r = recs[i];
        EXPECT(r["kind"].asString() == "line" && r["request_sha256"].isString() && r["result_sha256"].isString() && r["exit"].isInt() &&
                   r.contains("content_hash") && r.contains("revision") && r["providers"].isArray(),
               what + ": line record " + std::to_string(i) + " complete");
    }
}

// ---------------- pinned (MG-2669) ----------------
// backlog.mg2669.ac01_pinned_build_replay: the AC-1 transaction rule (one version for a passing atomic batch, head and
// version count unchanged for a failing one) and `studio replay --require-build`: identical on the recording build,
// refused with studio.replay.build (exit 7) before any line runs when the header build differs, the MG-697 warning
// without the flag. Planted fault: the flag ignored (MG-697 behaviour) accepts the altered transcript.
void pinnedChecks() {
    const std::string p = newProject("p1");
    const Json before = head(p);
    const std::size_t n0 = versions(p);
    std::string t;
    auto r = runScript(p, script("pinned-pass.jsonl", censusLines()), {"--atomic"}, &t);
    EXPECT(r.code == 0 && r.env["result"]["outcome"].asString() == "committed", "P1 passing atomic batch commits");
    EXPECT(versions(p) == n0 + 1 && !(head(p)["content_hash"] == before["content_hash"]), "P1 exactly one version, head moved");
    {
        const std::string f = newProject("p1-fail");
        const Json fb = head(f);
        const std::size_t fn0 = versions(f);
        auto lines = censusLines();
        lines.insert(lines.begin() + 2, kFailLine);
        auto rf = runScript(f, script("pinned-fail.jsonl", lines), {"--atomic"});
        EXPECT(rf.code != 0 && head(f) == fb && versions(f) == fn0, "P2 failing batch: head and version count unchanged");
    }
    const std::string seed = readLines(t).front()["seed"].asString();
    auto replay = [&](const std::string& transcript, bool pin, const std::string& project) {
        std::vector<std::string> args = {"replay", "--transcript", transcript, "--dry-run", "--seed", seed, "--clock", "2026-01-01T00:00:00Z"};
        if (pin) args.push_back("--require-build");
        return studio(args, project);
    };
    // Same build: equal results with and without the flag.
    auto plain = replay(t, false, newProject("p3a"));
    auto pinned = replay(t, true, newProject("p3b"));
    EXPECT(plain.code == 0 && pinned.code == 0 && pinned.env["result"]["outcome"].asString() == "identical" &&
               pinned.env["result"]["build_match"].asBool(),
           "P3 same-build replay identical with --require-build (exit " + std::to_string(pinned.code) + ")");
    EXPECT(plain.env["result"].dump() == pinned.env["result"].dump(), "P3 the flag changes nothing on the recording build");
    // Altered header build.
    auto recs = readLines(t);
    std::string text;
    for (std::size_t i = 0; i < recs.size(); ++i) {
        Json rec = recs[i];
        if (i == 0) rec["build"]["compiler"] = Json("OtherCompiler 0.0");
        text += rec.dump() + "\n";
    }
    const std::string altered = writeFile("pinned-altered.jsonl", text);
    const std::string q = newProject("p4");
    const Json qb = head(q);
    const std::size_t qn = versions(q);
    const std::size_t qbranches = studio({"info"}, q).env["result"]["branches"].size();
    auto refused = replay(altered, true, q);
    EXPECT(refused.code == 7 && refused.env["error"]["code"].asString() == "studio.replay.build",
           "P4 other build refused with --require-build (exit " + std::to_string(refused.code) + ")");
    EXPECT(refused.env["error"]["message"].asString().find("OtherCompiler 0.0") != std::string::npos, "P4 message names the recorded build");
    EXPECT(head(q) == qb && versions(q) == qn && studio({"info"}, q).env["result"]["branches"].size() == qbranches, "P4 nothing replayed");
    auto warned = replay(altered, false, newProject("p5"));
    EXPECT(warned.code == 0 && !warned.env["result"]["build_match"].asBool(true) && warned.env["warnings"].size() > 0,
           "P5 without the flag: the MG-697 warning and build_match false");
}

// ---------------- atomic ----------------
void atomicChecks() {
    // A1 passing atomic script: exactly one version on main; content equals the draft head.
    {
        const std::string p = newProject("a1");
        const Json before = head(p);
        const std::size_t n0 = versions(p);
        std::string t;
        auto r = runScript(p, script("pass.jsonl", censusLines()), {"--atomic"}, &t);
        EXPECT(r.code == 0 && r.env["result"]["outcome"].asString() == "committed", "A1 passing atomic commits (exit " + std::to_string(r.code) + ")");
        EXPECT(versions(p) == n0 + 1, "A1 exactly one new version on main");
        const std::string draft = r.env["result"]["draft"].asString();
        EXPECT(!draft.empty() && head(p)["content_hash"] == head(p, draft)["content_hash"], "A1 main content equals the draft head");
        EXPECT(!(head(p)["content_hash"] == before["content_hash"]), "A1 main changed");
        EXPECT(versions(p, draft) >= 5, "A1 draft keeps the per-line versions");
        checkTranscript(t, "A1");
        // Replay of the transcript from a fresh copy of the same start: identical.
        const std::string q = newProject("a1-replay");
        const std::string seed = readLines(t).front()["seed"].asString();
        std::vector<std::string> args = {"replay", "--transcript", t, "--dry-run", "--seed", seed, "--clock", "2026-01-01T00:00:00Z"};
        auto rp = studio(args, q);
        EXPECT(rp.code == 0 && rp.env["result"]["outcome"].asString() == "identical" && rp.env["result"]["identity_rate"].asDouble() == 1.0,
               "A1 replay identical (exit " + std::to_string(rp.code) + ")");
        auto pins = studio({"replay", "--transcript", t, "--dry-run", "--seed", "1", "--clock", "2026-01-01T00:00:00Z"}, newProject("a1-pins"));
        EXPECT(pins.code == 2 && pins.env["error"]["code"].asString() == "studio.usage.replay_pins", "A1 replay with other seed refused");
        auto noDry = studio({"replay", "--transcript", t, "--seed", seed, "--clock", "2026-01-01T00:00:00Z"}, q);
        EXPECT(noDry.code == 2 && noDry.env["error"]["code"].asString() == "studio.usage.replay_project", "A1 replay on a project needs --dry-run");
        // Another song: the start differs.
        std::string other = g_song;
        other.replace(other.rfind("main-01"), 7, "main-02");
        auto moved = studioInput({"replay", "--transcript", t, "--seed", seed, "--clock", "2026-01-01T00:00:00Z"}, other);
        EXPECT(moved.code == 7 && moved.env["error"]["code"].asString() == "studio.replay.start", "A1 replay from another start refused");
    }
    // A2 planted failing line at positions 1, 3, 5: main untouched, draft kept, exit = the line's exit code.
    for (int k : {1, 3, 5}) {
        const std::string p = newProject("a2-" + std::to_string(k));
        const Json before = head(p);
        const std::size_t n0 = versions(p);
        auto lines = censusLines();
        lines.insert(lines.begin() + (k - 1), kFailLine);
        std::string t;
        auto r = runScript(p, script("fail" + std::to_string(k) + ".jsonl", lines), {"--atomic"}, &t);
        const std::string what = "A2 failing line at " + std::to_string(k);
        EXPECT(r.code == 2 && r.env["error"]["code"].asString() == "studio.usage.base_revision", what + ": exit of the line (" + std::to_string(r.code) + ")");
        EXPECT(r.env["result"]["first_failed"].asInt() == k && r.env["result"]["outcome"].asString() == "failed", what + ": first_failed");
        EXPECT(head(p) == before && versions(p) == n0, what + ": main unchanged");
        EXPECT(branchExists(p, r.env["result"]["draft"].asString()),
               what + ": draft kept (" + r.env["result"]["draft"].asString() + ")");
        checkTranscript(t, what);
    }
    // A3 continue-on-error: every line runs on the draft; main untouched.
    {
        const std::string p = newProject("a3");
        const Json before = head(p);
        auto lines = censusLines();
        lines.push_back(kFailLine);
        lines.push_back(R"({"command":"info"})");
        auto r = runScript(p, script("coe.jsonl", lines), {"--atomic", "--continue-on-error"});
        EXPECT(r.code == 2 && r.env["result"]["executed"].asInt() == 7 && r.env["result"]["first_failed"].asInt() == 6, "A3 continue-on-error runs all");
        EXPECT(head(p) == before, "A3 main unchanged");
    }
    // A4 no-change script: nothing committed.
    {
        const std::string p = newProject("a4");
        const std::size_t n0 = versions(p);
        auto r = runScript(p, script("nochange.jsonl", {R"({"command":"info"})", R"({"command":"lock list"})"}), {"--atomic"});
        EXPECT(r.code == 0 && r.env["result"]["outcome"].asString() == "unchanged" && versions(p) == n0, "A4 no change, no commit");
    }
    // A5 per-line mode: the versions before the failing line stay on main.
    {
        const std::string p = newProject("a5");
        const std::size_t n0 = versions(p);
        auto lines = censusLines();
        lines.insert(lines.begin() + 3, kFailLine);
        auto r = runScript(p, script("perline.jsonl", lines), {});
        EXPECT(r.code == 2 && r.env["result"]["outcome"].asString() == "failed", "A5 per-line failure exit");
        EXPECT(versions(p) == n0 + 2, "A5 lines 2 and 3 stayed on main (partial state)");
        EXPECT(r.env["result"]["draft"].isNull(), "A5 no draft in per-line mode");
    }
    // A6 the target moved before the commit: stale, nothing committed by the script.
    {
        const std::string p = newProject("a6");
        st::setScriptProbeForTest([&](std::string_view point, int) {
            if (point != "commit") return;
            const Json h = head(p);
            studio({"lock", "add", "--kind", "region", "--start-bar", "10", "--end-bar", "11", "--reason", "other writer", "--base-revision",
                    h["revision"].asString()},
                   p);
        });
        const std::size_t n0 = versions(p);
        auto r = runScript(p, script("stale.jsonl", censusLines()), {"--atomic"});
        st::setScriptProbeForTest({});
        EXPECT(r.code == 7 && r.env["error"]["code"].asString() == "ws.service.stale", "A6 stale target refused (exit " + std::to_string(r.code) + ")");
        EXPECT(versions(p) == n0 + 1, "A6 only the other writer's version on main");
    }
    // A7 pre-checks: nothing runs.
    {
        const std::string p = newProject("a7");
        const std::size_t n0 = versions(p);
        struct Case {
            std::string name, text, code;
            int exit;
        };
        const std::vector<Case> cases = {
            {"blank", "{\"command\":\"info\"}\n\n{\"command\":\"info\"}\n", "studio.parse.script", 4},
            {"comment", "// note\n{\"command\":\"info\"}\n", "studio.parse.script", 4},
            {"nested", "{\"command\":\"info\"}\n{\"command\":\"run\",\"params\":{\"script\":\"x\",\"transcript\":\"y\"}}\n", "studio.usage.nested_script", 2},
            {"unknown", "{\"command\":\"no such\"}\n", "studio.usage.unknown_command", 2},
            {"empty", "", "studio.parse.script", 4},
        };
        for (const auto& c : cases) {
            auto r = runScript(p, writeFile("pre-" + c.name + ".jsonl", c.text), {"--atomic"});
            EXPECT(r.code == c.exit && r.env["error"]["code"].asString() == c.code, "A7 " + c.name + " (exit " + std::to_string(r.code) + " " +
                                                                                        r.env["error"]["code"].asString() + ")");
        }
        const std::string existing = writeFile("exists.jsonl", "x");
        auto r = studio({"run", "--script", script("ok.jsonl", censusLines()), "--transcript", existing, "--atomic"}, p);
        EXPECT(r.code == 7 && r.env["error"]["code"].asString() == "studio.output.exists", "A7 existing transcript refused before any line");
        EXPECT(versions(p) == n0 && studio({"info"}, p).env["result"]["branches"].size() == 1, "A7 nothing ran (no draft created)");
    }
    // A8 an atomic line naming another branch fails; main untouched.
    {
        const std::string p = newProject("a8");
        const Json before = head(p);
        auto r = runScript(p, script("branch.jsonl", {R"({"command":"info","params":{"branch":"elsewhere"}})"}), {"--atomic"});
        EXPECT(r.code == 2 && r.env["error"]["code"].asString() == "studio.usage.script_branch" && head(p) == before, "A8 other branch refused");
    }
    // A9 dry run: no transcript written, main untouched.
    {
        const std::string p = newProject("a9");
        const Json before = head(p);
        std::string t;
        auto r = runScript(p, script("dry.jsonl", censusLines()), {"--atomic", "--dry-run"}, &t);
        EXPECT(r.code == 0 && !r.env["result"]["transcript"]["written"].asBool(true) && !fs::exists(t) && head(p) == before, "A9 dry run writes nothing");
    }
}

// ---------------- refs ----------------
void refChecks() {
    const std::string p = newProject("refs");
    // The last line of each script carries the reference under test; its transcript record must show the outcome.
    auto expectRef = [&](const std::string& name, const std::vector<std::string>& lines, bool ok, std::size_t refLine = 0) {
        std::string t;
        auto r = runScript(p, script("ref-" + name + ".jsonl", lines), {"--atomic", "--continue-on-error"}, &t);
        auto recs = readLines(t);
        const std::size_t at = refLine ? refLine : lines.size();  // record index = line number (header first)
        const Json last = at < recs.size() ? recs[at] : Json();
        if (ok) {
            EXPECT(r.code == 0 && last["exit"].asInt(-1) == 0, "R " + name + " resolves (exit " + std::to_string(r.code) + " " + r.env["error"]["message"].asString() + ")");
        } else {
            EXPECT(r.code == 2 && last["exit"].asInt() == 2 && last["error_code"].asString() == "studio.usage.script_ref",
                   "R " + name + " refused with studio.usage.script_ref (exit " + std::to_string(r.code) + " " + last["error_code"].asString() + ")");
        }
    };
    const std::string info = R"({"command":"info"})";
    expectRef("earlier", {info, R"({"command":"lock add","params":{"kind":"region","start_bar":"1","end_bar":"2","reason":"r"},"base_revision":{"$ref":"1.result.head.revision"}})"}, true);
    expectRef("array", {info, R"({"command":"info","params":{"branch":{"$ref":"1.result.branches.0.name"}}})"}, true);
    expectRef("same", {R"({"command":"info","params":{"branch":{"$ref":"1.revision"}}})"}, false);
    expectRef("later", {R"({"command":"info","params":{"branch":{"$ref":"2.revision"}}})", info}, false, 1);
    expectRef("zero", {info, R"({"command":"info","params":{"branch":{"$ref":"0.revision"}}})"}, false);
    expectRef("missing", {info, R"({"command":"info","params":{"branch":{"$ref":"1.result.nothing"}}})"}, false);
    expectRef("malformed", {info, R"({"command":"info","params":{"branch":{"$ref":"one.revision"}}})"}, false);
    expectRef("index", {info, R"({"command":"info","params":{"branch":{"$ref":"1.result.branches.99.name"}}})"}, false);
    expectRef("failed", {kFailLine, R"({"command":"info","params":{"branch":{"$ref":"1.revision"}}})"}, false);
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_studio_script_check, int argc, char** argv) {
    if (argc < 4) {
        std::printf("usage: r6_studio_script_check <atomic|refs|pinned> <song.mgl> <work dir>\n");
        return 2;
    }
    const std::string mode = argv[1];
    g_song = argv[2];
    g_work = fs::path(argv[3]);
    std::error_code ec;
    fs::remove_all(g_work, ec);
    fs::create_directories(g_work, ec);
    g_opsA = writeFile("ops-a.json", R"([{"op":"add","track":1,"start":0,"duration":120,"pitch":42,"velocity":90}])");
    g_opsB = writeFile("ops-b.json", R"([{"op":"add","track":1,"start":240,"duration":120,"pitch":46,"velocity":80}])");
    if (!importSong()) {
        std::printf("FAIL cannot import %s\n", g_song.c_str());
        return 1;
    }
    if (mode == "atomic") {
        atomicChecks();
    } else if (mode == "refs") {
        refChecks();
    } else if (mode == "pinned") {
        pinnedChecks();
    } else {
        std::printf("unknown mode %s\n", mode.c_str());
        return 2;
    }
    if (g_failures) {
        std::printf("r6_studio_script_check: %d failure(s)\n", g_failures);
        return 1;
    }
    std::printf("r6_studio_script_check: OK\n");
    return 0;
}
