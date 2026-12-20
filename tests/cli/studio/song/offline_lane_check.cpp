// MG-1715: backlog.cap_0259.ac03_offline_lane_song. `studio song create --lane offline --out-dir DIR` runs the offline
// stages only (brief, offline plan, review, generate), lists the skipped provider stages with reasons and states no
// outbound connection, and writes DIR/song.mid and DIR/song.mgl; the MGL compiles at the seed to the notes of the MIDI
// file. The project has no consent and no budget, so a provider stage would be refused: the run proves none is
// attempted (calls 0, no provider, plan source offline_fallback). Refusals (bad lane value, a provider under the lane,
// --out-dir with --out or before generate) exit 2 before anything is saved. Planted failures: a stage list without
// reasons, a lane block without --lane, a refused run that saved a song.
// In-memory songs; Qt-free, offline. Usage: studio_song_offline_lane_check <work dir>. Prints "studio_song_offline_lane_check: OK".
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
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
    auto state = std::make_shared<std::uint64_t>(0x1715);
    IdGenerator ids([ms] { return *ms += 7; },
                    [state](std::uint8_t* out, std::size_t n) {
                        for (std::size_t i = 0; i < n; ++i) {
                            *state = *state * 6364136223846793005ull + 1442695040888963407ull;
                            out[i] = static_cast<std::uint8_t>(*state >> 56);
                        }
                        return true;
                    });
    WorkspaceService::Clock clock = [ms] { return UtcTime{*ms += 11}; };
    auto svc = WorkspaceService::create(*store, "Offline lane", ids, clock);
    if (!svc.ok()) return {};
    return store;
}

st::Host testHost() {
    st::Host h;
    h.program = "studio_song_offline_lane_check";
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
    b["prompt"] = "A bright offline sketch for keys and bass in C major.";
    b["tempo"] = 104;
    return writeFile("brief-offline.json", b.dump());
}

constexpr const char* kSeed = "20261219";

std::vector<std::string> create(const std::string& name, std::vector<std::string> extra) {
    std::vector<std::string> a = {"song", "create", "--project", name, "--brief", briefFile(), "--seed", kSeed, "--clock", "2026-12-19T00:00:00Z"};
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

using NoteKey = std::tuple<int, long long, long long, int>;  // pitch, start, duration, velocity
std::vector<NoteKey> notesOf(const mg::Composition& c) {
    std::vector<NoteKey> v;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) v.emplace_back(n.pitch, static_cast<long long>(n.start), static_cast<long long>(n.duration), n.velocity);
    std::sort(v.begin(), v.end());
    return v;
}

// The lane block's own rules (FR-003); returns "" when it holds.
std::string laneProblem(const Json& lane, const std::vector<std::string>& expectRun) {
    if (!lane.isObject()) return "no lane block";
    if (lane["name"].asString() != "offline") return "lane name";
    std::vector<std::string> run;
    if (lane["stages_run"].isArray())
        for (const auto& s : lane["stages_run"].asArray()) run.push_back(s.asString());
    if (run != expectRun) return "stages_run " + lane["stages_run"].dump();
    const std::vector<std::string> want = {"provider_plan_request", "provider_plan_repair", "role_proposals"};
    std::vector<std::string> got;
    if (lane["stages_skipped"].isArray())
        for (const auto& s : lane["stages_skipped"].asArray()) {
            if (!s["reason"].isString() || s["reason"].asString().empty()) return "a skipped stage without a reason";
            got.push_back(s["stage"].asString());
        }
    if (got != want) return "stages_skipped " + lane["stages_skipped"].dump();
    if (!lane["outbound_connections"].isNumber() || lane["outbound_connections"].asInt() != 0) return "outbound_connections";
    return "";
}

}  // namespace

MG_TEST_MAIN_ARGS(studio_song_offline_lane_check, int argc, char** argv) {
    if (argc != 2) {
        std::fprintf(stderr, "usage: studio_song_offline_lane_check WORK_DIR\n");
        return 2;
    }
    g_work = argv[1];
    fs::remove_all(g_work);
    fs::create_directories(g_work);
    const fs::path outDir = g_work / "out";
    fs::create_directories(outDir);
    const std::vector<std::string> toGenerate = {"brief", "plan", "review", "generate"};

    // US1: the offline lane on a project with no consent and no budget (a provider stage would be refused).
    g_stores["lane"] = buildFresh();
    auto r = run(create("lane", {"--lane", "offline", "--until", "generate", "--out-dir", mg::pathToUtf8(outDir)}));
    EXPECT(r.code == 0, "offline lane run: " + r.describe());
    const Json& res = r.result();
    EXPECT(laneProblem(res["lane"], toGenerate).empty(), "lane block: " + laneProblem(res["lane"], toGenerate));
    EXPECT(res["calls"].isNumber() && res["calls"].asInt() == 0, "no provider call");
    EXPECT(!res["provider"].isObject(), "no provider in the result");
    EXPECT(res["plan"]["source"].asString() == "offline_fallback", "plan made by the offline planner: " + res["plan"]["source"].dump());
    const fs::path mid = outDir / "song.mid", mglPath = outDir / "song.mgl";
    EXPECT(fs::is_regular_file(mid) && fs::is_regular_file(mglPath), "song.mid and song.mgl written");
    EXPECT(res["output"]["written"].asBool() && res["plan_output"]["written"].asBool(), "outputs reported written");
    {  // SC-002: song.mgl compiles at the seed to the notes of song.mid
        auto bytes = mg::midi::readFileBytes(mg::pathToUtf8(mid));
        EXPECT(bytes.ok(), "song.mid readable");
        if (bytes.ok()) {
            auto smf = mg::midi::readSmf(bytes.value());
            EXPECT(smf.ok(), "song.mid parses");
            mg::midi::ImportReport rep;
            auto fromMid = smf.ok() ? mg::midi::smfToComposition(smf.value(), rep) : mg::Result<mg::Composition>(mg::Error{"x", "x"});
            std::ifstream in(mglPath, std::ios::binary);
            std::ostringstream text;
            text << in.rdbuf();
            auto parsed = mg::mgl::parseText(text.str());
            EXPECT(parsed.document.has_value(), "song.mgl parses");
            if (fromMid.ok() && parsed.document) {
                mg::mgl::CompileOptions o;
                o.seed = std::stoull(kSeed);
                auto compiled = mg::mgl::compile(*parsed.document, o);
                EXPECT(compiled.composition.has_value(), "song.mgl compiles");
                if (compiled.composition) {
                    const auto a = notesOf(*compiled.composition), b = notesOf(fromMid.value());
                    EXPECT(!a.empty() && a == b, "song.mgl at the seed gives the notes of song.mid (" + std::to_string(a.size()) + " vs " +
                                                     std::to_string(b.size()) + ")");
                }
            }
        }
    }

    // Planted failures: the checker refuses a block without reasons, and a run without --lane has no block.
    {
        Json planted = res["lane"];
        Json skipped = Json::array();
        for (const auto& s : planted["stages_skipped"].asArray()) {
            Json e = Json::object();
            e["stage"] = s["stage"];
            skipped.push(e);
        }
        planted["stages_skipped"] = skipped;
        EXPECT(!laneProblem(planted, toGenerate).empty(), "planted: a stage list without reasons is caught");
        Json empty = res["lane"];
        empty["stages_skipped"] = Json::array();
        EXPECT(!laneProblem(empty, toGenerate).empty(), "planted: an empty skipped list is caught");
    }
    g_stores["plain"] = buildFresh();
    auto plain = run(create("plain", {"--until", "generate"}));
    EXPECT(plain.code == 0, "plain run: " + plain.describe());
    EXPECT(!plain.result()["lane"].isObject(), "no lane block without --lane");

    // US2: refusals exit 2 before anything is saved.
    struct Refusal { std::string label; std::vector<std::string> extra; std::string code; };
    const std::string script = writeFile("unused.mock.json", "{}");
    const std::vector<Refusal> refusals = {
        {"bad lane value", {"--lane", "cloud", "--until", "generate"}, "studio.usage.lane"},
        {"provider under the lane", {"--lane", "offline", "--provider", "mock:" + script, "--until", "generate"}, "studio.usage.lane"},
        {"out-dir with out", {"--out-dir", mg::pathToUtf8(outDir), "--out", mg::pathToUtf8(g_work / "x.mid"), "--until", "generate"}, "studio.usage.out_dir"},
        {"out-dir before generate", {"--lane", "offline", "--out-dir", mg::pathToUtf8(outDir), "--until", "review"}, "studio.usage.out_dir"},
    };
    int i = 0;
    for (const auto& f : refusals) {
        const std::string name = "refuse" + std::to_string(i++);
        g_stores[name] = buildFresh();
        auto x = run(create(name, f.extra));
        EXPECT(x.code == 2 && x.errCode() == f.code, f.label + ": " + x.describe());
        EXPECT(songBranches(name) == 0, f.label + ": nothing saved");
    }
    // --provider offline is the built-in planner and stays allowed under the lane.
    g_stores["named"] = buildFresh();
    auto named = run(create("named", {"--lane", "offline", "--provider", "offline", "--until", "plan"}));
    EXPECT(named.code == 0 && laneProblem(named.result()["lane"], {"brief", "plan"}).empty(), "--provider offline under the lane: " + named.describe());

    if (g_failures == 0) std::printf("studio_song_offline_lane_check: OK\n");
    return g_failures == 0 ? 0 : 1;
}
