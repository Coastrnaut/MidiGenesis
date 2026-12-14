// MG-670 (R6-009) mcp.r6_plan_replay: the read-only MCP tool plan.replay through the real McpServer (tools/call) equals
// the core replay (mgl::replayPlan: SMF sha256 and per-track hashes) for the plan item 004 songs main-01..03 at seed 20261203;
// an expected sha256 that differs gives not_reproduced, the right one reproduced; invalid source gives ok false with
// diagnostics; the tool is registered read-only with capability mgl.read. Units of the core comparison: compareTracks
// (differs, missing, extra) and buildMatch (same, different with a planted compiler, unknown). Qt-free (mg_mcp, mg_core);
// reads the song files only. Usage: r6_plan_replay_check <songs dir>.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/build_provenance.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mgl/replay.h"

using namespace mg;

namespace {

int failures = 0;
#define CHECK(cond)                                                                       \
    do {                                                                                  \
        if (!(cond)) {                                                                    \
            std::printf("r6_plan_replay_check: FAIL %s (line %d)\n", #cond, __LINE__);    \
            ++failures;                                                                   \
        }                                                                                 \
    } while (0)

int nextId = 1;
Json call(mcp::McpServer& s, const char* tool, Json arguments) {
    Json meta = Json::object();
    meta[mcp::kMetaProtocolVersion] = Json(mcp::kModernRevision);
    meta[mcp::kMetaClientCapabilities] = Json::object();
    Json params = Json::object();
    params["name"] = Json(tool);
    params["arguments"] = std::move(arguments);
    params["_meta"] = meta;
    Json msg = Json::object();
    msg["jsonrpc"] = Json("2.0");
    msg["id"] = Json(nextId++);
    msg["method"] = Json("tools/call");
    msg["params"] = std::move(params);
    auto r = s.handle(msg);
    return r ? *r : Json();
}

const Json& sc(const Json& r) { return r["result"]["structuredContent"]; }

mgl::ReplayTrack track(std::size_t i, const char* name, const char* sha) {
    mgl::ReplayTrack t;
    t.index = i;
    t.name = name;
    t.sha256 = sha;
    return t;
}

void units() {
    // compareTracks
    const std::vector<mgl::ReplayTrack> a = {track(0, "conductor", "aa"), track(1, "bass", "bb"), track(2, "lead", "cc")};
    std::vector<mgl::ReplayTrack> b = {track(0, "conductor", "aa"), track(1, "bass", "b2")};
    auto m = mgl::compareTracks(a, b);
    CHECK(m.size() == 2);
    if (m.size() == 2) {
        CHECK(m[0].index == 1 && m[0].kind == "differs" && m[0].name == "bass" && m[0].recorded == "bb" && m[0].replayed == "b2");
        CHECK(m[1].index == 2 && m[1].kind == "missing" && m[1].name == "lead" && m[1].replayed.empty());
    }
    m = mgl::compareTracks(b, a);
    CHECK(m.size() == 2 && m.back().kind == "extra" && m.back().recorded.empty());
    CHECK(mgl::compareTracks(a, a).empty());
    // buildMatch
    const BuildProvenance& now = thisBuild();
    CHECK(mgl::buildMatch(now.compiler, now.fpMode, now.buildType, now.engineVersion, now) ==
          (now.compiler == "unknown" || now.fpMode == "unknown" || now.buildType == "unknown" ? "unknown" : "same"));
    CHECK(mgl::buildMatch("PlantedCC 1.0", "precise", "Release", now.engineVersion, now) == "different");
    CHECK(mgl::buildMatch("unknown", "precise", "Release", now.engineVersion, now) == "unknown");
    CHECK(mgl::buildMatch("", "precise", "Release", now.engineVersion, now) == "unknown");
    // A record made before VOICING was heard is never called the same build (MG-1518).
    CHECK(mgl::buildMatch(now.compiler, now.fpMode, now.buildType, now.engineVersion, now, true) != "same");
    // smfTrackHashes refuses what is not an SMF
    CHECK(mgl::smfTrackHashes({'n', 'o', 't', ' ', 'a', 'n', ' ', 'S', 'M', 'F', '!', '!', '!', '!'}).empty());
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_plan_replay_check, int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    if (argc < 2) {
        std::printf("r6_plan_replay_check: usage: r6_plan_replay_check <songs dir>\n");
        return 2;
    }
    const std::string dir = argv[1];
    units();

    mcp::McpServer server(mcp::builtinRegistry());
    const mcp::ToolRegistry reg = mcp::builtinRegistry();
    const mcp::ToolSpec* spec = reg.find("plan.replay");
    CHECK(spec != nullptr);
    if (spec) {
        CHECK(spec->sideEffect == mcp::SideEffect::ReadOnly);
        CHECK(spec->capabilities == std::vector<std::string>{"mgl.read"});
    }

    for (const char* name : {"main-01", "main-02", "main-03"}) {
        auto text = readText(dir + "/" + name + ".mgl");
        CHECK(text.ok());
        if (!text.ok()) continue;
        const mgl::Replay core = mgl::replayPlan(text.value(), 20261203);
        CHECK(core.ok() && core.tracks.size() >= 2);
        Json args = Json::object();
        args["source"] = Json(text.value());
        args["seed"] = Json(static_cast<std::int64_t>(20261203));
        const Json r = call(server, "plan.replay", args);
        const Json& s = sc(r);
        CHECK(s["ok"].asBool(false));
        CHECK(s["smf_sha256"].asString() == core.smfSha256);
        CHECK(s["plan_sha256"].asString() == core.planSha256);
        CHECK(s["outcome"].asString() == "not_compared");
        CHECK(s["tracks"].size() == core.tracks.size());
        for (std::size_t i = 0; i < core.tracks.size() && i < s["tracks"].size(); ++i)
            CHECK(s["tracks"].asArray()[i]["sha256"].asString() == core.tracks[i].sha256);
        // the same plan and seed twice: identical bytes
        CHECK(mgl::replayPlan(text.value(), 20261203).smf == core.smf);
        // expectations
        args["expect_sha256"] = Json(core.smfSha256);
        CHECK(sc(call(server, "plan.replay", args))["outcome"].asString() == "reproduced");
        const mgl::Replay other = mgl::replayPlan(text.value(), 7);
        CHECK(other.ok() && other.smfSha256 != core.smfSha256);
        args["expect_sha256"] = Json(other.smfSha256);
        CHECK(sc(call(server, "plan.replay", args))["outcome"].asString() == "not_reproduced");
        // a planted mismatch per track: every listed track really differs
        const auto mm = mgl::compareTracks(core.tracks, other.tracks);
        CHECK(!mm.empty());
        for (const auto& x : mm) CHECK(x.recorded != x.replayed);
        std::printf("r6_plan_replay_check: %s seed 20261203 smf %s tracks %zu; seed 7 differs in %zu track(s)\n", name,
                    core.smfSha256.c_str(), core.tracks.size(), mm.size());
    }

    // invalid source
    Json bad = Json::object();
    bad["source"] = Json(std::string("SONG \"x\" {{{ not mgl"));
    const Json r = call(server, "plan.replay", bad);
    CHECK(!sc(r)["ok"].asBool(true));
    CHECK(sc(r)["diagnostics"].size() > 0);
    CHECK(sc(r)["smf_sha256"].asString().empty());

    if (failures) {
        std::printf("r6_plan_replay_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_plan_replay_check: OK\n");
    return 0;
}
