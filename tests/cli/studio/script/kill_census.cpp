// MG-697 (R6-070) cli.r6_studio_script_kill_census (formerly experiment E24; a CTest acceptance test, no experiment
// entry): all-or-nothing of `studio run --atomic` under process kills, on real SQLite song workspaces.
//
// Parent mode (no arguments after the program name except the folders): for each of the 24 plan item 004 songs
// (tests/fixtures/r6/main/songs/main-NN.mgl) and its authored script (tests/cli/studio/script/census/main-NN.jsonl, five
// lines), with a generator seeded 20261203 + NN:
//   1 reference atomic run (also counts the statements of the final commit's write transaction);
//   5 atomic runs killed after line 1..5; 2 atomic runs killed at 2 seeded statements (and phases) of the commit
//   transaction; 2 atomic runs with a failing line planted at 2 seeded positions; 1 per-line run killed after line 3.
// Every run starts from a copy of the song's template folder (MG-1200: the song is imported once into template-NN, and
// the first copy is checked against one fresh import: same main content, clean reopen; else "main-NN copy differs
// from import"). `--songs A-B` (1-based, inclusive, default 1-24) runs a slice: the four census tests run 1-6, 7-12,
// 13-18 and 19-24; the per-line sensitivity check applies to each slice. After each run the workspace is reopened: SQLite integrity and the
// revision graph (content re-hashed) must be clean, every version present before the run must still be there, and for
// every atomic run main's content must be either the start (none) or the reference commit (every change). An atomic run
// killed while main is still at the start is rerun to completion and must commit the reference content (identical
// revision hashes). The per-line baseline must show at least one partial state (sensitivity check).
// Child mode: `child <project> <script> <atomic|perline> <kill>`; kill is none, line:N, commit:K:b|a or count. It opens
// the project's SQLite store through a test host and calls mg::studio::run; the line probe or the store's test-only
// statement hook ends the process with mg::platform::terminateNow (TerminateProcess on Windows, _exit on POSIX: no
// destructor, flush or atexit code runs). The parent starts children through mg::platform::runCommand (chore C47a).
// Offline: no provider, no network. Writes r6_studio_script_kill_census.txt and prints
// "r6_studio_script_kill_census: OK" with the counts.
#include "mg_test_main.h"
#include <QCoreApplication>

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/workspace/legacy_import.h"
#include "midigenesis/workspace/revision_graph.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "studio_core.h"

using mg::Json;
using namespace mg::ws;
namespace fs = std::filesystem;
namespace st = mg::studio;

namespace {

constexpr int kKilledExit = 9;

[[noreturn]] void killSelf() {
    std::fflush(stdout);
    mg::platform::terminateNow(kKilledExit);
}

std::string dbPath(const std::string& dir) { return (fs::path(dir) / kDatabaseFileName).string(); }

// ---------------- child ----------------
int child(const std::string& project, const std::string& script, const std::string& mode, const std::string& kill) {
    auto opened = SqliteWorkspaceStore::open(dbPath(project));
    if (!opened.ok()) {
        std::fprintf(stderr, "child: %s\n", opened.error().message.c_str());
        return 1;
    }
    std::shared_ptr<SqliteWorkspaceStore> store(std::move(opened).take());
    bool armed = false;
    int statements = 0;
    int killLine = 0, killStatement = 0;
    StatementPhase killPhase = StatementPhase::Before;
    if (kill.rfind("line:", 0) == 0) killLine = std::stoi(kill.substr(5));
    if (kill.rfind("commit:", 0) == 0) {
        killStatement = std::stoi(kill.substr(7, kill.rfind(':') - 7));
        killPhase = kill.back() == 'a' ? StatementPhase::After : StatementPhase::Before;
    }
    st::setScriptProbeForTest([&](std::string_view point, int line) {
        if (point == "line" && killLine == line) killSelf();
        if (point == "commit") armed = true;
    });
    store->setStatementHookForTest([&](const StatementInfo& i) -> std::optional<mg::Error> {
        if (!armed) return std::nullopt;
        if (i.phase == StatementPhase::Before) statements = std::max(statements, i.index);
        if (killStatement && i.index == killStatement && i.phase == killPhase) killSelf();
        return std::nullopt;
    });
    st::Host host;
    host.program = "kill_census_child";
    host.openProject = [store](const std::string&, bool, bool) -> mg::Result<st::ProjectAccess> {
        st::ProjectAccess a;
        a.store = store;
        return a;
    };
    std::vector<std::string> args = {"studio", "run", "--script", script, "--transcript",
                                     (fs::path(project).parent_path() / (fs::path(project).filename().string() + "-t.jsonl")).string(),
                                     "--overwrite", "--project", project, "--json"};
    if (mode == "atomic") args.push_back("--atomic");
    std::ostringstream out, err;
    std::istringstream in;
    const int code = st::run(args, host, out, err, in);
    std::printf("STATEMENTS %d\nEXIT %d\n", statements, code);
    std::fflush(stdout);
    return code;
}

// ---------------- parent ----------------
struct Child {
    int exit = -1;
    std::string out;
};

// Runs this test program again (the runner executable) with `args` in `cwd` and waits for it (chore C47a: the child
// kills itself, so a synchronous run is enough; its exit code arrives through the platform seam, also kKilledExit).
// Standard error follows standard output in `out`; only the STATEMENTS line of standard output is read.
Child spawn(const std::vector<std::string>& args, const std::string& cwd) {
    const std::string self = QCoreApplication::applicationFilePath().toStdString();
    mg::platform::CommandOptions options;
    options.workingDirectory = fs::path(cwd);
    const mg::platform::CommandResult r = mg::platform::runCommand(self, args, options);
    Child c;
    c.exit = r.exitCode;
    c.out = r.out + r.err;
    return c;
}

int statementsOf(const Child& c) {
    const auto p = c.out.find("STATEMENTS ");
    return p == std::string::npos ? 0 : std::atoi(c.out.c_str() + p + 11);
}

bool importInto(const std::string& dir, const std::string& song) {
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir, ec);
    auto opened = openWorkspaceDirectory(dir, "r6_studio_script_kill_census");
    if (!opened.ok() || opened->readOnly) return false;
    auto read = readLegacy(song, *legacyFormatForPath(song), 1);
    if (!read.ok()) return false;
    auto svc = WorkspaceService::create(*opened->store, "census");
    if (!svc.ok()) return false;
    return importLegacy(svc.value(), read.value(), std::nullopt, Actor::user()).ok();
}

// MG-1200: a copy of the template folder instead of a fresh import (the folder holds the SQLite store only; nothing
// has it open between runs).
bool copyTemplate(const std::string& tmpl, const std::string& dir) {
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::copy(tmpl, dir, fs::copy_options::recursive, ec);
    return !ec;
}

struct State {
    bool opened = false;
    std::string mainContent;
    std::set<std::string> revisions;  // every revision id of every branch
    std::vector<std::string> problems;
};

State inspect(const std::string& dir) {
    State s;
    auto opened = SqliteWorkspaceStore::open(dbPath(dir));
    if (!opened.ok()) {
        s.problems.push_back("reopen: " + opened.error().code);
        return s;
    }
    auto store = std::move(opened).take();
    if (auto ip = store->integrityProblems(); !ip.ok() || !ip.value().empty()) s.problems.push_back("sqlite integrity");
    auto svc = WorkspaceService::open(*store);
    if (!svc.ok()) {
        s.problems.push_back("service open: " + svc.error().code);
        return s;
    }
    s.opened = true;
    if (auto g = svc->verifyGraph(true); !g.ok() || !g.value().ok()) s.problems.push_back("revision graph");
    if (auto h = svc->snapshot("main"); h.ok()) s.mainContent = h->revision.envelopeHash;
    if (auto bs = svc->branches(); bs.ok())
        for (const auto& b : bs.value()) {
            auto hist = svc->history(b.id.str(), kMaxHistoryLimit);
            if (!hist.ok()) {
                s.problems.push_back("history: " + hist.error().code);
                continue;
            }
            for (const auto& r : hist.value()) s.revisions.insert(r.record.id.str());
        }
    if (s.revisions.empty()) s.problems.push_back("no revisions read");  // else the lost-version check would compare nothing
    return s;
}

std::ofstream g_report;
int g_failures = 0;

void fail(const std::string& what) {
    ++g_failures;
    std::printf("FAIL %s\n", what.c_str());
    g_report << "FAIL " << what << "\n";
}

struct Counts {
    int atomicRuns = 0, none = 0, every = 0, killedLine = 0, killedCommit = 0, plantedFailures = 0, reruns = 0, rerunIdentical = 0,
        perLineRuns = 0, partial = 0, integrityErrors = 0, lostVersions = 0;
} g_counts;

int parent(const std::string& root, const std::string& work, int first, int last) {
    const fs::path songs = fs::path(root) / "tests/fixtures/r6/main/songs";
    const fs::path census = fs::path(root) / "tests/cli/studio/script/census";
    std::error_code ec;
    fs::create_directories(work, ec);
    g_report.open(fs::path(work) / "r6_studio_script_kill_census.txt", std::ios::binary);
    g_report << "MG-697 cli.r6_studio_script_kill_census (TerminateProcess kills; process-kill evidence only)\n";
    g_report << "songs " << first << "-" << last << "\n";
    for (int n = first; n <= last; ++n) {
        char nn[8];
        std::snprintf(nn, sizeof(nn), "%02d", n);
        const std::string song = (songs / (std::string("main-") + nn + ".mgl")).string();
        const std::string script = (census / (std::string("main-") + nn + ".jsonl")).string();
        const std::string dir = (fs::path(work) / (std::string("song-") + nn)).string();
        const std::string tmpl = (fs::path(work) / (std::string("template-") + nn)).string();
        std::mt19937_64 rng(20261203ull + static_cast<unsigned>(n));
        auto label = [&](const std::string& s) { return std::string("main-") + nn + " " + s; };

        // Template: one import; its first copy must equal one fresh import (main content, clean reopen).
        if (!importInto(tmpl, song) || !importInto(dir, song)) {
            fail(label("import"));
            continue;
        }
        const State fresh = inspect(dir);
        if (!copyTemplate(tmpl, dir)) {
            fail(label("template copy"));
            continue;
        }
        if (const State copied = inspect(dir); !copied.problems.empty() || !fresh.problems.empty() ||
                                               copied.mainContent != fresh.mainContent || copied.mainContent.empty()) {
            fail(label("copy differs from import"));
            continue;
        }
        // Reference run.
        const State start = inspect(dir);
        Child ref = spawn({"r6_studio_script_kill_census", "child", dir, script, "atomic", "count"}, census.string());
        const State after = inspect(dir);
        const int statements = statementsOf(ref);
        if (ref.exit != 0 || after.mainContent == start.mainContent || statements < 1) {
            fail(label("reference run (exit " + std::to_string(ref.exit) + ", statements " + std::to_string(statements) + ")"));
            continue;
        }
        const std::string reference = after.mainContent;
        g_report << label("reference: commit statements ") << statements << ", content " << reference << "\n";

        // One run: fresh import, child, inspect, all-or-nothing, rerun when nothing landed.
        auto runCase = [&](const std::string& name, const std::string& scriptFile, const std::string& mode, const std::string& kill, bool planted) {
            if (!copyTemplate(tmpl, dir)) return fail(label(name + ": template copy"));
            const State before = inspect(dir);
            Child c = spawn({"r6_studio_script_kill_census", "child", dir, scriptFile, mode, kill}, census.string());
            const State s = inspect(dir);
            const bool killed = c.exit == kKilledExit;
            if (!s.problems.empty()) {
                ++g_counts.integrityErrors;
                fail(label(name + ": " + s.problems.front()));
            }
            for (const auto& r : before.revisions)
                if (!s.revisions.count(r)) {
                    ++g_counts.lostVersions;
                    fail(label(name + ": lost version " + r));
                }
            std::string state = s.mainContent == before.mainContent ? "none" : s.mainContent == reference ? "every" : "partial";
            g_report << label(name) << ": exit " << c.exit << (killed ? " (killed)" : "") << ", main " << state << "\n";
            if (mode == "perline") {
                ++g_counts.perLineRuns;
                if (state == "partial") ++g_counts.partial;
                return;
            }
            ++g_counts.atomicRuns;
            if (planted) {
                ++g_counts.plantedFailures;
                if (c.exit == 0 || killed) fail(label(name + ": the planted failing line did not fail the run"));
            } else if (kill != "none" && !killed) {
                fail(label(name + ": the kill point was not reached (exit " + std::to_string(c.exit) + ")"));
            }
            if (state == "partial") fail(label(name + ": partial state on main in an atomic run"));
            if (planted && state != "none") fail(label(name + ": main changed although a line failed"));
            (state == "none" ? g_counts.none : g_counts.every)++;
            if (killed && state == "none") {
                ++g_counts.reruns;
                Child again = spawn({"r6_studio_script_kill_census", "child", dir, scriptFile, "atomic", "none"}, census.string());
                const State r = inspect(dir);
                if (again.exit == 0 && r.mainContent == reference && r.problems.empty()) {
                    ++g_counts.rerunIdentical;
                } else {
                    fail(label(name + ": rerun after the kill (exit " + std::to_string(again.exit) + ") did not commit the reference content"));
                }
            }
        };

        for (int line = 1; line <= 5; ++line) {
            ++g_counts.killedLine;
            runCase("atomic kill after line " + std::to_string(line), script, "atomic", "line:" + std::to_string(line), false);
        }
        std::set<std::pair<int, char>> points;
        while (points.size() < 2 && points.size() < static_cast<std::size_t>(2 * statements))
            points.insert({1 + static_cast<int>(rng() % static_cast<unsigned>(statements)), (rng() % 2) ? 'a' : 'b'});
        for (const auto& [k, phase] : points) {
            ++g_counts.killedCommit;
            runCase("atomic kill at commit statement " + std::to_string(k) + (phase == 'a' ? " after" : " before"), script, "atomic",
                    "commit:" + std::to_string(k) + ":" + phase, false);
        }
        // Planted failing line at two seeded positions (1..6: before line k, or after the last line).
        std::vector<std::string> lines;
        {
            std::ifstream f(script, std::ios::binary);
            for (std::string l; std::getline(f, l);) {
                if (!l.empty() && l.back() == '\r') l.pop_back();
                if (!l.empty()) lines.push_back(l);
            }
        }
        std::set<int> positions;
        while (positions.size() < 2) positions.insert(1 + static_cast<int>(rng() % 6));
        for (int pos : positions) {
            auto planted = lines;
            planted.insert(planted.begin() + (pos - 1), R"({"command":"lock remove","params":{"kind":"region","lock":"rl99"}})");
            const std::string file = (fs::path(work) / (std::string("planted-") + nn + "-" + std::to_string(pos) + ".jsonl")).string();
            {
                std::ofstream o(file, std::ios::binary);
                for (const auto& l : planted) o << l << "\n";
            }
            runCase("atomic planted failing line at " + std::to_string(pos), file, "atomic", "none", true);
        }
        runCase("per-line kill after line 3", script, "perline", "line:3", false);
    }
    std::ostringstream summary;
    summary << "atomic runs " << g_counts.atomicRuns << " (none " << g_counts.none << ", every " << g_counts.every << "), killed at line boundaries "
            << g_counts.killedLine << ", killed in the commit " << g_counts.killedCommit << ", planted failures " << g_counts.plantedFailures
            << ", reruns " << g_counts.reruns << " (identical " << g_counts.rerunIdentical << "), per-line runs " << g_counts.perLineRuns
            << " (partial " << g_counts.partial << "), integrity errors " << g_counts.integrityErrors << ", lost versions " << g_counts.lostVersions;
    g_report << summary.str() << "\n";
    std::printf("%s\n", summary.str().c_str());
    if (g_counts.partial < 1) fail("sensitivity: no partial state in the per-line baseline");
    if (g_failures) {
        std::printf("r6_studio_script_kill_census: %d failure(s)\n", g_failures);
        return 1;
    }
    std::printf("r6_studio_script_kill_census: OK\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_studio_script_kill_census, int argc, char** argv) {
    QCoreApplication app(argc, argv);  // the SQLite store (Qt SQL) needs an application object
    if (argc >= 6 && std::string(argv[1]) == "child") return child(argv[2], argv[3], argv[4], argv[5]);
    int first = 1, last = 24;
    if (argc >= 5 && std::string(argv[3]) == "--songs") {
        const std::string r = argv[4];
        const auto dash = r.find('-');
        first = std::atoi(r.substr(0, dash).c_str());
        last = dash == std::string::npos ? first : std::atoi(r.substr(dash + 1).c_str());
    }
    if (argc < 3 || first < 1 || last > 24 || first > last) {
        std::printf("usage: r6_studio_script_kill_census <repo root> <work dir> [--songs A-B]\n");
        return 2;
    }
    return parent(argv[1], argv[2], first, last);
}
