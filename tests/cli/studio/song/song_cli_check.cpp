// MG-696 (R6-064) cli.r6_studio_song: `midigenesis_ws studio song create|status` (in process through mg::wscli::run, the
// code of midigenesis_ws) on real SQLite project folders holding the plan item 004 songs main-01 and main-08. Checks: a flow
// stopped after every step and resumed with --resume ends equal to a straight run (plan text sha256, generation plan
// sha256, draft head content hash); without --approve the flow stops at awaiting_approval and status reports no
// approval; main's head never changes; --dry-run on a project persists nothing; an uncertain plan request (mock fault
// uncertain_delivery) is refused on --resume with exit 7 until --abandon-uncertain, which records it and asks again.
// MG-4378: in a song whose notes an AI wrote the command refuses (exit 7) before it asks, books or saves anything.
// Usage: r6_studio_song_cli <repo root> <work dir>. Prints "r6_studio_song_cli: OK". Offline: mock provider only.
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
#include "midigenesis/workspace/provider_budget.h"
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
    auto opened = openWorkspaceDirectory(dir, "r6_studio_song_cli");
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

std::string mockScript(const std::string& name, const std::string& replyText, const std::string& fault) {
    Json r = Json::object();
    r["text"] = replyText;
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
    if (!fault.empty()) {
        Json f = Json::object();
        f["call"] = 1;
        f["fault"] = fault;
        Json faults = Json::object();
        faults["format"] = "mg.fault_schedule";
        faults["version"] = 1;
        faults["id"] = name;
        faults["faults"] = Json::array();
        faults["faults"].push(f);
        d["faults"] = faults;
    }
    return writeFile(name + ".mock.json", d.dump());
}

std::string slurp(const std::string& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

void resumeEqualsStraight(const std::string& nn) {
    const std::string straight = project("straight-" + nn, nn);
    const Json mainBefore = mainHead(straight);
    auto s = ws(create(straight, brief(nn), "approve", {"--approve"}));
    EXPECT(s.code == 0 && s.result()["outcome"].asString() == "approved", "straight run " + nn + ": " + describe(s));
    EXPECT(mainHead(straight) == mainBefore, "main unchanged by the straight run " + nn);

    const std::string stepped = project("stepped-" + nn, nn);
    const Json steppedMain = mainHead(stepped);
    const std::vector<std::string> steps = {"brief", "plan", "review", "generate", "approve"};
    Out last;
    for (std::size_t i = 0; i < steps.size(); ++i) {
        std::vector<std::string> extra;
        if (i > 0) extra.push_back("--resume");
        if (steps[i] == "approve") extra.push_back("--approve");
        last = ws(create(stepped, brief(nn), steps[i], extra));
        EXPECT(last.code == 0 && last.result()["step"].asString() == steps[i], "stepped " + nn + " to " + steps[i] + ": " + describe(last));
        auto st = ws({"song", "status", "--project", stepped, "--brief", brief(nn)});
        EXPECT(st.code == 0 && st.result()["step"].asString() == steps[i], "status after " + steps[i] + ": " + describe(st));
    }
    EXPECT(last.result()["plan"]["text_sha256"] == s.result()["plan"]["text_sha256"], "resume = straight: plan text sha256 " + nn);
    EXPECT(last.result()["generation_plan_sha256"] == s.result()["generation_plan_sha256"], "resume = straight: generation plan sha256 " + nn);
    EXPECT(last.result()["revision"]["content_hash"] == s.result()["revision"]["content_hash"],
           "resume = straight: draft content hash " + nn + " " + last.result()["revision"]["content_hash"].asString() + " vs " +
               s.result()["revision"]["content_hash"].asString());
    EXPECT(mainHead(stepped) == steppedMain, "main unchanged by the stepped run " + nn);
}

// MG-3538, MG-3546: a plan of many layers through the mock connection, from the request to the song.
void manyLayers(int layers) {
    const std::string number = std::to_string(layers);
    std::string plan = "MGL 1\nCOMPOSITION \"Layers\"\n" + std::string(layers > 16 ? "CHANNELS REPEAT\n" : "") +
                       "KEY A_MINOR\nTEMPO 96\nMETER 4/4\nSECTION VERSE1 8 BARS { TYPE VERSE; HARMONY main }\nHARMONY main { Am | F | C | G }\n"
                       "TRACK BASS_MAIN { ENGINE tresillo_bass; ROLE BASS; REGISTER E1..G2 }\nTRACK KIT { ENGINE drums_rock; ROLE DRUMS }\n";
    for (int i = 2; i < layers; ++i)
        plan += "TRACK LAYER_" + std::string(1, static_cast<char>('A' + i / 10)) + std::string(1, static_cast<char>('A' + i % 10)) +
                " { ENGINE contour_flat; ROLE " + (i == 2 ? "LEAD" : "PAD") + "; REGISTER C4..C6 }\n";
    Json reply = Json::object();
    reply["mgl"] = plan;
    const std::string script = mockScript("layers" + number, reply.dump(), "");
    const std::string briefFile = writeFile("layers" + number + ".json", R"({"schema":"mg.composer.brief/1","prompt":"a wide night piece"})");
    const std::string dir = project("layers-" + number, "01");
    EXPECT(ws({"consent", "record", "--project", dir, "--scope", "mock", "--i-agree"}).code == 0, "consent");
    EXPECT(ws({"budget", "set", "--project", dir, "--session", "studio", "--max-requests", "5"}).code == 0, "budget");
    const auto made = ws(create(dir, briefFile, "generate", {"--provider", "mock:" + script, "--layers", number}));
    EXPECT(made.code == 0 && made.result()["plan"]["source"].asString() == "model" && made.result()["step"].asString() == "generate",
           number + " layers: " + describe(made));
    EXPECT(made.result()["layers"]["chosen"].asInt() == layers, number + " layers are named in the result");
}

// MG-4378: a song folder whose song an AI wrote as an MG Chart (the writer is recorded).
std::string aiProject(const std::string& name) {
    const std::string dir = (g_work / name).string();
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir, ec);
    auto opened = openWorkspaceDirectory(dir, "r6_studio_song_cli");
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

std::size_t branchCount(const std::string& dir) { return ws({"branch", "list", "--project", dir}).result()["branches"].size(); }

// The attempts booked in the budget session `studio`, read from the song folder itself.
std::size_t booked(const std::string& dir) {
    auto opened = openWorkspaceDirectory(dir, "r6_studio_song_cli");
    if (!opened.ok()) return 999;
    auto a = ProviderBudgetLedger(*opened->store).attempts("studio");
    return a.ok() ? a.value().size() : 999;
}

void allow(const std::string& dir) {
    EXPECT(ws({"consent", "record", "--project", dir, "--scope", "mock", "--i-agree"}).code == 0, "consent");
    EXPECT(ws({"budget", "set", "--project", dir, "--session", "studio", "--max-requests", "5"}).code == 0, "budget");
}

// The refusal of a song with AI notes: exit 7, its code, 0 calls, and the ways on in words.
void expectRefusedByAiNotes(const Out& r, const std::string& what) {
    EXPECT(r.code == 7 && r.errCode() == "ws.service.ai_notes_protected", what + ": " + describe(r));
    EXPECT(r.result()["calls"].isInt() && r.result()["calls"].asInt() == 0, what + ": 0 calls");
    const std::string said = r.env["error"]["message"].asString();
    for (const char* part : {"notes that an AI wrote", "nothing was sent, booked or changed", "new song folder", "--branch", "AI song flow in the studio"})
        EXPECT(said.find(part) != std::string::npos, what + " says \"" + part + "\": " + said);
}

void songWithAiNotes(const std::string& mock) {
    const std::string dir = aiProject("ai-song");
    allow(dir);
    const Json before = mainHead(dir);
    const std::size_t lines = branchCount(dir);
    // With a provider: the plan would be asked for and booked although the song can't be made here.
    for (const char* until : {"plan", "review", "generate", "approve"})
        expectRefusedByAiNotes(ws(create(dir, brief("01"), until, {"--provider", "mock:" + mock})), std::string("provider, --until ") + until);
    // Without one: refused where the song would be written over.
    expectRefusedByAiNotes(ws(create(dir, brief("01"), "generate")), "no provider, --until generate");
    EXPECT(booked(dir) == 0 && branchCount(dir) == lines && mainHead(dir) == before, "refused: 0 attempts, no line, the song is unchanged");
    // Free and without a change of a note: works as before.
    const auto plan = ws(create(dir, brief("01"), "plan"));
    EXPECT(plan.code == 0 && plan.result()["plan"]["source"].asString() == "offline_fallback", "no provider, --until plan: " + describe(plan));
    const auto after = ws(create(dir, brief("01"), "generate", {"--resume"}));
    expectRefusedByAiNotes(after, "--resume to generate");
    EXPECT(after.env["error"]["message"].asString().find("--plan-out") == std::string::npos, "a plan that cost nothing is not advertised");
    EXPECT(mainHead(dir) == before, "the AI song is unchanged");
    // A line without AI notes is a place for the song.
    const std::string other = aiProject("ai-song-line");
    allow(other);
    const Json otherMain = mainHead(other);
    {
        auto opened = openWorkspaceDirectory(other, "r6_studio_song_cli");
        auto svc = WorkspaceService::open(*opened->store);
        const auto versions = svc.value().history("main", 100);
        const std::string first = versions.value().back().record.id.str();  // newest first
        EXPECT(svc.value().createBranch("empty", BranchKind::Alternative, first, Actor::user()).ok(), "a line at the empty first version");
    }
    const auto elsewhere = ws(create(other, brief("01"), "generate", {"--branch", "empty", "--provider", "mock:" + mock}));
    EXPECT(elsewhere.code == 0 && elsewhere.result()["step"].asString() == "generate" && elsewhere.result()["calls"].asInt() == 1,
           "--branch with a line without AI notes: " + describe(elsewhere));
    EXPECT(mainHead(other) == otherMain, "the AI song is unchanged beside it");
}

// A plan that was paid for before this check existed: its draft line holds the AI's notes.
void planBoughtBefore(const std::string& mock) {
    const std::string dir = project("bought", "01");
    allow(dir);
    const auto plan = ws(create(dir, brief("01"), "plan", {"--provider", "mock:" + mock}));
    EXPECT(plan.code == 0 && plan.result()["plan"]["source"].asString() == "model" && booked(dir) == 1, "the plan: " + describe(plan));
    const std::string draft = plan.result()["draft"].asString();
    {
        auto opened = openWorkspaceDirectory(dir, "r6_studio_song_cli");
        auto svc = WorkspaceService::open(*opened->store);
        const std::string chart = slurp((g_root / "tests/fixtures/chart/industrial-035.mgchart").string());
        EXPECT(chartproj::importChart(svc.value(), draft, chart, mg::chart::Dialect::Industrial, "claude-test-writer", Actor::user()).ok(), "AI notes on the draft");
    }
    const auto refused = ws(create(dir, brief("01"), "generate", {"--resume"}));
    expectRefusedByAiNotes(refused, "bought plan, --until generate");
    const std::string said = refused.env["error"]["message"].asString();
    EXPECT(said.find("kept on " + draft) != std::string::npos && said.find("--until review --plan-out FILE --resume") != std::string::npos,
           "the message says how to get the plan: " + said);
    const std::string file = (g_work / "bought.mgl").string();
    const auto out = ws(create(dir, brief("01"), "review", {"--resume", "--plan-out", file}));
    EXPECT(out.code == 0 && out.result()["step"].asString() == "review" && out.result()["calls"].asInt() == 0, "--until review --plan-out: " + describe(out));
    EXPECT(out.result()["plan_output"].isObject() && slurp(file).rfind("MGL 1", 0) == 0, "the plan is in the file");
    EXPECT(booked(dir) == 1, "nothing was asked or booked again");
}

void scriptMode() {
    manyLayers(9);
    manyLayers(32);
    resumeEqualsStraight("01");
    resumeEqualsStraight("08");

    // No approval without --approve.
    const std::string await = project("await", "01");
    auto a = ws(create(await, brief("01"), "approve"));
    EXPECT(a.code == 0 && a.result()["outcome"].asString() == "awaiting_approval", "awaiting approval: " + describe(a));
    auto st = ws({"song", "status", "--project", await});
    EXPECT(st.code == 0 && !st.result()["approved"].asBool() && st.result()["step"].asString() == "generate", "status: 0 approvals");

    // --dry-run persists nothing.
    const std::string dry = project("dry", "01");
    const Json dryMain = mainHead(dry);
    auto d = ws(create(dry, brief("01"), "generate", {"--dry-run"}));
    EXPECT(d.code == 0 && d.env["dry_run"].asBool(), "dry run: " + describe(d));
    EXPECT(!hasSongBranch(dry) && mainHead(dry) == dryMain, "dry run leaves the project unchanged");

    // Uncertain request: refused on resume until --abandon-uncertain.
    const std::string offline = (g_work / "reply.mgl").string();
    auto off = ws({"song", "create", "--brief", brief("01"), "--until", "generate", "--input", song("01"), "--seed", kSeed, "--plan-out", offline,
                   "--overwrite"});
    EXPECT(off.code == 0, "offline plan for the mock reply: " + describe(off));
    Json reply = Json::object();
    reply["mgl"] = slurp(offline);
    const std::string ok = mockScript("ok", reply.dump(), "");
    songWithAiNotes(ok);
    planBoughtBefore(ok);
    const std::string unc = mockScript("uncertain", reply.dump(), "uncertain_delivery");
    const std::string u = project("uncertain", "01");
    EXPECT(ws({"consent", "record", "--project", u, "--scope", "mock", "--i-agree"}).code == 0, "consent");
    EXPECT(ws({"budget", "set", "--project", u, "--session", "studio", "--max-requests", "5"}).code == 0, "budget");
    auto u1 = ws(create(u, brief("01"), "plan", {"--provider", "mock:" + unc}));
    EXPECT(u1.code == 10 && u1.errCode() == "studio.provider.uncertain_delivery", "uncertain delivery: " + describe(u1));
    auto u2 = ws(create(u, brief("01"), "generate", {"--provider", "mock:" + ok, "--resume"}));
    EXPECT(u2.code == 7 && u2.errCode() == "studio.song.uncertain", "resume refuses the uncertain request: " + describe(u2));
    auto u3 = ws(create(u, brief("01"), "generate", {"--provider", "mock:" + ok, "--resume", "--abandon-uncertain"}));
    EXPECT(u3.code == 0 && u3.result()["abandoned"].size() == 1 && u3.result()["plan"]["source"].asString() == "model" &&
               u3.result()["step"].asString() == "generate",
           "--abandon-uncertain asks again: " + describe(u3));
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_studio_song_cli, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    if (argc < 3) {
        std::printf("usage: r6_studio_song_cli <repo root> <work dir>\n");
        return 2;
    }
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    g_root = fs::path(argv[1]);
    g_work = fs::path(argv[2]);
    std::error_code ec;
    fs::remove_all(g_work, ec);
    fs::create_directories(g_work, ec);
    scriptMode();
    if (g_failures) {
        std::printf("r6_studio_song_cli: %d failure(s)\n", g_failures);
        return 1;
    }
    std::printf("r6_studio_song_cli: OK\n");
    return 0;
}
