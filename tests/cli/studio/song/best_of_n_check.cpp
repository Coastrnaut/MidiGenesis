// MG-1406: cli.studio_song.best_of_n_plan. `studio song create --attempts N` makes the reviewed plan at seeds
// seed..seed+N-1, scores each with the composite `studio analyze --composite` would report, keeps the best (exact ties:
// lowest seed), commits only that one, lists every attempt (failed ones with a reason) and keeps the list in the flow
// record (status and resume report it again). The selection rule is checked with planted attempts: the best is not the
// last, an exact tie goes to the lowest seed, a failed attempt is never kept and stays in the list, all failed keeps none.
// FR-006 through the command: a plan whose parts are all silenced (written by a mock model) fails at every seed.
// In-memory songs; Qt-free, offline. Usage: studio_song_best_of_n_check <work dir>. Prints "studio_song_best_of_n_check: OK".
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/orchestration/workbench.h"
#include "midigenesis/workspace/consent_store.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "studio_core.h"
#include "studio_song_attempts.h"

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

fs::path g_work;
std::map<std::string, std::shared_ptr<MemoryWorkspaceStore>> g_stores;

std::string writeFile(const std::string& name, const std::string& text) {
    const fs::path p = g_work / name;
    std::ofstream out(p, std::ios::binary);
    out << text;
    return mg::pathToUtf8(p);
}

std::shared_ptr<MemoryWorkspaceStore> buildFresh() {
    auto store = std::make_shared<MemoryWorkspaceStore>();
    auto ms = std::make_shared<std::int64_t>(1764892800000);
    auto state = std::make_shared<std::uint64_t>(0x1406);
    IdGenerator ids([ms] { return *ms += 7; },
                    [state](std::uint8_t* out, std::size_t n) {
                        for (std::size_t i = 0; i < n; ++i) {
                            *state = *state * 6364136223846793005ull + 1442695040888963407ull;
                            out[i] = static_cast<std::uint8_t>(*state >> 56);
                        }
                        return true;
                    });
    WorkspaceService::Clock clock = [ms] { return UtcTime{*ms += 11}; };
    auto svc = WorkspaceService::create(*store, "Best of N", ids, clock);
    if (!svc.ok()) return {};
    return store;
}

st::Host testHost() {
    st::Host h;
    h.program = "studio_song_best_of_n_check";
    h.openProject = [](const std::string& dir, bool, bool dryRun) -> mg::Result<st::ProjectAccess> {
        auto k = g_stores.find(dir);
        if (k == g_stores.end()) return mg::Error{"ws.cli.not_found", "no such test project"};
        st::ProjectAccess a;
        a.store = dryRun ? buildFresh() : k->second;
        return a;
    };
    return h;
}

struct RunOut {
    int code = -1;
    Json env;
    const Json& result() const { return env["result"]; }
    std::string errCode() const { return env["error"]["code"].asString(); }
    std::string errMessage() const { return env["error"]["message"].asString(); }
    std::string describe() const { return "exit " + std::to_string(code) + " " + errCode() + " " + errMessage(); }
};

RunOut run(std::vector<std::string> args) {
    args.insert(args.begin(), "studio");
    args.push_back("--json");
    std::ostringstream out, err;
    std::istringstream in;
    RunOut r;
    r.code = st::run(args, testHost(), out, err, in);
    auto j = Json::parse(out.str());
    if (j.ok()) r.env = j.value();
    return r;
}

std::string briefFile() {
    Json b = Json::object();
    b["schema"] = "mg.composer.brief/1";
    b["prompt"] = "A lively sketch for keys, bass and drums in D minor.";
    b["tempo"] = 112;
    return writeFile("brief-best-of-n.json", b.dump());
}

constexpr std::uint64_t kSeed = 20261219;

std::vector<std::string> create(const std::string& name, std::vector<std::string> extra) {
    std::vector<std::string> a = {"song", "create", "--project", name, "--brief", briefFile(), "--seed", std::to_string(kSeed), "--clock", "2026-12-19T00:00:00Z"};
    for (auto& e : extra) a.push_back(e);
    return a;
}

std::size_t songBranches(const std::string& name) {
    auto svc = WorkspaceService::open(*g_stores[name]);
    std::size_t n = 0;
    if (!svc.ok()) return n;
    auto bs = svc->branches();
    if (bs.ok())
        for (const auto& b : bs.value()) n += b.name.rfind("song-", 0) == 0;
    return n;
}

using NoteKey = std::tuple<int, long long, long long, int>;
std::vector<NoteKey> notesOf(const mg::Composition& c) {
    std::vector<NoteKey> v;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) v.emplace_back(n.pitch, static_cast<long long>(n.start), static_cast<long long>(n.duration), n.velocity);
    std::sort(v.begin(), v.end());
    return v;
}

st::Attempt scored(std::uint64_t seed, double score) {
    st::Attempt a;
    a.seed = seed;
    a.score = score;
    a.coverage = 1.0;
    return a;
}
st::Attempt failed(std::uint64_t seed, const char* why) {
    st::Attempt a;
    a.seed = seed;
    a.failed = true;
    a.reason = why;
    return a;
}

void plantedRule() {
    // the best is the first, not the last
    EXPECT(st::bestAttempt({scored(1, 0.9), scored(2, 0.4), scored(3, 0.5)}) == 0, "planted: best first, not last");
    // exact tie: lowest seed, whatever the order in the list
    EXPECT(st::bestAttempt({scored(7, 0.6), scored(5, 0.8), scored(4, 0.8)}) == 2, "planted: tie goes to the lowest seed");
    // a failed attempt with a high stored score is never kept
    st::Attempt f = failed(1, "compile refused: x");
    f.score = 0.99;
    EXPECT(st::bestAttempt({f, scored(2, 0.3)}) == 1, "planted: a failed attempt is never kept");
    EXPECT(st::bestAttempt({failed(1, "no notes"), failed(2, "no scorable metric")}) == -1, "planted: all failed keeps none");
    EXPECT(st::bestAttempt({}) == -1, "planted: empty list");
    // the report keeps failed attempts, in seed order, with reasons; exactly one kept
    const std::vector<st::Attempt> mixed = {scored(3, 0.2), failed(1, "no notes"), scored(2, 0.7)};
    const Json j = st::attemptsJson(mixed, st::bestAttempt(mixed), "pop", "");
    EXPECT(j["requested"].asInt() == 3 && j["kept_seed"].asInt() == 2, "planted report: requested and kept seed " + j.dump());
    const auto& l = j["list"].asArray();
    EXPECT(l.size() == 3 && l[0]["seed"].asInt() == 1 && l[0]["outcome"].asString() == "failed" && l[0]["reason"].asString() == "no notes",
           "planted report: the failed attempt is listed with its reason " + j.dump());
    EXPECT(l.size() == 3 && l[1]["outcome"].asString() == "kept" && l[2]["outcome"].asString() == "scored", "planted report: outcomes " + j.dump());
    EXPECT(!j.contains("profile_note"), "planted report: no note without an announcement");
}

}  // namespace

MG_TEST_MAIN_ARGS(studio_song_best_of_n_check, int argc, char** argv) {
    if (argc != 2) {
        std::fprintf(stderr, "usage: studio_song_best_of_n_check WORK_DIR\n");
        return 2;
    }
    g_work = argv[1];
    fs::remove_all(g_work);
    fs::create_directories(g_work);
    // The mock consent below never lands in the person's own file, also when this check is started without ctest.
    const std::string consentFile = mg::pathToUtf8(g_work / "consent-store.json");
#ifdef _WIN32
    _putenv_s(kConsentStoreEnv, consentFile.c_str());
#else
    setenv(kConsentStoreEnv, consentFile.c_str(), 1);
#endif
    plantedRule();

    // US1: four attempts on an offline plan.
    const fs::path outDir = g_work / "out";
    fs::create_directories(outDir);
    g_stores["best"] = buildFresh();
    auto r = run(create("best", {"--attempts", "4", "--until", "generate", "--out", mg::pathToUtf8(outDir / "song.mid"), "--plan-out",
                                 mg::pathToUtf8(outDir / "song.mgl")}));
    EXPECT(r.code == 0, "best-of-4 run: " + r.describe());
    const Json att = r.result()["attempts"];
    EXPECT(att.isObject() && att["requested"].asInt() == 4, "attempts block: " + att.dump());
    std::ifstream in(outDir / "song.mgl", std::ios::binary);
    std::ostringstream text;
    text << in.rdbuf();
    // Independent recomputation of every attempt (same compile path and score as studio analyze --composite).
    std::vector<double> want;
    std::vector<bool> wantFailed;
    for (std::uint64_t i = 0; i < 4; ++i) {
        auto loaded = mg::orch::wb::loadPlan(text.str(), kSeed + i);
        if (!loaded.ok()) {
            want.push_back(-1);
            wantFailed.push_back(true);
            continue;
        }
        const auto choice = mg::analysis::chooseCompositeProfile(*loaded.composition, std::nullopt);
        auto profile = mg::analysis::weightProfileFor(choice.profile);
        const double s = profile.ok() ? mg::analysis::compositeScore(mg::analysis::computeMetrics(*loaded.composition), profile.value()).score : -1;
        want.push_back(s);
        wantFailed.push_back(!profile.ok());
    }
    int wantKept = -1;
    for (int i = 0; i < 4; ++i)
        if (!wantFailed[static_cast<std::size_t>(i)] && (wantKept < 0 || want[static_cast<std::size_t>(i)] > want[static_cast<std::size_t>(wantKept)])) wantKept = i;
    if (att.isObject() && att["list"].isArray() && att["list"].asArray().size() == 4) {
        int keptCount = 0;
        for (int i = 0; i < 4; ++i) {
            const Json& e = att["list"].asArray()[static_cast<std::size_t>(i)];
            EXPECT(e["seed"].asInt() == static_cast<std::int64_t>(kSeed) + i, "attempt seed order " + e.dump());
            keptCount += e["outcome"].asString() == "kept";
            if (e["outcome"].asString() == "failed") EXPECT(!e["reason"].asString().empty(), "failed attempt has a reason " + e.dump());
            else EXPECT(e["score"].asDouble() == want[static_cast<std::size_t>(i)], "attempt score recomputes " + e.dump());
        }
        EXPECT(keptCount == 1, "exactly one attempt kept");
        EXPECT(wantKept >= 0 && att["kept_seed"].asInt() == static_cast<std::int64_t>(kSeed) + wantKept,
               "kept seed is the best composite, lowest seed on ties: " + att.dump());
    } else {
        EXPECT(false, "attempts.list has 4 entries: " + att.dump());
    }
    EXPECT(!att["profile"].asString().empty(), "the profile is named");
    // SC-003: the saved song is the kept attempt made alone at its seed.
    if (wantKept >= 0) {
        auto alone = mg::orch::wb::loadPlan(text.str(), kSeed + static_cast<std::uint64_t>(wantKept));
        auto bytes = mg::midi::readFileBytes(mg::pathToUtf8(outDir / "song.mid"));
        mg::midi::ImportReport rep;
        auto smf = bytes.ok() ? mg::midi::readSmf(bytes.value()) : mg::Result<mg::midi::SmfFile>(mg::Error{"x", "x"});
        auto fromMid = smf.ok() ? mg::midi::smfToComposition(smf.value(), rep) : mg::Result<mg::Composition>(mg::Error{"x", "x"});
        EXPECT(alone.ok() && fromMid.ok() && notesOf(*alone.composition) == notesOf(fromMid.value()), "the saved song is the kept attempt");
    }

    // US2: status and resume report the same block from the flow record.
    auto status = run({"song", "status", "--project", "best", "--brief", briefFile()});
    EXPECT(status.code == 0 && status.result()["attempts"] == att, "song status reports the attempts: " + status.describe());
    auto resumed = run(create("best", {"--resume", "--until", "approve", "--approve"}));
    EXPECT(resumed.code == 0 && resumed.result()["attempts"] == att, "resume reports the same attempts: " + resumed.describe());

    // FR-006: every attempt fails. DENSITY 0 is valid MGL and leaves both parts without a note, at any seed.
    g_stores["silent"] = buildFresh();
    EXPECT(run({"consent", "record", "--project", "silent", "--scope", "mock", "--i-agree"}).code == 0, "consent for the mock model");
    EXPECT(run({"budget", "set", "--project", "silent", "--session", "studio", "--max-requests", "4"}).code == 0, "budget for the mock model");
    Json planReply = Json::object(), reply = Json::object(), replies = Json::object(), script = Json::object();
    planReply["mgl"] = "MGL 1\nCOMPOSITION \"Silence\"\nKEY D_MINOR\nTEMPO 112\nMETER 4/4\nSECTION A 8 BARS { TYPE VERSE; ENERGY 0.4 }\n"
                       "SECTION B 8 BARS { TYPE CHORUS; ENERGY 0.7 }\nHARMONY main { Dm | Bb | F | C }\n"
                       "TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2; DENSITY 0 }\nTRACK KEYS { ENGINE comp_block; ROLE PIANO; DENSITY 0 }\n";
    reply["text"] = planReply.dump();
    replies["format"] = "mg.authored_replies";
    replies["version"] = 1;
    replies["replies"] = Json::array();
    replies["replies"].push(reply);
    script["format"] = "mg.mock_script";
    script["version"] = 1;
    script["name"] = "silent";
    script["replies"] = replies;
    const std::string mock = "mock:" + writeFile("silent.mock.json", script.dump());
    auto none = run(create("silent", {"--provider", mock, "--attempts", "3", "--until", "generate"}));
    // MG-5330: exit 5, as for a refused plan; 1 would call it a fault of the program.
    EXPECT(none.code == 5 && none.errCode() == "studio.song.attempts_failed", "all attempts failed: " + none.describe());
    EXPECT(none.describe().find("every one of the 3 attempts failed (see attempts.list); nothing was generated") != std::string::npos,
           "the message is unchanged: " + none.describe());
    const Json& listed = none.result()["attempts"]["list"];
    EXPECT(listed.isArray() && listed.asArray().size() == 3, "every failed attempt is listed: " + none.result().dump());
    if (listed.isArray())
        for (const auto& e : listed.asArray())
            EXPECT(e["outcome"].asString() == "failed" && e["reason"].asString() == "no notes", "a failed attempt gives its reason " + e.dump());
    {
        auto svc = WorkspaceService::open(*g_stores["silent"]);
        const std::string draft = none.result()["draft"].asString();
        auto head = svc.ok() ? svc->snapshot(draft) : mg::Result<Snapshot>(mg::Error{"x", "x"});
        EXPECT(!draft.empty() && head.ok() && head->envelope.score.tracks.empty(), "nothing is saved on the draft '" + draft + "'");
    }

    // A single attempt (or none) is unchanged: no attempts block.
    g_stores["one"] = buildFresh();
    auto one = run(create("one", {"--attempts", "1", "--until", "generate"}));
    EXPECT(one.code == 0 && !one.result()["attempts"].isObject(), "--attempts 1 has no block: " + one.describe());

    // Refusals before anything is saved.
    struct Refusal { std::string label; std::vector<std::string> extra; };
    const std::vector<Refusal> refusals = {
        {"zero attempts", {"--attempts", "0", "--until", "generate"}},
        {"nine attempts", {"--attempts", "9", "--until", "generate"}},
        {"attempts before generate", {"--attempts", "3", "--until", "review"}},
    };
    int k = 0;
    for (const auto& f : refusals) {
        const std::string name = "refuse" + std::to_string(k++);
        g_stores[name] = buildFresh();
        auto x = run(create(name, f.extra));
        EXPECT(x.code == 2 && x.errCode() == "studio.usage.attempts", f.label + ": " + x.describe());
        EXPECT(songBranches(name) == 0, f.label + ": nothing saved");
    }

    if (g_failures == 0) std::printf("studio_song_best_of_n_check: OK\n");
    return g_failures == 0 ? 0 : 1;
}
