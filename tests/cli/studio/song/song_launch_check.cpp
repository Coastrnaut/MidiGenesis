// MG-2870 cli.studio_song_launch: `midigenesis_ws studio song create|status` (in process through mg::wscli::run) with mock scripts only.
// A dry run that would send lists the launch prerequisites (brief, provider, consent, budget) with 0 calls and no branch; without
// consent (exit 8) or budget (exit 9) the error result marks the refused one. A plan refused after its one repair turn reports the
// located MGL error, the attempt, the refused text's sha256 and lines and the repair limit; `studio song status` shows the same
// record; the brief step stays on the draft branch and is listed as retained. Planted copies without the located error or the
// repair limit are rejected by the same check. Mode `cut` (MG-4205 cli.mg4205.cut_privacy): after a plan or provider-send
// reply cut at the output limit, no file in the song folder holds a byte of the reply's text.
// Usage: studio_song_launch <repo root> <work dir> [cut]. Prints "studio_song_launch: OK".
#include "mg_test_main.h"
#include <QCoreApplication>

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/workspace/chart_project.h"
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

constexpr const char* kSeed = "20261203";
fs::path g_root, g_work;

struct Out {
    int code = -1;
    Json env;
    const Json& result() const { return env["result"]; }
    std::string errCode() const { return env["error"]["code"].asString(); }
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

std::string describe(const Out& r) { return "exit " + std::to_string(r.code) + " " + r.errCode() + " " + r.env["error"]["message"].asString(); }

std::string song(const std::string& nn) { return (g_root / "tests/fixtures/r6/main/songs" / ("main-" + nn + ".mgl")).string(); }
std::string brief(const std::string& nn) { return (g_root / "tests/cli/studio/song/briefs" / ("main-" + nn + ".json")).string(); }

bool makeProject(const std::string& dir, const std::string& nn) {
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir, ec);
    auto opened = openWorkspaceDirectory(dir, "studio_song_launch");
    if (!opened.ok() || opened->readOnly) return false;
    auto read = readLegacy(song(nn), *legacyFormatForPath(song(nn)), 1);
    if (!read.ok()) return false;
    auto svc = WorkspaceService::create(*opened->store, "song cli");
    if (!svc.ok()) return false;
    return importLegacy(svc.value(), read.value(), std::nullopt, Actor::user()).ok();
}

std::string project(const std::string& name, const std::string& nn) {
    const std::string dir = (g_work / name).string();
    EXPECT(makeProject(dir, nn), "project " + name);
    return dir;
}

Json mainHead(const std::string& dir) { return ws({"info", "--project", dir}).env["result"]["head"]; }

bool hasSongBranch(const std::string& dir) {
    auto r = ws({"branch", "list", "--project", dir});
    for (const auto& b : r.result()["branches"].asArray())
        if (b["name"].asString().rfind("song-", 0) == 0) return true;
    return false;
}

// Each invocation on a project runs at its own --clock minute: ids derive from --seed and --clock, so two runs on one
// project with the same pair would mint the same ids (the store refuses them).
int g_minute = 0;
std::string nextClock() {
    char buf[32];
    std::snprintf(buf, sizeof buf, "2026-12-05T%02d:%02d:00Z", (g_minute / 60) % 24, g_minute % 60);
    ++g_minute;
    return buf;
}

std::vector<std::string> create(const std::string& dir, const std::string& briefFile, const std::string& until, std::vector<std::string> extra = {}) {
    std::vector<std::string> a = {"song", "create", "--brief", briefFile, "--until", until, "--seed", kSeed, "--clock", nextClock(), "--project", dir};
    for (auto& e : extra) a.push_back(e);
    return a;
}

std::string writeFile(const std::string& name, const std::string& text) {
    const fs::path p = g_work / name;
    std::ofstream out(p, std::ios::binary);
    out << text;
    return p.string();
}


// A mock script whose replies are `texts` in order (one per call).
std::string mockReplies(const std::string& name, const std::vector<std::string>& texts) {
    Json authored = Json::object();
    authored["format"] = "mg.authored_replies";
    authored["version"] = 1;
    authored["replies"] = Json::array();
    for (const auto& t : texts) {
        Json r = Json::object();
        r["text"] = t;
        authored["replies"].push(r);
    }
    Json d = Json::object();
    d["format"] = "mg.mock_script";
    d["version"] = 1;
    d["name"] = name;
    d["replies"] = authored;
    return writeFile(name + ".mock.json", d.dump());
}

// The prerequisite statuses in order, "name=status,...".
std::string prereqs(const Json& list) {
    std::string s;
    for (const auto& p : list.asArray()) s += (s.empty() ? "" : ",") + p["name"].asString() + "=" + p["status"].asString();
    return s;
}

// The check of a refused-plan record: located error, attempt, exact text and the one-repair limit all visible.
bool validRefusal(const Json& rp) {
    return rp.isObject() && rp["attempt"].isString() && !rp["attempt"].asString().empty() && rp["text_sha256"].isString() &&
           rp["text_sha256"].asString().size() == 64 && rp["lines"].isInt() && rp["lines"].asInt() > 0 && rp["located"].isObject() &&
           !rp["located"]["code"].asString().empty() && rp["located"]["where"].isString() && rp["reasons"].isInt() &&
           rp["reasons"].asInt() >= 1 && rp["repair_turns_used"].isInt() && rp["repair_turns_used"].asInt() == 1 && rp["repair_limit"].isInt() &&
           rp["repair_limit"].asInt() == 1;
}

// A copy of `j` without the key `drop` (the planted results).
Json without(const Json& j, const std::string& drop) {
    Json c = Json::object();
    for (const auto& [k, v] : j.asObject())
        if (k != drop) c[k] = v;
    return c;
}

const char* kBadPlan =
    "MGL 1\nCOMPOSITION \"Refused\"\nKEY A_MINOR\nTEMPO 96\nMETER 4/4\nSECTION VERSE1 8 BARS { TYPE VERSE; HARMONY main }\n"
    "HARMONY main { Am | F | C | G }\nTRACK LEAD { ENGINE no_such_engine_mg2870; ROLE LEAD }\n";

// MG-4378: a song folder whose song an AI wrote as an MG Chart (the writer is recorded).
std::string aiProject(const std::string& name) {
    const std::string dir = (g_work / name).string();
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir, ec);
    auto opened = openWorkspaceDirectory(dir, "studio_song_launch");
    std::ifstream in(g_root / "tests/fixtures/chart/industrial-035.mgchart", std::ios::binary);
    std::ostringstream text;
    text << in.rdbuf();
    bool made = false;
    if (opened.ok() && !opened->readOnly)
        if (auto svc = WorkspaceService::create(*opened->store, "ai song"); svc.ok())
            made = chartproj::importChart(svc.value(), "main", text.str(), mg::chart::Dialect::Industrial, "claude-test-writer", Actor::user()).ok();
    EXPECT(made, "AI song " + name);
    return dir;
}

void dryRuns() {
    Json reply = Json::object();
    reply["mgl"] = kBadPlan;
    const std::string script = mockReplies("dry", {reply.dump()});
    // All prerequisites hold: would_send, nothing sent, nothing stored.
    const std::string ok = project("dry-ok", "01");
    EXPECT(ws({"consent", "record", "--project", ok, "--scope", "mock", "--i-agree"}).code == 0, "consent");
    EXPECT(ws({"budget", "set", "--project", ok, "--session", "studio", "--max-requests", "5"}).code == 0, "budget");
    const Json okMain = mainHead(ok);
    auto d = ws(create(ok, brief("01"), "plan", {"--provider", "mock:" + script, "--dry-run"}));
    EXPECT(d.code == 0 && d.result()["outcome"].asString() == "would_send", "dry run would send: " + describe(d));
    EXPECT(prereqs(d.result()["prerequisites"]) == "brief=ok,provider=ok,consent=ok,budget=ok", "all prerequisites ok: " + prereqs(d.result()["prerequisites"]));
    EXPECT(d.result()["calls"].asInt() == 0, "dry run: 0 calls");
    EXPECT(!hasSongBranch(ok) && mainHead(ok) == okMain, "dry run stores nothing");
    // No consent.
    const std::string nc = project("dry-noconsent", "01");
    auto c = ws(create(nc, brief("01"), "plan", {"--provider", "mock:" + script, "--dry-run"}));
    EXPECT(c.code == 8, "no consent exits 8: " + describe(c));
    EXPECT(prereqs(c.result()["prerequisites"]) == "brief=ok,provider=ok,consent=refused,budget=not_checked",
           "consent refused: " + prereqs(c.result()["prerequisites"]));
    EXPECT(!hasSongBranch(nc), "no consent: no branch");
    // No budget.
    const std::string nb = project("dry-nobudget", "01");
    EXPECT(ws({"consent", "record", "--project", nb, "--scope", "mock", "--i-agree"}).code == 0, "consent");
    auto b = ws(create(nb, brief("01"), "plan", {"--provider", "mock:" + script, "--dry-run"}));
    EXPECT(b.code == 9, "no budget exits 9: " + describe(b));
    EXPECT(prereqs(b.result()["prerequisites"]) == "brief=ok,provider=ok,consent=ok,budget=refused", "budget refused: " + prereqs(b.result()["prerequisites"]));
    EXPECT(!hasSongBranch(nb), "no budget: no branch");
    // MG-4378: a dry run answers whether the call would work, so in a song with AI notes it refuses like the call itself.
    const std::string ai = aiProject("dry-ai-song");
    auto n = ws(create(ai, brief("01"), "plan", {"--provider", "mock:" + script, "--dry-run"}));
    EXPECT(n.code == 7 && n.errCode() == "ws.service.ai_notes_protected" && n.result()["calls"].asInt() == 0, "AI notes, dry run: " + describe(n));
    EXPECT(!hasSongBranch(ai), "AI notes: no branch");
}

void refusedPlan() {
    Json reply = Json::object();
    reply["mgl"] = kBadPlan;
    const std::string script = mockReplies("refused", {reply.dump(), reply.dump()});
    const std::string dir = project("refused", "01");
    EXPECT(ws({"consent", "record", "--project", dir, "--scope", "mock", "--i-agree"}).code == 0, "consent");
    EXPECT(ws({"budget", "set", "--project", dir, "--session", "studio", "--max-requests", "5"}).code == 0, "budget");
    auto r = ws(create(dir, brief("01"), "generate", {"--provider", "mock:" + script}));
    EXPECT(r.code != 0 && r.errCode() == "studio.song.plan", "the plan is refused: " + describe(r));
    const Json rp = r.result()["refused_plan"];
    EXPECT(validRefusal(rp), "the refusal shows the located error, the attempt and the repair limit: " + rp.dump());
    EXPECT(r.result()["calls"].asInt() == 2, "two calls: the answer and its one repair (no resend)");
    std::printf("refused_plan: %s\n", rp.dump().c_str());
    const Json kept = r.result()["retained"];
    EXPECT(kept["draft"].asString().rfind("song-", 0) == 0 && kept["steps"].dump() == "[\"brief\"]" && !kept["revision"].asString().empty(),
           "the brief step is retained: " + kept.dump());
    EXPECT(hasSongBranch(dir), "the draft branch stays");
    auto st = ws({"song", "status", "--project", dir, "--brief", brief("01")});
    EXPECT(st.code == 0 && st.result()["refused_plan"] == rp, "status re-opens the refused plan: " + describe(st));
    EXPECT(st.result()["revision"]["id"] == kept["revision"], "status names the retained draft head");
    // Planted copies: the same check rejects them.
    const Json noLocated = without(rp, "located");
    EXPECT(!validRefusal(noLocated), "planted: no located error is rejected");
    const Json noLimit = without(rp, "repair_limit");
    EXPECT(!validRefusal(noLimit), "planted: no repair limit is rejected");
}

// With --fallback offline the refused plan is still stored; the flow continues with the built-in planner (announced).
void refusedThenOffline() {
    Json reply = Json::object();
    reply["mgl"] = kBadPlan;
    const std::string script = mockReplies("refused-offline", {reply.dump(), reply.dump()});
    const std::string dir = project("refused-offline", "01");
    EXPECT(ws({"consent", "record", "--project", dir, "--scope", "mock", "--i-agree"}).code == 0, "consent");
    EXPECT(ws({"budget", "set", "--project", dir, "--session", "studio", "--max-requests", "5"}).code == 0, "budget");
    auto r = ws(create(dir, brief("01"), "plan", {"--provider", "mock:" + script, "--fallback", "offline"}));
    EXPECT(r.code == 0 && r.result()["fallback"]["used"].asBool(), "the flow continues offline, announced: " + describe(r));
    auto st = ws({"song", "status", "--project", dir, "--brief", brief("01")});
    EXPECT(st.code == 0 && validRefusal(st.result()["refused_plan"]), "status still shows the refused plan: " + describe(st));
}

// ---------------- MG-4205 cli.mg4205.cut_privacy ----------------
// A plan reply cut at the output limit is returned once and never stored: after the cut, no byte of any file in the song
// folder (database, -wal, exports, audit, attempts, the run file written there) holds the marker that stands only in the
// reply. [planted: the first MG-4205 version, which kept the text as cut_reply in the flow record -> marker found]
std::string cutScript(const std::string& name, const std::string& text) {
    Json r = Json::object();
    r["text"] = text;
    r["stop_reason"] = "max_tokens";
    Json authored = Json::object();
    authored["format"] = "mg.authored_replies";
    authored["version"] = 1;
    authored["replies"] = Json::array();
    authored["replies"].push(r);
    Json d = Json::object();
    d["format"] = "mg.mock_script";
    d["version"] = 1;
    d["name"] = name;
    d["replies"] = authored;
    return writeFile(name + ".mock.json", d.dump());  // in the work dir, outside the song folder
}

// The files under `dir` whose bytes contain `needle`.
std::vector<std::string> filesHolding(const fs::path& dir, const std::string& needle) {
    std::vector<std::string> found;
    std::error_code ec;
    for (auto it = fs::recursive_directory_iterator(dir, ec); !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
        if (!it->is_regular_file(ec)) continue;
        std::ifstream in(it->path(), std::ios::binary);
        std::ostringstream bytes;
        bytes << in.rdbuf();
        if (bytes.str().find(needle) != std::string::npos) found.push_back(it->path().string());
    }
    return found;
}

void cutPrivacy() {
    const std::string marker = "MG4205-PRIVACY-MARKER-k3v";
    Json reply = Json::object();
    reply["mgl"] = kBadPlan;
    reply["note"] = marker;
    const std::string dir = project("cut-privacy", "01");
    EXPECT(ws({"consent", "record", "--project", dir, "--scope", "mock", "--i-agree"}).code == 0, "consent");
    EXPECT(ws({"budget", "set", "--project", dir, "--session", "studio", "--max-requests", "5"}).code == 0, "budget");
    // The scan itself finds a planted copy (control), then the copy is removed.
    const fs::path control = fs::path(dir) / "control.txt";
    { std::ofstream(control, std::ios::binary) << marker; }
    EXPECT(filesHolding(dir, marker).size() == 1, "control: the scan finds a planted copy of the marker");
    std::error_code ec;
    fs::remove(control, ec);
    auto r = ws(create(dir, brief("01"), "plan", {"--provider", "mock:" + cutScript("cut-privacy-plan", reply.dump())}));
    EXPECT(r.code == 10 && r.errCode() == "studio.provider.reply_cut", "song create: the cut plan reply is refused: " + describe(r));
    EXPECT(r.result()["received"]["text"].asString() == reply.dump(), "song create: the text is returned once in the result");
    auto st = ws({"song", "status", "--project", dir, "--brief", brief("01")});
    EXPECT(st.code == 0 && st.result()["cut_reply"]["cut"].asBool() && !st.result()["cut_reply"].contains("text"), "song status: the facts only: " + describe(st));
    // provider send with a run file: it holds the sent request (mock, on purpose, MG-1281) but never the reply. The file
    // stands beside the song folder, because the studio writes no output file inside a song folder.
    const fs::path runDir = g_work / "cut-privacy-run";
    fs::create_directories(runDir, ec);
    const std::string runFile = (runDir / "send.run.json").string();
    auto sendCut = ws({"provider", "send", "--project", dir, "--prompt", "hi", "--provider", "mock:" + cutScript("cut-privacy-send", reply.dump()), "--out", runFile});
    EXPECT(sendCut.code == 10 && sendCut.errCode() == "studio.provider.reply_cut", "provider send: the cut reply is refused: " + describe(sendCut));
    EXPECT(fs::exists(runFile), "provider send: the run file was written");
    EXPECT(filesHolding(runDir, "\"stop_reason\"").size() == 1, "provider send: the run file names the stop reason");
    for (const auto& f : filesHolding(runDir, marker)) EXPECT(false, "the cut reply's text is in the run file " + f);
    {  // without --json the text is printed, and still stored nowhere
        std::ostringstream o, e;
        std::istringstream in;
        const int code = mg::wscli::run({"studio", "provider", "send", "--project", dir, "--prompt", "hi", "--provider",
                                         "mock:" + cutScript("cut-privacy-plain", reply.dump())}, o, e, in);
        EXPECT(code == 10 && o.str().find("start of the cut-off reply") != std::string::npos && o.str().find(reply.dump()) != std::string::npos,
               "provider send without --json: the text is printed: " + o.str());
    }
    for (const auto& f : filesHolding(dir, marker)) EXPECT(false, "the cut reply's text is stored in " + f);
}

}  // namespace

MG_TEST_MAIN_ARGS(studio_song_launch, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    if (argc < 3) {
        std::printf("usage: studio_song_launch <repo root> <work dir> [cut]\n");
        return 2;
    }
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    g_root = fs::path(argv[1]);
    g_work = fs::path(argv[2]);
    std::error_code ec;
    fs::remove_all(g_work, ec);
    fs::create_directories(g_work, ec);
    if (argc > 3 && std::string(argv[3]) == "cut") {  // MG-4205 cli.mg4205.cut_privacy
        cutPrivacy();
    } else {
        dryRuns();
        refusedPlan();
        refusedThenOffline();
    }
    if (g_failures) {
        std::printf("studio_song_launch: %d failure(s)\n", g_failures);
        return 1;
    }
    std::printf("studio_song_launch: OK\n");
    return 0;
}
