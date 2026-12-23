// MG-4149 cli.studio_song_name_list: the person's private name list with `midigenesis_ws studio song create` (in process
// through mg::wscli::run, mock scripts only, every name invented). A plan with a listed name is refused twice, and the same
// plan is accepted without a list; a clean second answer goes on to the finished song; a list that cannot be read stops the
// command before a request is recorded, also with --dry-run and --fallback offline. The other names of the list are in no file
// of the song, no exported file and no output. Planted faults: the list is not handed to the planner; an unreadable list counts
// as empty; a reason quotes the list. Usage: studio_song_name_list <repo root> <work dir>. Prints "studio_song_name_list: OK".
#include "mg_test_main.h"
#include <QCoreApplication>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/plan_artist_scan.h"
#include "midigenesis/workspace/legacy_import.h"
#include "midigenesis/workspace/name_list.h"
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

constexpr const char* kSeed = "20261203";
constexpr const char* kUsed = "Zorblax Quintet";  // the listed name that the plan holds
constexpr const char* kOthers[] = {"Quib Ferro", "Mondrake Vile"};
fs::path g_root, g_work;
std::string g_output;     // everything the commands printed
std::string g_cleanPlan;  // the built-in planner's plan for the brief
int g_titleLine = 0;

struct Out {
    int code = -1;
    Json env;
    const Json& result() const { return env["result"]; }
    std::string errCode() const { return env["error"]["code"].asString(); }
    std::string message() const { return env["error"]["message"].asString(); }
};

Out ws(std::vector<std::string> args) {
    args.insert(args.begin(), "studio");
    args.push_back("--json");
    std::ostringstream o, e;
    std::istringstream in;
    Out r;
    r.code = mg::wscli::run(args, o, e, in);
    g_output += o.str() + e.str();
    auto j = Json::parse(o.str());
    if (j.ok()) r.env = j.value();
    return r;
}

std::string describe(const Out& r) { return "exit " + std::to_string(r.code) + " " + r.errCode() + " " + r.message(); }

bool holds(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

std::string slurp(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

fs::path writeFile(const std::string& name, const std::string& bytes) {
    const fs::path p = g_work / name;
    std::ofstream(p, std::ios::binary | std::ios::trunc) << bytes;
    return p;
}

void useList(const std::string& value) {
#ifdef _WIN32
    _putenv_s(kNameListEnv, value.c_str());
#else
    setenv(kNameListEnv, value.c_str(), 1);
#endif
}

std::string brief() { return (g_root / "tests/cli/studio/song/briefs/main-01.json").string(); }
std::string song() { return (g_root / "tests/fixtures/r6/main/songs/main-01.mgl").string(); }

// A song folder with consent and budget for the mock provider.
std::string project(const std::string& name) {
    const std::string dir = (g_work / name).string();
    fs::create_directories(dir);
    {
        auto opened = openWorkspaceDirectory(dir, "studio_song_name_list");
        auto read = readLegacy(song(), *legacyFormatForPath(song()), 1);
        EXPECT(opened.ok() && !opened->readOnly && read.ok(), "project " + name);
        if (!opened.ok() || !read.ok()) return dir;
        auto svc = WorkspaceService::create(*opened->store, "song cli");
        EXPECT(svc.ok() && importLegacy(svc.value(), read.value(), std::nullopt, Actor::user()).ok(), "project " + name);
    }
    EXPECT(ws({"consent", "record", "--project", dir, "--scope", "mock", "--i-agree"}).code == 0, "consent");
    EXPECT(ws({"budget", "set", "--project", dir, "--session", "studio", "--max-requests", "5"}).code == 0, "budget");
    return dir;
}

// Requests for a plan that the song holds, sent or not; -1 when the song cannot be read.
int recordedRequests(const std::string& dir) {
    auto opened = openWorkspaceDirectory(dir, "studio_song_name_list");
    if (!opened.ok()) return -1;
    auto svc = WorkspaceService::open(*opened->store);
    if (!svc.ok()) return -1;
    mg::orch::SongSessionPlanner planner(svc.value(), processIdGenerator());
    auto all = planner.history();
    if (!all.ok()) return -1;
    int n = 0;
    for (const auto& a : all.value()) n += a.requests;
    return n;
}

// Files below `dir` that hold `text`.
int filesHolding(const fs::path& dir, const std::string& text) {
    int n = 0;
    for (const auto& e : fs::recursive_directory_iterator(dir))
        if (e.is_regular_file() && holds(slurp(e.path()), text)) ++n;
    return n;
}

int g_minute = 0;  // one --clock minute per run: ids derive from --seed and --clock
std::vector<std::string> create(const std::string& dir, const std::string& until, const std::vector<std::string>& extra) {
    char clock[32];
    std::snprintf(clock, sizeof clock, "2026-12-05T%02d:%02d:00Z", (g_minute / 60) % 24, g_minute % 60);
    ++g_minute;
    std::vector<std::string> a = {"song", "create", "--brief", brief(), "--until", until, "--seed", kSeed, "--clock", clock, "--project", dir};
    a.insert(a.end(), extra.begin(), extra.end());
    return a;
}

// "mock:<file>" whose replies are `plans` in order, one per call.
std::string mockReplies(const std::string& name, const std::vector<std::string>& plans) {
    Json authored = Json::object();
    authored["format"] = "mg.authored_replies";
    authored["version"] = 1;
    authored["replies"] = Json::array();
    for (const auto& p : plans) {
        Json reply = Json::object();
        reply["mgl"] = p;
        Json r = Json::object();
        r["text"] = reply.dump();
        authored["replies"].push(r);
    }
    Json d = Json::object();
    d["format"] = "mg.mock_script";
    d["version"] = 1;
    d["name"] = name;
    d["replies"] = authored;
    return "mock:" + writeFile(name + ".mock.json", d.dump()).string();
}

// The clean plan with another title.
std::string planTitled(const std::string& title) {
    const auto from = g_cleanPlan.find("COMPOSITION ");
    return g_cleanPlan.substr(0, from) + "COMPOSITION \"" + title + "\"" + g_cleanPlan.substr(g_cleanPlan.find('\n', from));
}

bool makeCleanPlan() {
    const fs::path file = g_work / "clean.mgl";
    auto r = ws({"song", "create", "--brief", brief(), "--until", "generate", "--input", song(), "--seed", kSeed, "--plan-out", file.string(), "--overwrite"});
    EXPECT(r.code == 0 && !r.result().contains("names_checked"), "the plan for the mock replies, made offline: " + describe(r));
    g_cleanPlan = slurp(file);
    const auto at = g_cleanPlan.find("COMPOSITION ");
    EXPECT(at != std::string::npos, "the plan has a title line");
    if (at == std::string::npos) return false;
    g_titleLine = 1 + static_cast<int>(std::count(g_cleanPlan.begin(), g_cleanPlan.begin() + static_cast<std::ptrdiff_t>(at), '\n'));
    return true;
}

// The other two names are nowhere; the search itself finds the name that the plan holds.
void othersNowhere(const fs::path& dir) {
    EXPECT(filesHolding(dir, kUsed) > 0, "control: the search finds the name in the kept refused plan");
    for (const char* other : kOthers) EXPECT(filesHolding(dir, other) == 0, std::string("a file of the song holds ") + other);
}

void refusedByName(const std::string& list) {
    const std::string bad = planTitled(std::string(kUsed) + " tribute");
    const std::string script = mockReplies("named", {bad, bad});
    useList(list);
    const std::string dir = project("refused");
    auto r = ws(create(dir, "generate", {"--provider", script}));
    EXPECT(r.code == 5 && r.errCode() == "studio.song.plan" && holds(r.message(), mg::orch::kPlanArtistReferenceCode), "refused by name: " + describe(r));
    EXPECT(r.result()["calls"].asInt() == 2 && r.result()["names_checked"].asInt() == 3, "two calls, three names: " + r.result().dump());
    const Json& located = r.result()["refused_plan"]["located"];
    EXPECT(located["code"].asString() == mg::orch::kPlanArtistReferenceCode && located["where"].asString() == "line " + std::to_string(g_titleLine),
           "the refusal names the line: " + located.dump());
    EXPECT(r.result()["retained"]["steps"].dump() == "[\"brief\"]", "no plan is kept as accepted: " + r.result()["retained"].dump());
    othersNowhere(dir);

    // Without a list the same plan is accepted at once.
    useList(kNameListEnvNone);
    const std::string open = project("without-list");
    auto a = ws(create(open, "plan", {"--provider", script}));
    EXPECT(a.code == 0 && a.result()["plan"]["source"].asString() == "model" && a.result()["calls"].asInt() == 1, "accepted without a list: " + describe(a));
    EXPECT(!a.result().contains("names_checked"), "no list, no number");
}

void cleanSecondAnswer(const std::string& list) {
    const std::string script = mockReplies("clean-second", {planTitled(kUsed), g_cleanPlan});
    useList(list);
    const std::string dir = project("clean-second");
    const fs::path exported = g_work / "exported";
    fs::create_directories(exported);
    auto r = ws(create(dir, "generate", {"--provider", script, "--out-dir", exported.string()}));
    EXPECT(r.code == 0 && r.result()["step"].asString() == "generate" && r.result()["plan"]["source"].asString() == "model", "the clean answer goes on: " + describe(r));
    EXPECT(r.result()["calls"].asInt() == 2 && r.result()["names_checked"].asInt() == 3, "two calls, three names: " + describe(r));
    EXPECT(fs::exists(exported / "song.mid") && fs::exists(exported / "song.mgl"), "the song was exported");
    EXPECT(filesHolding(exported, kUsed) == 0, "the exported files do not hold the refused name");
    for (const char* other : kOthers) {
        EXPECT(filesHolding(exported, other) == 0, std::string("an exported file holds ") + other);
        EXPECT(filesHolding(dir, other) == 0, std::string("a file of the song holds ") + other);
    }
}

void unreadableList(const std::string& list) {
    const std::string script = mockReplies("unread", {g_cleanPlan});
    const std::string utf16 = writeFile("utf16.txt", std::string("\xFF\xFEQ\0u\0i\0b\0", 10)).string();
    useList(utf16);
    const std::string dir = project("unreadable");
    const std::vector<std::vector<std::string>> ways = {{"--dry-run"}, {}, {"--resume", "--fallback", "offline"}};
    for (const auto& way : ways) {
        std::vector<std::string> extra = {"--provider", script};
        extra.insert(extra.end(), way.begin(), way.end());
        const std::string name = way.empty() ? "plain" : way.front();
        auto r = ws(create(dir, "plan", extra));
        EXPECT(r.code == 5 && r.errCode() == "studio.validation.name_list", name + ": the list cannot be read: " + describe(r));
        EXPECT(holds(r.message(), utf16) && holds(r.message(), "UTF-8"), name + ": the message names the file and the cause: " + r.message());
        EXPECT(r.result()["calls"].isInt() && r.result()["calls"].asInt() == 0 && r.result()["fallback"]["used"].isBool() &&
                   !r.result()["fallback"]["used"].asBool(),
               name + ": nothing was sent or replaced: " + r.result().dump());
        EXPECT(recordedRequests(dir) == 0, name + ": no request is recorded");
    }
    // Offline the list is not read.
    const std::string offline = project("unreadable-offline");
    auto o = ws(create(offline, "plan", {}));
    EXPECT(o.code == 0 && !o.result().contains("names_checked"), "offline goes on: " + describe(o));
    // With a list that can be read the same song goes on.
    useList(list);
    auto g = ws(create(dir, "plan", {"--provider", script, "--resume"}));
    EXPECT(g.code == 0 && g.result()["calls"].asInt() == 1 && g.result()["names_checked"].asInt() == 3, "a good list goes on: " + describe(g));
    EXPECT(recordedRequests(dir) == 1, "control: a request that was sent is recorded");
}

}  // namespace

MG_TEST_MAIN_ARGS(studio_song_name_list, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    if (argc < 3) {
        std::printf("usage: studio_song_name_list <repo root> <work dir>\n");
        return 2;
    }
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    g_root = fs::path(argv[1]);
    g_work = fs::path(argv[2]);
    std::error_code ec;
    fs::remove_all(g_work, ec);
    fs::create_directories(g_work, ec);
    useList(kNameListEnvNone);
    if (makeCleanPlan()) {
        const std::string list =
            writeFile("names.txt", std::string("# private\n") + kUsed + "\n" + kOthers[0] + "\n" + kOthers[1] + "\n").string();
        refusedByName(list);
        cleanSecondAnswer(list);
        unreadableList(list);
        for (const char* other : kOthers) EXPECT(!holds(g_output, other), std::string("a command printed ") + other);
    }
    if (g_failures) {
        std::printf("studio_song_name_list: %d failure(s)\n", g_failures);
        return 1;
    }
    std::printf("studio_song_name_list: OK\n");
    return 0;
}
