// MG-696: Qt-free checks of `studio song create` and `studio song status` on in-memory song workspaces (a test
// host maps a project name to a fresh workspace built deterministically, so a dry run gets an identical copy).
//   flow      core.r6_studio_song_flow: three briefs (tests/cli/studio/song/briefs, mg.composer.brief/1) x the five --until
//             values exit 0 and report that step; parity with the studio page's calls (saveForDispatch,
//             planDraftFromBrief, planOffline, generationPlanText, adoptAndStart, compilePlan) on an identical copy: plan
//             text sha256, generation plan sha256 and draft head content hash per brief; main unchanged; approve only with
//             --approve; usage, io, parse and validation refusals save nothing; the plan item 004 sidecar path (--input, genre
//             block, --out/--plan-out); song status.
//   fallback  core.r6_studio_song_fallback_announced: offline by default (no provider key, 0 calls); each mock failure
//             kind exits 10 with fallback {used:false} after exactly one provider call; --fallback offline continues
//             with the built-in plan, announced as used in the result and the plan provenance; consent (8) and budget
//             (9) refuse before any call; a mock plan reply is adopted as a model plan; an uncertain request is refused
//             on resume (7) until --abandon-uncertain.
//   cut       core.mg4205.cut_reply (MG-4205): a plan or provider-send reply cut at the output limit (stop reason
//             max_tokens) exits 10 with studio.provider.reply_cut, returns the received text once (result.received with --json, two
//             marker lines without it, also when a later step fails) and never stores it in the song; the run file stays
//             content-free; --fallback offline follows a cut, announced; every reply's stop
//             reason is named (plan.replies); one code fence around a correct plan is taken off, prose or two fences
//             are refused as before.
// Usage: r6_studio_song_flow_check <flow|fallback|cut> <repo root> <work dir>. Prints "r6_studio_song_flow_check: OK".
#include "mg_test_main.h"

#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/ai/audit.h"
#include "midigenesis/composer/ai_song_flow.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/generators/genre_profiles.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "studio_core.h"
#include "studio_provider.h"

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

constexpr const char* kSeed = "20261203";
constexpr const char* kClock = "2026-12-05T00:00:00Z";
fs::path g_root, g_work;

std::string slurp(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

std::string writeFile(const std::string& name, const std::string& text) {
    const fs::path p = g_work / name;
    std::ofstream out(p, std::ios::binary);
    out << text;
    return mg::pathToUtf8(p);
}

std::string brief(const std::string& nn) { return mg::pathToUtf8(g_root / "tests/cli/studio/song/briefs" / ("main-" + nn + ".json")); }
std::string sidecar(const std::string& nn) { return mg::pathToUtf8(g_root / "tests/fixtures/r6/main/sidecars" / ("main-" + nn + ".targets.json")); }
std::string song(const std::string& nn) { return mg::pathToUtf8(g_root / "tests/fixtures/r6/main/songs" / ("main-" + nn + ".mgl")); }

// ---------------- host: fresh deterministic in-memory projects ----------------
struct Seeded {
    std::int64_t ms = 1764892800000;  // 2025-12-05T00:00:00Z
    std::uint64_t state = 0x696;
};

std::shared_ptr<MemoryWorkspaceStore> buildFresh() {
    auto store = std::make_shared<MemoryWorkspaceStore>();
    auto seeded = std::make_shared<Seeded>();
    IdGenerator ids([seeded] { return seeded->ms += 7; },
                    [seeded](std::uint8_t* out, std::size_t n) {
                        for (std::size_t i = 0; i < n; ++i) {
                            seeded->state = seeded->state * 6364136223846793005ull + 1442695040888963407ull;
                            out[i] = static_cast<std::uint8_t>(seeded->state >> 56);
                        }
                        return true;
                    });
    WorkspaceService::Clock clock = [seeded] { return UtcTime{seeded->ms += 11}; };
    auto svc = WorkspaceService::create(*store, "R6 song flow", ids, clock);
    if (!svc.ok()) return {};
    return store;
}

std::map<std::string, std::shared_ptr<MemoryWorkspaceStore>> g_stores;

st::Host testHost() {
    st::Host h;
    h.program = "r6_studio_song_flow_check";
    h.openProject = [](const std::string& dir, bool, bool dryRun) -> mg::Result<st::ProjectAccess> {
        auto k = g_stores.find(dir);
        if (k == g_stores.end()) return mg::Error{"ws.cli.not_found", "no such test project"};
        st::ProjectAccess a;
        a.store = dryRun ? buildFresh() : k->second;
        return a;
    };
    return h;
}

void project(const std::string& name) {
    g_stores[name] = buildFresh();
    EXPECT(g_stores[name] != nullptr, "fixture built: " + name);
}

struct RunOut {
    int code = -1;
    Json env;
    std::string out, err;
    const Json& result() const { return env["result"]; }
    std::string errCode() const { return env["error"]["code"].asString(); }
};

// Entry i of a JSON array; null when it is absent (Json's own [] takes a name).
const Json& item(const Json& list, std::size_t i) {
    static const Json none;
    return list.isArray() && i < list.asArray().size() ? list.asArray()[i] : none;
}

RunOut run(std::vector<std::string> args) {
    args.insert(args.begin(), "studio");
    args.push_back("--json");
    std::ostringstream out, err;
    std::istringstream in;
    RunOut r;
    r.code = st::run(args, testHost(), out, err, in);
    r.out = out.str();
    r.err = err.str();
    auto j = Json::parse(r.out);
    if (j.ok()) r.env = j.value();
    return r;
}

// The same command as a person types it: without --json (code, out and err only).
RunOut runPlain(std::vector<std::string> args) {
    args.insert(args.begin(), "studio");
    std::ostringstream out, err;
    std::istringstream in;
    RunOut r;
    r.code = st::run(args, testHost(), out, err, in);
    r.out = out.str();
    r.err = err.str();
    return r;
}

std::string describe(const RunOut& r) {
    return "exit " + std::to_string(r.code) + " " + r.env["error"]["code"].asString() + " " + r.env["error"]["message"].asString();
}

std::vector<std::string> branchNames(const std::string& projectName) {
    std::vector<std::string> names;
    auto svc = WorkspaceService::open(*g_stores[projectName]);
    if (!svc.ok()) return names;
    auto bs = svc->branches();
    if (bs.ok())
        for (const auto& b : bs.value()) names.push_back(b.name);
    return names;
}

std::string mainHead(const std::string& projectName) {
    auto svc = WorkspaceService::open(*g_stores[projectName]);
    if (!svc.ok()) return "";
    auto s = svc->snapshot("main");
    return s.ok() ? s->revision.id.str() : std::string();
}

bool anySongBranch(const std::string& projectName) {
    for (const auto& n : branchNames(projectName))
        if (n.rfind("song-", 0) == 0) return true;
    return false;
}

std::vector<std::string> create(const std::string& projectName, const std::string& briefFile, const std::string& until,
                                std::vector<std::string> extra = {}) {
    std::vector<std::string> a = {"song", "create", "--brief", briefFile, "--until", until, "--seed", kSeed, "--clock", kClock};
    if (!projectName.empty()) {
        a.push_back("--project");
        a.push_back(projectName);
    }
    for (auto& e : extra) a.push_back(e);
    return a;
}

// ---------------- library parity: the studio page's calls on an identical copy ----------------
struct Parity {
    std::string planSha, genSha, contentHash;
    bool ok = false;
};

Parity libraryFlow(const std::string& projectName, const std::string& briefFile) {
    Parity p;
    auto svc = WorkspaceService::open(*g_stores[projectName]);
    if (!svc.ok()) return p;
    auto b = mg::composer::parseBrief(slurp(mg::pathFromUtf8(briefFile)));
    if (!b.ok()) return p;
    const std::string draft = "song-" + mg::composer::briefHash(b.value()).substr(0, 12);
    if (!svc->createBranch(draft, BranchKind::Draft, "main", Actor::user()).ok()) return p;
    auto ticket = mg::composer::saveForDispatch(svc.value(), draft, b.value());
    if (!ticket.ok()) return p;
    const auto base = mg::composer::planDraftFromBrief(b.value());
    mg::orch::SongSessionPlanner planner(svc.value());
    auto out = planner.planOffline(base, ticket->hash, mg::orch::FallbackAnnouncement{"offline by default", true});
    if (!out.ok()) return p;
    p.planSha = mg::sha256Hex(out->mgl);
    mg::orch::PlanDraft reviewed = out->draft;
    if (b->tempo) reviewed.brief.tempoBpm = static_cast<int>(*b->tempo + 0.5);
    if (b->meter) {
        reviewed.brief.meterNumerator = b->meter->numerator;
        reviewed.brief.meterDenominator = b->meter->denominator;
    }
    auto gen = mg::composer::generationPlanText(out->mgl, reviewed);
    if (!gen.ok()) return p;
    p.genSha = mg::sha256Hex(gen.value());
    mg::orch::SessionService sessions(svc->store());
    mg::orch::DurableSessionConfig cfg;
    cfg.branch = draft;
    cfg.brief = b->prompt;
    if (!planner.adoptAndStart(out->attempt, reviewed, cfg, sessions, mg::orch::TaskActor::user(), false).ok()) return p;
    auto bridge = DocumentBridge::attach(svc.value(), draft);
    if (!bridge.ok()) return p;
    CompileRequest req;
    req.source = gen.value();
    req.seed = 20261203;
    req.baseToken = bridge->token();
    // MG-1544 amendment 005: the studio page compiles a plan into a song with no note as a new song, with the pad and bass
    // guard on (StudioDocument::commitPlan, stepGuard), as `studio song create` does by default.
    req.guardPadBass = mg::gen::newSongGuard(&bridge->score(), {});
    auto c = compilePlan(bridge.value(), req);
    if (!c.ok()) return p;
    auto head = svc->snapshot(draft);
    if (!head.ok()) return p;
    p.contentHash = head->revision.envelopeHash;
    p.ok = true;
    return p;
}

// ---------------- flow ----------------
void flowMode() {
    const std::vector<std::string> briefs = {"01", "08", "16"};
    const std::vector<std::string> steps = {"brief", "plan", "review", "generate", "approve"};
    for (const auto& nn : briefs) {
        for (const auto& u : steps) {
            const std::string name = "flow-" + nn + "-" + u;
            project(name);
            const std::string before = mainHead(name);
            auto r = run(create(name, brief(nn), u, u == "approve" ? std::vector<std::string>{"--approve"} : std::vector<std::string>{}));
            EXPECT(r.code == 0, "brief " + nn + " --until " + u + ": " + describe(r));
            if (r.code != 0) continue;
            const Json& res = r.result();
            EXPECT(res["step"].asString() == u, "brief " + nn + " --until " + u + " reports step " + res["step"].asString());
            EXPECT(res["outcome"].asString() == (u == "approve" ? "approved" : "reached"), "outcome " + res["outcome"].asString());
            EXPECT(res["draft"].asString().rfind("song-", 0) == 0 && res["draft"].asString().size() == 17, "draft song-<sha12>");
            EXPECT(res["calls"].asInt() == 0 && !res.contains("provider"), "offline: no provider key, 0 calls");
            EXPECT(!res["fallback"]["used"].asBool(), "offline by default is not a fallback");
            EXPECT(mainHead(name) == before, "main unchanged by --until " + u);
            if (u != "brief") EXPECT(res["plan"]["source"].asString() == "offline_fallback", "offline plan source");
            if (u == "generate" || u == "approve")
                EXPECT(res["revision"]["branch"].asString() == res["draft"].asString() && !res["revision"]["content_hash"].asString().empty(),
                       "generate commits on the draft");
            // MG-3517: the four specialists are in the result once the notes are made, and not before.
            const bool made = u == "generate" || u == "approve";
            EXPECT(made ? res["specialists"].size() == 4 : !res.contains("specialists"), "specialists of song create --until " + u);
            auto status = run({"song", "status", "--brief", brief(nn), "--project", name});
            EXPECT(status.code == 0 && status.result()["step"].asString() == u, "song status step after --until " + u + ": " + describe(status));
            EXPECT(made ? status.result()["specialists"].size() == 4 : !status.result().contains("specialists"),
                   "specialists of song status after --until " + u);
            if (made && status.result()["specialists"].size() == 4)
                EXPECT(!status.result()["specialists"].asArray().at(0)["run"].asBool() && !status.result()["specialists"].asArray().at(0)["reason"].asString().empty(),
                       "a command runs no role, with the reason");
        }
        // Approve without --approve: awaiting_approval, nothing approved.
        {
            const std::string name = "await-" + nn;
            project(name);
            auto r = run(create(name, brief(nn), "approve"));
            EXPECT(r.code == 0 && r.result()["outcome"].asString() == "awaiting_approval" && r.result()["step"].asString() == "generate",
                   "approve needs --approve: " + describe(r) + " " + r.result()["outcome"].asString());
            auto status = run({"song", "status", "--project", name});
            EXPECT(status.code == 0 && !status.result()["approved"].asBool(), "status: not approved");
        }
        // Parity with the studio page's calls on an identical copy.
        {
            const std::string cli = "par-cli-" + nn, lib = "par-lib-" + nn;
            project(cli);
            project(lib);
            auto r = run(create(cli, brief(nn), "generate"));
            const Parity p = libraryFlow(lib, brief(nn));
            EXPECT(p.ok, "library flow ran for brief " + nn);
            EXPECT(r.code == 0 && r.result()["plan"]["text_sha256"].asString() == p.planSha, "parity: plan text sha256, brief " + nn);
            EXPECT(r.result()["generation_plan_sha256"].asString() == p.genSha, "parity: generation plan sha256, brief " + nn);
            EXPECT(r.result()["revision"]["content_hash"].asString() == p.contentHash,
                   "parity: draft head content hash, brief " + nn + " cli " + r.result()["revision"]["content_hash"].asString() + " lib " + p.contentHash);
        }
    }
    // MG-4871 T013: the approval was stored, but the command ended before its own record named the session. The next call
    // takes the approved session up again, says so, and stores no second plan, session or approval.
    {
        const std::string name = "approved-before";
        project(name);
        EXPECT(run(create(name, brief("01"), "review")).code == 0, "MG-4871: the plan is reviewed");
        auto svc = WorkspaceService::open(*g_stores[name]);
        EXPECT(svc.ok(), "MG-4871: the song opens");
        if (svc.ok()) {
            mg::orch::SongSessionPlanner planner(svc.value());
            mg::orch::SessionService sessions(svc->store());
            auto all = planner.history();
            EXPECT(all.ok() && all->size() == 1 && all->front().draft, "MG-4871: one proposed plan");
            if (all.ok() && all->size() == 1 && all->front().draft) {
                mg::orch::DurableSessionConfig cfg;
                cfg.mode = SessionMode::Guided;
                for (const auto& b : branchNames(name))
                    if (b.rfind("song-", 0) == 0) cfg.branch = b;
                auto adopted = planner.adoptAndStart(all->front().attempt, *all->front().draft, cfg, sessions, mg::orch::TaskActor::user(), false);
                EXPECT(adopted.ok(), "MG-4871: approved outside the command's own record");
            }
            auto r = run(create(name, brief("01"), "generate", {"--resume"}));
            EXPECT(r.code == 0 && r.result()["note"].asString() == "the plan was already approved; starting its generation",
                   "MG-4871: the approved session is taken up: " + describe(r) + " " + r.result()["note"].asString());
            EXPECT(sessions.list().ok() && sessions.list()->size() == 1, "MG-4871: one session");
            auto again = run(create(name, brief("01"), "generate", {"--resume"}));
            EXPECT(again.code == 0 && !again.result().contains("note") && sessions.list()->size() == 1, "MG-4871: a repeated call starts nothing: " + describe(again));
            // Outside reading S3: the song is made, so the studio must not offer to start this plan's generation.
            const auto ran = planner.resumeApproved(all.ok() && !all->empty() ? all->front().attempt : std::string(), sessions, false);
            EXPECT(!ran.ok() && ran.error().code == "orch.llmplan.has_run", "MG-4871: a generation by the command counts as this plan's run");
        }
    }
    // MG-4871 (second reading N3, third reading N5): the command is stopped by a failing write, once at each of its writes. A made song is
    // never without word of its plan's run, or the studio would offer a second one that can cost. When only the note fails, the command
    // says so. --resume goes on from every stop after the approval.
    {
        project("counted");
        const auto before = g_stores["counted"]->publishedCommitsForTest();
        EXPECT(run(create("counted", brief("01"), "generate")).code == 0, "MG-4871: the same command without a fault");
        const auto commits = static_cast<int>(g_stores["counted"]->publishedCommitsForTest() - before);
        int approved = 0, madeAndStopped = 0, noteFailed = 0;
        for (int k = 0; k < commits; ++k) {
            const std::string at = "MG-4871, write " + std::to_string(k + 1) + " of " + std::to_string(commits) + " fails: ", name = "stopped-" + std::to_string(k);
            project(name);
            g_stores[name]->failCommitAfterForTest(k);
            auto r = run(create(name, brief("01"), "generate"));
            auto svc = WorkspaceService::open(*g_stores[name]);
            EXPECT(svc.ok(), at + "the song opens");
            if (!svc.ok()) continue;
            const auto plan = [&] {
                auto all = mg::orch::SongSessionPlanner(svc.value()).history();
                return all.ok() && !all->empty() ? all->back() : mg::orch::PlanAttemptView{};
            };
            bool made = false;
            for (const auto& b : branchNames(name))
                if (b.rfind("song-", 0) == 0)
                    if (auto head = svc->snapshot(b); head.ok()) made = !head->envelope.score.tracks.empty();
            EXPECT(!made || mg::composer::planRunTrace(svc.value(), plan()) == mg::composer::PlanRunTrace::Ran || plan().runStarted, at + "a made song tells of the run");
            madeAndStopped += made && r.code != 0;
            const std::string said = r.result()["plan_run_note"].asString();
            if (r.code == 0) {
                ++noteFailed;
                EXPECT(made && said.rfind("the song is made; ", 0) == 0 && said.find("could not be stored") != std::string::npos && said.find("--resume") != std::string::npos,
                       at + "only the note may fail quietly, and it is said: " + said);
            }
            if (!plan().adoptedPlan) continue;
            ++approved;
            auto again = run(create(name, brief("01"), "generate", {"--resume"}));
            EXPECT(again.code == 0 && !again.result().contains("plan_run_note") && plan().runStarted, at + "--resume goes on and the note is stored: " + describe(again));
            if (r.code == 0)
                EXPECT(again.result()["revision"]["id"].asString() == r.result()["revision"]["id"].asString(), at + "--resume makes nothing again");
        }
        EXPECT(noteFailed == 1 && madeAndStopped > 0 && approved > madeAndStopped,
               "MG-4871: the stops that matter happened: " + std::to_string(noteFailed) + " " + std::to_string(madeAndStopped) + " " + std::to_string(approved));
    }
    // Refusals: nothing saved.
    project("bad");
    auto bad = [&](std::vector<std::string> args, int exit, const std::string& code, const std::string& what) {
        auto r = run(args);
        EXPECT(r.code == exit && r.errCode() == code, what + ": " + describe(r));
        EXPECT(!anySongBranch("bad"), what + ": nothing saved");
    };
    bad(create("bad", brief("01"), "nowhere"), 2, "studio.usage.until", "unknown --until");
    bad(create("bad", brief("01"), "plan", {"--approve"}), 2, "studio.usage.approve", "--approve before step 5");
    bad(create("bad", mg::pathToUtf8(g_work / "missing.json"), "plan"), 3, "studio.io.brief", "missing brief");
    bad(create("bad", writeFile("notjson.json", "tempo 120"), "plan"), 4, "studio.parse.brief", "brief not JSON");
    bad(create("bad", writeFile("tempo.json", R"({"schema":"mg.composer.brief/1","prompt":"x","tempo":999})"), "plan"), 5, "studio.validation.brief",
        "tempo out of range");
    {
        auto j = Json::parse(slurp(mg::pathFromUtf8(sidecar("01"))));
        Json d = j.value();
        d["length_bars"]["value"] = 41;
        bad(create("bad", writeFile("sum.json", d.dump()), "plan"), 5, "studio.validation.brief", "sections do not sum to the length");
    }
    bad(create("bad", brief("01"), "plan", {"--provider", "local:qwen"}), 7, "studio.provider.unavailable_in_cli", "local provider");
    // A second create of the same brief needs --resume.
    project("again");
    EXPECT(run(create("again", brief("01"), "plan")).code == 0, "first create");
    auto again = run(create("again", brief("01"), "plan"));
    EXPECT(again.code == 7 && again.errCode() == "studio.song.exists", "second create without --resume: " + describe(again));
    auto resumed = run(create("again", brief("01"), "generate", {"--resume"}));
    EXPECT(resumed.code == 0 && resumed.result()["step"].asString() == "generate" && resumed.result()["resumed"].asBool(), "resume: " + describe(resumed));
    // The plan item 004 sidecar path on --input: genre block, --out and --plan-out.
    for (const auto& nn : {"01", "08", "16"}) {
        const std::string mid = mg::pathToUtf8(g_work / (std::string("side-") + nn + ".mid"));
        const std::string mgl = mg::pathToUtf8(g_work / (std::string("side-") + nn + ".mgl"));
        auto r = run({"song", "create", "--brief", sidecar(nn), "--until", "generate", "--input", song(nn), "--seed", kSeed, "--out", mid, "--plan-out", mgl,
                      "--overwrite"});
        EXPECT(r.code == 0, std::string("sidecar ") + nn + ": " + describe(r));
        const Json& g = r.result()["genre"];
        EXPECT(g["used"].isString() && g["default"].asString() == "synthwave" && g["available"].size() > 1, std::string("genre block ") + nn);
        // MG-4135 US3: "available" is the program's one style list, item for item.
        const auto& ids = mg::gen::genreProfileIds();
        bool same = g["available"].size() == ids.size();
        for (std::size_t i = 0; same && i < ids.size(); ++i) same = g["available"].asArray()[i].asString() == ids[i];
        EXPECT(same, std::string("available is the style list ") + nn);
        EXPECT(g["fallback_announced"].asBool() == (g["requested"].asString() != g["used"].asString()), "announced exactly when the preset differs");
        EXPECT(r.result()["unused_words"].isNull(), std::string("targets have no words of a person ") + nn);  // MG-4264
        EXPECT(fs::exists(mg::pathFromUtf8(mid)) && fs::exists(mg::pathFromUtf8(mgl)), "outputs written");
        auto adh = run({"adherence", "--plan", mgl, "--brief", sidecar(nn), "--score", mid});
        EXPECT(adh.code == 0 && adh.result()["outcome"].isString(), std::string("adherence scores the outputs ") + nn + ": " + describe(adh));
    }
    // A preset the build plans with is honoured; an unknown hint is announced.
    {
        auto j = Json::parse(slurp(mg::pathFromUtf8(sidecar("01"))));
        Json d = j.value();
        d["hints"]["genre"] = "no_such_genre";
        auto r = run({"song", "create", "--brief", writeFile("unknown-genre.json", d.dump()), "--until", "plan", "--input", song("01")});
        EXPECT(r.code == 0 && r.result()["genre"]["used"].asString() == "synthwave" && r.result()["genre"]["fallback_announced"].asBool(),
               "unknown genre hint announced: " + describe(r));
        d["hints"]["genre"] = "jazz";
        auto k = run({"song", "create", "--brief", writeFile("jazz.json", d.dump()), "--until", "plan", "--input", song("01")});
        EXPECT(k.code == 0 && k.result()["genre"]["used"].asString() == "jazz" && !k.result()["genre"]["fallback_announced"].asBool(),
               "jazz honoured: " + describe(k));
    }
    auto none = run({"song", "status", "--input", song("01")});
    EXPECT(none.code == 0 && none.result()["draft"].asString().empty(), "status without a flow");
}

// ---------------- fallback ----------------
// MG-4205: `stops` gives the stop reason of each reply in order (missing: the mock's default end_turn).
std::string mockScript(const std::string& name, const std::vector<std::string>& replies, const std::string& fault,
                       const std::vector<std::string>& stops = {}) {
    Json rs = Json::array();
    for (std::size_t i = 0; i < replies.size(); ++i) {
        Json r = Json::object();
        r["text"] = replies[i];
        if (i < stops.size()) r["stop_reason"] = stops[i];
        rs.push(r);
    }
    Json authored = Json::object();
    authored["format"] = "mg.authored_replies";
    authored["version"] = 1;
    authored["replies"] = rs;
    Json d = Json::object();
    d["format"] = "mg.mock_script";
    d["version"] = 1;
    d["name"] = name;
    d["replies"] = authored;
    if (!fault.empty()) {
        Json f = Json::object();
        f["call"] = 1;
        f["fault"] = fault;
        if (fault == "timeout") f["latency_ms"] = 10;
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

void consentAndBudget(const std::string& name) {
    auto c = run({"consent", "record", "--project", name, "--scope", "mock", "--i-agree"});
    EXPECT(c.code == 0, "consent: " + describe(c));
    auto b = run({"budget", "set", "--project", name, "--session", "studio", "--max-requests", "10"});
    EXPECT(b.code == 0, "budget: " + describe(b));
}

void fallbackMode() {
    // A valid plan for a mock reply: the generation plan of an offline run of the same brief.
    const std::string planFile = mg::pathToUtf8(g_work / "reply-plan.mgl");
    auto off = run({"song", "create", "--brief", brief("01"), "--until", "generate", "--input", song("01"), "--seed", kSeed, "--plan-out", planFile,
                    "--overwrite"});
    EXPECT(off.code == 0 && !off.result().contains("provider") && off.result()["calls"].asInt() == 0, "offline: " + describe(off));
    Json reply = Json::object();
    reply["mgl"] = slurp(mg::pathFromUtf8(planFile));
    const std::string ok = mockScript("plan-ok", {reply.dump()}, "");

    for (const std::string fault : {"timeout", "rate_limited", "refusal", "malformed_output", "server_error"}) {
        const std::string script = mockScript("fail-" + fault, {reply.dump()}, fault);
        const std::string name = "fail-" + fault;
        project(name);
        consentAndBudget(name);
        const std::string before = mainHead(name);
        auto r = run(create(name, brief("01"), "plan", {"--provider", "mock:" + script}));
        EXPECT(r.code == 10 && r.errCode().rfind("studio.provider.", 0) == 0, fault + ": exit 10: " + describe(r));
        EXPECT(r.result()["fallback"].isObject() && !r.result()["fallback"]["used"].asBool() && r.result()["calls"].asInt() == 1,
               fault + ": fallback {used:false} after exactly one call");
        EXPECT(mainHead(name) == before, fault + ": main unchanged");
        const std::string name2 = "fb-" + fault;
        project(name2);
        consentAndBudget(name2);
        auto f = run(create(name2, brief("01"), "generate", {"--provider", "mock:" + script, "--fallback", "offline"}));
        EXPECT(f.code == 0 && f.result()["fallback"]["used"].asBool() && !f.result()["fallback"]["reason"].asString().empty(),
               fault + ": --fallback offline is announced: " + describe(f));
        EXPECT(f.result()["plan"]["source"].asString() == "offline_fallback" && f.result()["calls"].asInt() == 1 &&
                   f.result()["provider"]["is_mock"].asBool(),
               fault + ": offline plan after one call, provider labelled mock");
        EXPECT(!f.env["warnings"].asArray().empty(), fault + ": the fallback is a warning too");
        auto svc = WorkspaceService::open(*g_stores[name2]);
        mg::orch::SongSessionPlanner planner(svc.value());
        auto view = planner.attempt(f.result()["plan"]["attempt"].asString());
        EXPECT(view.ok() && view.value() && view.value()->provenance.source == mg::orch::kPlanSourceOffline &&
                   !view.value()->provenance.fallbackReason.empty(),
               fault + ": plan provenance records the announced fallback");
    }
    // Consent (8) and budget (9) refuse before any call.
    project("noconsent");
    auto nc = run(create("noconsent", brief("01"), "plan", {"--provider", "mock:" + ok}));
    EXPECT(nc.code == 8 && nc.errCode() == "studio.consent.required" && nc.result()["calls"].asInt() == 0, "no consent: " + describe(nc));
    project("nobudget");
    EXPECT(run({"consent", "record", "--project", "nobudget", "--scope", "mock", "--i-agree"}).code == 0, "consent");
    auto nb = run(create("nobudget", brief("01"), "plan", {"--provider", "mock:" + ok}));
    EXPECT(nb.code == 9 && nb.result()["calls"].asInt() == 0, "no budget session: " + describe(nb));
    // A mock plan reply is the model plan.
    project("model");
    consentAndBudget("model");
    auto m = run(create("model", brief("01"), "approve", {"--provider", "mock:" + ok, "--approve"}));
    EXPECT(m.code == 0 && m.result()["plan"]["source"].asString() == "model" && m.result()["calls"].asInt() == 1 &&
               m.result()["outcome"].asString() == "approved" && !m.result()["fallback"]["used"].asBool(),
           "mock plan adopted: " + describe(m) + " " + m.result()["plan"]["status"].asString());
    EXPECT(m.result()["unused_words"].isNull(), "no list of unused words for the plan of a model");  // MG-4264
    // T016 (SC-001): the CLI's model plan equals the studio planner's reply check of the same mock reply.
    {
        project("par-mock");
        auto svc = WorkspaceService::open(*g_stores["par-mock"]);
        auto b = mg::composer::parseBrief(slurp(mg::pathFromUtf8(brief("01"))));
        auto prov = st::resolveProvider("mock:" + ok);
        EXPECT(svc.ok() && b.ok() && prov.ok(), "parity copy, brief and mock resolve");
        if (svc.ok() && b.ok() && prov.ok()) {
            // The studio planner stores the MGL its reply check extracts (checkLlmPlanReply); the CLI hands it the reply
            // text inside the {"mgl": ...} object MG-685 requires.
            auto check = mg::orch::checkLlmPlanReply(reply["mgl"].asString(), mg::composer::planDraftFromBrief(b.value()));
            EXPECT(check.ok && mg::sha256Hex(check.mgl) == m.result()["plan"]["text_sha256"].asString(),
                   "parity: the CLI's model plan text sha256 equals the studio planner's check of the same mock reply");
        }
    }
    // T017 (FR-007): a replay provider (a session audit recorded from the plan request) is labelled replay, passes consent
    // and budget and is sent once.
    {
        project("replay-rec");
        auto svc = WorkspaceService::open(*g_stores["replay-rec"]);
        auto b = mg::composer::parseBrief(slurp(mg::pathFromUtf8(brief("01"))));
        mg::ai::ProviderCapabilities caps;
        caps.kind = mg::ai::ProviderKind::Mock;
        caps.systemPrompt = true;
        caps.maxOutputTokens = 8192;
        mg::ai::StructuredResponse sr;
        sr.ok = true;
        sr.text = reply.dump();
        sr.stopReasonRaw = "end_turn";
        sr.stopReason = mg::ai::StopReason::EndTurn;
        mg::ai::ScriptedModelProvider inner("recorded-mock", caps, {sr});
        mg::ai::SessionAudit audit;
        audit.sessionId = "mg696-fixture";
        audit.appVersion = "test";
        audit.createdUtc = "2026-12-05T00:00:00.000Z";
        audit.systemPrompt = true;
        audit.maxOutputTokens = 8192;
        mg::ai::RecordingProvider rec(inner, audit, true, mg::ai::PrivacyPolicy{});
        mg::orch::SongSessionPlanner planner(svc.value());
        auto ask = planner.begin(mg::composer::planDraftFromBrief(b.value()), mg::composer::briefHash(b.value()), mg::orch::labelOf(rec, "studio-cli"));
        EXPECT(ask.ok(), "record the plan request");
        if (ask.ok()) (void)rec.send(ask->request);
        const std::string auditFile = writeFile("plan.audit.json", mg::ai::auditToJson(audit).dump());
        project("replay");
        EXPECT(run({"consent", "record", "--project", "replay", "--scope", "replay", "--i-agree"}).code == 0, "replay consent");
        EXPECT(run({"budget", "set", "--project", "replay", "--session", "studio", "--max-requests", "5"}).code == 0, "replay budget");
        auto rp = run(create("replay", brief("01"), "generate", {"--provider", "replay:" + auditFile}));
        EXPECT(rp.code == 0 && rp.result()["provider"]["class"].asString() == "replay" && rp.result()["provider"]["is_mock"].asBool() &&
                   rp.result()["calls"].asInt() == 1 && rp.result()["plan"]["source"].asString() == "model",
               "replay provider: " + describe(rp));
        project("replay-noconsent");
        auto rn = run(create("replay-noconsent", brief("01"), "plan", {"--provider", "replay:" + auditFile}));
        EXPECT(rn.code == 8 && rn.result()["calls"].asInt() == 0, "replay without consent: " + describe(rn));
    }
    // An uncertain request: exit 10; resume refused with 7; --abandon-uncertain asks again.
    project("uncertain");
    consentAndBudget("uncertain");
    const std::string unc = mockScript("uncertain", {reply.dump()}, "uncertain_delivery");
    auto u1 = run(create("uncertain", brief("01"), "plan", {"--provider", "mock:" + unc, "--fallback", "offline"}));
    EXPECT(u1.code == 10 && u1.errCode() == "studio.provider.uncertain_delivery" && !u1.result()["fallback"]["used"].asBool(),
           "uncertain: no fallback, nothing resent: " + describe(u1));
    auto u2 = run(create("uncertain", brief("01"), "plan", {"--provider", "mock:" + ok, "--resume"}));
    EXPECT(u2.code == 7 && u2.errCode() == "studio.song.uncertain", "resume refuses an uncertain request: " + describe(u2));
    auto u3 = run(create("uncertain", brief("01"), "plan", {"--provider", "mock:" + ok, "--resume", "--abandon-uncertain"}));
    EXPECT(u3.code == 0 && u3.result()["abandoned"].size() == 1 && u3.result()["plan"]["source"].asString() == "model",
           "--abandon-uncertain records the attempt and asks again: " + describe(u3));
    auto status = run({"song", "status", "--project", "uncertain"});
    EXPECT(status.code == 0 && status.result()["step"].asString() == "plan", "status after the abandoned attempt");
}

// ---------------- MG-4205: cut replies, stop reasons, one code fence ----------------
// core.mg4205.cut_reply. Each block names the planted fault it catches.
bool hasKey(const Json& j, const std::string& key) {
    if (j.isObject()) {
        for (const auto& [k, v] : j.asObject())
            if (k == key || hasKey(v, key)) return true;
    } else if (j.isArray()) {
        for (const auto& v : j.asArray())
            if (hasKey(v, key)) return true;
    }
    return false;
}

const char* kBrokenPlan =
    "MGL 1\nCOMPOSITION \"Refused\"\nKEY A_MINOR\nTEMPO 96\nMETER 4/4\nSECTION VERSE1 8 BARS { TYPE VERSE; HARMONY main }\n"
    "HARMONY main { Am | F | C | G }\nTRACK LEAD { ENGINE no_such_engine_mg4205; ROLE LEAD }\n";

void cutMode() {
    const std::string planFile = mg::pathToUtf8(g_work / "reply-plan.mgl");
    auto off = run({"song", "create", "--brief", brief("01"), "--until", "generate", "--input", song("01"), "--seed", kSeed, "--plan-out", planFile,
                    "--overwrite"});
    EXPECT(off.code == 0, "offline plan for the scripted reply: " + describe(off));
    Json reply = Json::object();
    reply["mgl"] = slurp(mg::pathFromUtf8(planFile));
    const std::string whole = reply.dump();
    Json broken = Json::object();
    broken["mgl"] = kBrokenPlan;

    // AC-2/AC-3 song create: a whole plan that stopped at the output limit is cut, not used, returned once and never
    // stored in the song (MG-4131 FR-014; transcripts are off: the studio CLI has none).
    // [planted: the stop reason ignored -> exit 0, plan.source model]  [planted: received dropped -> no received object]
    // [planted: the text stored as cut_reply in the flow record (the first MG-4205 version) -> marker found in the song]
    {
        Json marked = reply;
        marked["note"] = "MG4205-CUT-MARKER-q7x";
        const std::string cutText = marked.dump();
        const std::string script = mockScript("cut-plan", {cutText}, "", {"max_tokens"});
        project("cut");
        consentAndBudget("cut");
        const std::string before = mainHead("cut");
        auto r = run(create("cut", brief("01"), "plan", {"--provider", "mock:" + script}));
        EXPECT(r.code == 10 && r.errCode() == "studio.provider.reply_cut", "cut plan: exit 10 reply_cut: " + describe(r));
        const std::string msg = r.env["error"]["message"].asString();
        EXPECT(msg.find("cut at the output limit") != std::string::npos && msg.find("was not used") != std::string::npos &&
                   msg.find("not kept in the song") != std::string::npos && msg.find("save this output") != std::string::npos,
               "cut plan: the message names the cut, that the text is not kept in the song and how to keep it: " + msg);
        const Json& got = r.result()["received"];
        EXPECT(got["text"].asString() == cutText && got["bytes"].asInt() == static_cast<std::int64_t>(cutText.size()) &&
                   got["sha256"].asString() == mg::sha256Hex(cutText) && got["stop_reason"].asString() == "max_tokens" && got["turn"].asInt() == 0,
               "cut plan: the received text is returned once and named: " + got.dump());
        const Json& rs = r.result()["replies"];
        EXPECT(rs.isArray() && rs.asArray().size() == 1 && item(rs, 0)["stop_reason"].asString() == "max_tokens" && item(rs, 0)["turn"].asInt() == 0,
               "cut plan: the reply's stop reason is listed: " + rs.dump());
        EXPECT(r.result()["calls"].asInt() == 1 && !r.result()["fallback"]["used"].asBool(), "cut plan: one call, no fallback");
        EXPECT(mainHead("cut") == before, "cut plan: main unchanged");
        auto st = run({"song", "status", "--project", "cut", "--brief", brief("01")});
        const Json& facts = st.result()["cut_reply"];
        EXPECT(st.code == 0 && facts["cut"].asBool() && facts["sha256"].asString() == mg::sha256Hex(cutText) && facts["stop_reason"].asString() == "max_tokens" &&
                   facts["bytes"].asInt() == static_cast<std::int64_t>(cutText.size()) && facts["turn"].asInt() == 0 && !facts.contains("text"),
               "cut plan: song status shows the cut's facts, not its text: " + describe(st) + " " + facts.dump());
        EXPECT(st.out.find("MG4205-CUT-MARKER") == std::string::npos, "cut plan: song status does not print the text");
        // Nowhere in the song: every branch's stored drafts (the flow record lives there) hold no part of the reply
        // text; the provider audit and attempt records hold hashes only by type.
        auto svc = WorkspaceService::open(*g_stores["cut"]);
        EXPECT(svc.ok(), "cut plan: the song opens");
        if (svc.ok()) {
            auto bs = svc->branches();
            EXPECT(bs.ok() && !bs.value().empty(), "cut plan: branches");
            if (bs.ok())
                for (const auto& b : bs.value()) {
                    auto drafts = mg::ws::latestDrafts(svc.value(), b.name);
                    EXPECT(drafts.ok() && drafts->dump().find("MG4205-CUT-MARKER") == std::string::npos, "cut plan: no reply text in the drafts of " + b.name);
                }
        }
    }
    // Without --json the text is shown too: exactly as received, between two lines that say it is cut off and not used
    // (reader's finding 2026-12-23: only the error line was printed, and the text was lost).
    // [planted: emit prints nothing for an error -> no text on standard output]
    {
        const auto block = [](const std::string& text) {
            return "----- start of the cut-off reply: not complete, not used (stop reason max_tokens, " + std::to_string(text.size()) + " bytes, SHA-256 " +
                   mg::sha256Hex(text) + ") -----\n" + text + "\n----- end of the cut-off reply: it is not stored in the song -----\n";
        };
        Json marked = reply;
        marked["note"] = "MG4205-PLAIN-MARKER-w2d";
        const std::string cutText = marked.dump(1);  // several lines, as a model writes
        project("cut-plain");
        consentAndBudget("cut-plain");
        auto r = runPlain(create("cut-plain", brief("01"), "plan", {"--provider", "mock:" + mockScript("cut-plain", {cutText}, "", {"max_tokens"})}));
        EXPECT(r.code == 10 && r.err.find("error: studio.provider.reply_cut: ") != std::string::npos, "cut plan without --json: exit 10 and the error line: " + r.err);
        EXPECT(r.out == block(cutText), "cut plan without --json: the text as received between the marker lines: " + r.out);
        EXPECT(r.err.find("MG4205-PLAIN-MARKER") == std::string::npos && r.err.find("two marker lines") != std::string::npos,
               "cut plan without --json: the error line says where the text is and does not repeat it: " + r.err);
        auto svc = WorkspaceService::open(*g_stores["cut-plain"]);
        EXPECT(svc.ok(), "cut plan without --json: the song opens");
        if (svc.ok()) {
            auto bs = svc->branches();
            EXPECT(bs.ok() && !bs.value().empty(), "cut plan without --json: branches");
            if (bs.ok())
                for (const auto& b : bs.value()) {
                    auto drafts = mg::ws::latestDrafts(svc.value(), b.name);
                    EXPECT(drafts.ok() && drafts->dump().find("MG4205-PLAIN-MARKER") == std::string::npos, "cut plan without --json: no reply text in the drafts of " + b.name);
                }
        }

        auto s = runPlain({"provider", "send", "--project", "cut-plain", "--prompt", "hi", "--provider",
                           "mock:" + mockScript("cut-plain-send", {cutText}, "", {"max_tokens"})});
        EXPECT(s.code == 10 && s.out == block(cutText), "send cut without --json: the text as received between the marker lines: " + s.out);

        auto e = runPlain({"provider", "send", "--project", "cut-plain", "--prompt", "hi", "--provider",
                           "mock:" + mockScript("cut-plain-empty", {""}, "", {"max_tokens"})});
        EXPECT(e.code == 10 && e.out.find("----- cut-off reply without any text (stop reason max_tokens, 0 bytes") == 0, "send cut without text: said so: " + e.out);

        // A reply that is not a JSON object is shown too, marked not usable (MG-4363 FR-008; MG-4205 amendment 001 replaces
        // "every other error prints nothing on standard output" for it).
        auto m = runPlain({"provider", "send", "--project", "cut-plain", "--prompt", "hi", "--provider",
                           "mock:" + mockScript("cut-plain-prose", {"no object"}, "", {"end_turn"})});
        EXPECT(m.code == 10 && m.out == "----- start of the provider's reply: not a JSON object, not usable (stop reason end_turn, 9 bytes, SHA-256 " +
                                            mg::sha256Hex("no object") + ") -----\nno object\n----- end of the provider's reply: it is not stored in the song -----\n",
               "a prose reply without --json: shown, marked not usable (MG-4363): " + m.out);

        // With --fallback offline the command succeeds: the whole result is printed, the cut text in it, and a warning names it.
        project("cut-plain-fb");
        consentAndBudget("cut-plain-fb");
        auto f = runPlain(create("cut-plain-fb", brief("01"), "plan",
                                 {"--provider", "mock:" + mockScript("cut-plain-fb", {cutText}, "", {"max_tokens"}), "--fallback", "offline"}));
        EXPECT(f.code == 0 && f.out.find("MG4205-PLAIN-MARKER") != std::string::npos && f.err.find("the plan reply was cut off and not used") != std::string::npos,
               "cut + fallback without --json: text in the result, warning: " + f.err);
    }
    // A later error of the same command doesn't lose the text: the cut is followed by the offline plan, and then the
    // plan file stops the command: another program made it meanwhile (MG-4834: one that is there before the start is refused first).
    // [planted: cutReply not kept on the invocation -> no text]
    {
        for (const bool json : {true, false}) {
            const std::string name = json ? "cut-later-json" : "cut-later";
            const std::string midi = writeFile(name + ".mid", ""), taken = writeFile(name + ".plan.mgl", "");
            fs::remove(mg::pathFromUtf8(midi));
            fs::remove(mg::pathFromUtf8(taken));
            st::setOutputProbeForTest([&](const auto&) { writeFile(name + ".plan.mgl", "theirs"); });
            project(name);
            consentAndBudget(name);
            const auto args = create(name, brief("01"), "generate",
                                     {"--provider", "mock:" + mockScript(name, {whole}, "", {"max_tokens"}), "--fallback", "offline", "--out", midi, "--plan-out", taken});
            auto r = json ? run(args) : runPlain(args);
            st::setOutputProbeForTest({});
            EXPECT(r.code != 0 && r.err.find("studio.output.exists") != std::string::npos, name + ": the later error: " + r.err);
            if (json) EXPECT(r.result()["received"]["text"].asString() == whole, name + ": received in the error result: " + describe(r));
            else EXPECT(r.out.find("\n" + whole + "\n----- end of the cut-off reply") != std::string::npos, name + ": the text is printed: " + r.out);
        }
    }
    // What the message says about the text is true with and without a text (response.truncated brings none).
    EXPECT(st::cutReplyNote(Json()).find("returned no text") != std::string::npos && st::cutReplyNote(Json()).find("received.text") == std::string::npos,
           "a cut without a text doesn't promise one");
    {
        Json m = Json::object();
        m["outcome"] = "cut";
        EXPECT(!st::receivedReply(m, "", 0).isObject(), "a cut without a text has no received object");
    }
    // The failure response.truncated (how the Claude adapter reports a cut before any answer) through both commands: named
    // as a cut without a text, one call, main unchanged. [planted: the response.truncated branch removed -> another code]
    {
        project("cut-limit");
        consentAndBudget("cut-limit");
        const std::string before = mainHead("cut-limit");
        auto r = run(create("cut-limit", brief("01"), "plan", {"--provider", "mock:" + mockScript("cut-limit", {whole}, "output_limit")}));
        auto s = run({"provider", "send", "--project", "cut-limit", "--prompt", "hi", "--provider",
                      "mock:" + mockScript("cut-limit-send", {whole}, "output_limit")});
        for (const auto* x : {&r, &s}) {
            const std::string msg = x->env["error"]["message"].asString();
            EXPECT(x->code == 10 && x->errCode() == "studio.provider.reply_cut", "output limit before an answer: exit 10 reply_cut: " + describe(*x));
            EXPECT(msg.find("cut at the output limit") != std::string::npos && msg.find("returned no text") != std::string::npos,
                   "output limit before an answer: the message says that no text came: " + msg);
            EXPECT(!hasKey(x->result(), "received"), "output limit before an answer: no received text: " + x->result().dump());
        }
        EXPECT(r.result()["calls"].asInt() == 1 && mainHead("cut-limit") == before, "output limit before an answer: one call, main unchanged");
    }
    // T021: the shared check itself. [planted: the response.truncated branch removed]
    {
        mg::ai::StructuredResponse truncated;
        truncated.ok = false;
        truncated.failure = mg::ai::makeFailure(mg::ai::FailureKind::LimitExceeded, "response.truncated", "cut at the output limit");
        mg::ai::StructuredResponse maxTokens;
        maxTokens.ok = true;
        maxTokens.stopReason = mg::ai::StopReason::MaxTokens;
        mg::ai::StructuredResponse endTurn;
        endTurn.ok = true;
        endTurn.stopReason = mg::ai::StopReason::EndTurn;
        mg::ai::StructuredResponse timeout;
        timeout.ok = false;
        timeout.failure = mg::ai::makeFailure(mg::ai::FailureKind::Timeout, "transport.timeout", "timed out");
        EXPECT(st::replyIsCut(truncated) && st::replyIsCut(maxTokens) && !st::replyIsCut(endTurn) && !st::replyIsCut(timeout),
               "replyIsCut: response.truncated and max_tokens are cut, end_turn and a timeout are not");
    }
    // FR-006: --fallback offline follows a cut, announced, and the cut reply stays named. [planted: received dropped]
    {
        const std::string script = mockScript("cut-fb", {whole}, "", {"max_tokens"});
        project("cut-fb");
        consentAndBudget("cut-fb");
        auto f = run(create("cut-fb", brief("01"), "plan", {"--provider", "mock:" + script, "--fallback", "offline"}));
        EXPECT(f.code == 0 && f.result()["fallback"]["used"].asBool() &&
                   f.result()["fallback"]["reason"].asString() == "the plan request failed (studio.provider.reply_cut)",
               "cut + fallback: offline plan announced with the cut: " + describe(f) + " " + f.result()["fallback"].dump());
        EXPECT(f.result()["plan"]["source"].asString() == "offline_fallback" && f.result()["calls"].asInt() == 1, "cut + fallback: one call, offline plan");
        EXPECT(f.result()["received"]["sha256"].asString() == mg::sha256Hex(whole), "cut + fallback: the cut reply is still named");
        EXPECT(!f.env["warnings"].asArray().empty(), "cut + fallback: the fallback is a warning");
    }
    // AC-1: a normal reply's stop reason is named per turn. [planted: replies left empty]
    {
        const std::string script = mockScript("end-turn", {whole}, "", {"end_turn"});
        project("end-turn");
        consentAndBudget("end-turn");
        auto m = run(create("end-turn", brief("01"), "plan", {"--provider", "mock:" + script}));
        const Json& rs = m.result()["plan"]["replies"];
        EXPECT(m.code == 0 && m.result()["plan"]["source"].asString() == "model" && rs.isArray() && rs.asArray().size() == 1 &&
                   item(rs, 0)["stop_reason"].asString() == "end_turn" && item(rs, 0)["turn"].asInt() == 0 && !item(rs, 0)["fence_removed"].asBool(),
               "end_turn: plan.replies names the reply: " + describe(m) + " " + rs.dump());
    }
    // Edge cases: an empty cut reply (0 bytes), a cut reply that is not JSON (the cut is named first), missing and unknown
    // stop reasons (named none and unknown, handled as today).
    {
        project("cut-empty");
        consentAndBudget("cut-empty");
        auto e = run(create("cut-empty", brief("01"), "plan", {"--provider", "mock:" + mockScript("cut-empty", {""}, "", {"max_tokens"})}));
        EXPECT(e.code == 10 && e.errCode() == "studio.provider.reply_cut" && e.result()["received"]["bytes"].asInt() == 0, "empty cut: " + describe(e));
        project("cut-prose");
        consentAndBudget("cut-prose");
        auto n = run(create("cut-prose", brief("01"), "plan", {"--provider", "mock:" + mockScript("cut-prose", {"Here is the plan: MGL 1"}, "", {"max_tokens"})}));
        EXPECT(n.code == 10 && n.errCode() == "studio.provider.reply_cut", "cut non-JSON reply is cut, not malformed: " + describe(n));
        for (const auto& [raw, name] : std::vector<std::pair<std::string, std::string>>{{"", "none"}, {"zzz", "unknown"}}) {
            project("stop-" + name);
            consentAndBudget("stop-" + name);
            auto k = run(create("stop-" + name, brief("01"), "plan", {"--provider", "mock:" + mockScript("stop-" + name, {whole}, "", {raw})}));
            EXPECT(k.code == 0 && item(k.result()["plan"]["replies"], 0)["stop_reason"].asString() == name, name + " stop reason named: " + describe(k));
        }
    }
    // A cut repair reply ends the request like a cut first reply; both turns are named.
    {
        project("cut-repair");
        consentAndBudget("cut-repair");
        auto r = run(create("cut-repair", brief("01"), "plan",
                            {"--provider", "mock:" + mockScript("cut-repair", {broken.dump(), whole}, "", {"end_turn", "max_tokens"})}));
        const Json& rs = r.result()["replies"];
        EXPECT(r.code == 10 && r.errCode() == "studio.provider.reply_cut" && r.result()["calls"].asInt() == 2, "cut repair reply: " + describe(r));
        EXPECT(rs.isArray() && rs.asArray().size() == 2 && item(rs, 0)["stop_reason"].asString() == "end_turn" && item(rs, 1)["stop_reason"].asString() == "max_tokens" &&
                   item(rs, 1)["turn"].asInt() == 1 && r.result()["received"]["turn"].asInt() == 1,
               "cut repair reply: both turns named, received turn 1: " + rs.dump());
    }
    // AC-4: one code fence around a correct plan is taken off and named. [planted: no fence step -> malformed_reply]
    // [planted: a fence taken off around prose -> exit 0]
    {
        const std::string fenced = "```json\n" + whole + "\n```\n";
        project("fenced");
        consentAndBudget("fenced");
        auto m = run(create("fenced", brief("01"), "plan", {"--provider", "mock:" + mockScript("fenced", {fenced}, "", {"end_turn"})}));
        EXPECT(m.code == 0 && m.result()["plan"]["source"].asString() == "model" && item(m.result()["plan"]["replies"], 0)["fence_removed"].asBool(),
               "one fence: read and named: " + describe(m));
        project("bare");
        consentAndBudget("bare");
        auto b = run(create("bare", brief("01"), "plan", {"--provider", "mock:" + mockScript("bare", {whole}, "")}));
        EXPECT(b.code == 0 && !b.result()["plan"]["text_sha256"].asString().empty() &&
                   b.result()["plan"]["text_sha256"].asString() == m.result()["plan"]["text_sha256"].asString(),
               "one fence: the same plan as the bare reply");
        for (const auto& [name, text] : std::vector<std::pair<std::string, std::string>>{
                 {"prose", "Here is your plan:\n" + fenced}, {"two", fenced + "```json\n{}\n```\n"}}) {
            project("fence-" + name);
            consentAndBudget("fence-" + name);
            auto x = run(create("fence-" + name, brief("01"), "plan", {"--provider", "mock:" + mockScript("fence-" + name, {text}, "")}));
            EXPECT(x.code == 10 && x.errCode() == "studio.provider.malformed_reply", name + " around a fence is refused as today: " + describe(x));
        }
        const std::string badFenced = "```\n" + broken.dump() + "\n```";
        project("fence-broken");
        consentAndBudget("fence-broken");
        auto k = run(create("fence-broken", brief("01"), "plan", {"--provider", "mock:" + mockScript("fence-broken", {badFenced, badFenced}, "")}));
        EXPECT(k.errCode() == "studio.song.plan" && k.result()["calls"].asInt() == 2, "broken plan in one fence: its own error and the repair turn: " + describe(k));
    }
    // AC-2/AC-3 provider send: a cut reply is refused and kept; the run file stays content-free.
    // [planted: the stop reason ignored -> exit 0, sent true]
    {
        project("send");
        consentAndBudget("send");
        const std::string answer = R"({"answer":"ok"})";
        const std::string runFile = mg::pathToUtf8(g_work / "send-cut.run.json");
        auto c = run({"provider", "send", "--project", "send", "--prompt", "hi", "--provider", "mock:" + mockScript("send-cut", {answer}, "", {"max_tokens"}),
                      "--out", runFile, "--overwrite"});
        EXPECT(c.code == 10 && c.errCode() == "studio.provider.reply_cut", "send cut: exit 10 reply_cut: " + describe(c));
        EXPECT(c.result()["received"]["text"].asString() == answer && c.result()["stop_reason"].asString() == "max_tokens" && c.result()["cut"].asBool(),
               "send cut: stop reason named and text kept: " + c.result().dump());
        // The run file carries the request's payload categories (MG-1281) but never the reply: neither its text nor a
        // received or reply field.
        const std::string runText = slurp(mg::pathFromUtf8(runFile));
        auto m = Json::parse(runText);
        EXPECT(m.ok() && m.value()["outcome"].asString() == "cut" && m.value()["stop_reason"].asString() == "max_tokens" && m.value()["cut"].asBool() &&
                   m.value()["received_sha256"].asString() == mg::sha256Hex(answer) && !hasKey(m.value(), "received") && !hasKey(m.value(), "reply") &&
                   runText.find("answer") == std::string::npos && m.value()["provider_calls"].asInt() == 1,
               "send cut: the run file names the cut without the text");
        const std::string okFile = mg::pathToUtf8(g_work / "send-ok.run.json");
        auto o = run({"provider", "send", "--project", "send", "--prompt", "hi", "--provider", "mock:" + mockScript("send-ok", {answer}, "", {"end_turn"}),
                      "--out", okFile, "--overwrite"});
        auto om = Json::parse(slurp(mg::pathFromUtf8(okFile)));
        EXPECT(o.code == 0 && o.result()["sent"].asBool() && o.result()["stop_reason"].asString() == "end_turn" && om.ok() &&
                   om.value()["stop_reason"].asString() == "end_turn",
               "send normal: stop reason named in result and run file: " + describe(o));
    }
}

// MG-1978: a mock plan reply of 1:00 for a brief of 3:00 carries length_fit with the contract text; a fitting reply none.
std::string lengthPlan(int bars) {
    return "MGL 1\nCOMPOSITION \"Length study\"\nKEY C_MAJOR\nTEMPO 120\nMETER 4/4\nSECTION A " + std::to_string(bars) +
           " BARS { TYPE VERSE }\nHARMONY main { C | F | G | C }\nTRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER C2..C3 }\n"
           "TRACK LEAD { ENGINE contour_arch; ROLE LEAD; REGISTER C4..C6 }\n";
}

void lengthFitCase() {
    const std::string briefFile =
        writeFile("brief-180.json", "{\"schema\": \"mg.composer.brief/1\", \"prompt\": \"A song for bass and lead.\", \"tempo\": 120, "
                                    "\"meter\": {\"numerator\": 4, \"denominator\": 4}, \"duration_seconds\": 180}");
    for (const int bars : {30, 90}) {
        Json reply = Json::object();
        reply["mgl"] = lengthPlan(bars);
        const std::string script = mockScript("length-" + std::to_string(bars), {reply.dump()}, "");
        const std::string name = "length-" + std::to_string(bars);
        project(name);
        consentAndBudget(name);
        auto r = run(create(name, briefFile, "plan", {"--provider", "mock:" + script}));
        EXPECT(r.code == 0 && r.result()["plan"]["source"].asString() == "model", "length " + std::to_string(bars) + " bars: " + describe(r));
        if (bars == 30)
            EXPECT(r.result()["plan"]["length_fit"].asString() == "The plan lasts 1:00; your brief asked for 3:00 (allowed 2:42 to 3:18).",
                   "length: a 1:00 plan for a 3:00 brief carries length_fit: " + r.result()["plan"]["length_fit"].asString());
        else
            EXPECT(!r.result()["plan"].contains("length_fit"), "length: a fitting plan carries no length_fit");
    }
}

// MG-1980: a mock attempt whose first reply is rejected lists the rejected turn (codes, hash, availability; never the text).
void rejectedTurnCase() {
    Json bad = Json::object();
    bad["mgl"] = "MGL 1\nSECTION\n";
    Json good = Json::object();
    good["mgl"] = lengthPlan(8);
    const std::string script = mockScript("rejected-turn", {bad.dump(), good.dump()}, "");
    project("rejected-turn");
    consentAndBudget("rejected-turn");
    auto r = run(create("rejected-turn", brief("01"), "plan", {"--provider", "mock:" + script}));
    EXPECT(r.code == 0 && r.result()["plan"]["source"].asString() == "model" && r.result()["calls"].asInt() == 2, "rejected turn: " + describe(r));
    const Json& turns = r.result()["plan"]["rejected_turns"];
    EXPECT(turns.isArray() && turns.size() == 1, "rejected turn: one rejected turn listed");
    if (turns.isArray() && turns.size() == 1) {
        EXPECT(turns.asArray().at(0)["turn"].asInt() == 1 && turns.asArray().at(0)["codes"].size() >= 1 &&
                   turns.asArray().at(0)["text"].asString() == "present" && turns.asArray().at(0)["text_sha256"].asString().size() == 64,
               "rejected turn: turn 1, its codes, its hash, present");
    }
    EXPECT(r.out.find("\"MGL 1\\nSECTION\\n\"") == std::string::npos,
           "rejected turn: the rejected text is never printed");
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_studio_song_flow_check, int argc, char** argv) {
    if (argc < 4) {
        std::printf("usage: r6_studio_song_flow_check <flow|fallback|cut> <repo root> <work dir>\n");
        return 2;
    }
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    const std::string mode = argv[1];
    g_root = mg::pathFromUtf8(argv[2]);
    g_work = mg::pathFromUtf8(argv[3]) / mode;
    std::error_code ec;
    fs::remove_all(g_work, ec);
    fs::create_directories(g_work, ec);
    if (mode == "flow") {
        flowMode();
        lengthFitCase();  // MG-1978
        rejectedTurnCase();  // MG-1980
    } else if (mode == "fallback") {
        fallbackMode();
    } else if (mode == "cut") {
        cutMode();
    } else {
        std::printf("unknown mode %s\n", mode.c_str());
        return 2;
    }
    if (g_failures) {
        std::printf("r6_studio_song_flow_check: FAIL %d check(s)\n", g_failures);
        return 1;
    }
    std::printf("r6_studio_song_flow_check: OK\n");
    return 0;
}
