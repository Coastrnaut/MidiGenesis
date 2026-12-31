// MG-669 (R6-008) mcp.r6_screen: Qt-free check of the read-only MCP tool score.screen (links mg_mcp, and through it
// only mg_core). On a project opened from tests/fixtures/r6_screen/song.mgl: a reference holding the project's own
// lead notes is a hit with overlap 1; the same notes +5 semitones are a hit per the transposition rule; the report names
// the detector and version, the threshold with its status and the source label and provenance; a caller threshold is
// caller_set; provenance `scraped`, an empty references list, a duplicate label and unknown fields are refused; the
// revision is unchanged; score.screen is listed read-only and the tool count equals the committed interop catalog.
// Usage: r6_mcp_screen_check <source dir>.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include "../support/mcp_workspace_fixture.h"
#include "midigenesis/mcp/tool_registry.h"

#define CHECK(x)                                                                         \
    do {                                                                                 \
        if (!(x)) {                                                                      \
            std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); \
            return 1;                                                                    \
        }                                                                                \
    } while (0)

namespace {
using namespace mg;
namespace fs = std::filesystem;

std::string readFile(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

Json reference(const std::string& label, const std::string& provenance, const Json& notes, int shift) {
    Json arr = Json::array();
    for (const auto& n : notes.asArray()) {
        Json x = Json::object();
        x["pitch"] = Json(n["pitch"].asInt() + shift);
        x["start"] = n["start"];
        x["duration"] = n["duration"];
        arr.push(std::move(x));
    }
    return mgtest::args({{"label", Json(label)}, {"provenance", Json(provenance)}, {"notes", arr}});
}

int run(const fs::path& src) {
    // Tool count against the committed interop catalog; score.screen listed and read-only.
    {
        std::ifstream cat(src / "tests/fixtures/mcp/interop/tools.catalog.txt");
        std::size_t lines = 0;
        bool listed = false;
        for (std::string l; std::getline(cat, l);) {
            if (!l.empty()) ++lines;
            listed = listed || l.rfind("score.screen ", 0) == 0;
        }
        // builtinRegistry() returns the registry by value: keep it alive while `spec` points into it (a pointer taken
        // from the temporary dangled and made this check crash intermittently).
        const mcp::ToolRegistry registry = mcp::builtinRegistry();
        CHECK(listed && lines == registry.size());
        const auto* spec = registry.find("score.screen");
        CHECK(spec && spec->sideEffect == mcp::SideEffect::ReadOnly);
    }

    const std::string song = readFile(src / "tests/fixtures/r6_screen/song.mgl");
    CHECK(!song.empty());
    mgtest::McpWorkspaceFixture f({{"song.mgl", song}});
    const auto o = f.open("song.mgl");
    const Json target = mgtest::args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}});
    Json na = target;
    na["track"] = Json("LEAD");
    na["limit"] = Json(500);
    auto notes = f.call("score.notes", na);
    CHECK(!notes.isError && notes.structured["items"].size() == 12);
    const Json& items = notes.structured["items"];

    // Own notes: hit, overlap 1, always-present fields.
    Json a = target;
    a["references"] = Json(JsonArray{reference("self", "original", items, 0)});
    auto r = f.call("score.screen", a);
    CHECK(!r.isError);
    const Json& s = r.structured["screen"];
    std::printf("self: outcome=%s max_overlap=%g\n", s["outcome"].asString().c_str(), s["max_overlap"].asDouble());
    CHECK(s["schema"].asString() == "midigenesis.originality_screen/1" && s["outcome"].asString() == "hit" && s["max_overlap"].asDouble() == 1.0);
    CHECK(s["detector"]["name"].asString() == "near_literal_ngram" && s["detector"]["version"].asString() == "mg-085/1");
    CHECK(s["threshold"]["value"].asDouble() == 0.35 && s["threshold"]["status"].asString() == "uncalibrated");
    CHECK(s["sources"].asArray()[0]["label"].asString() == "self" && s["sources"].asArray()[0]["provenance"].asString() == "original");
    CHECK(s["statement"].asString().find("not a judgement of overlap risk or merit") != std::string::npos);
    CHECK(r.structured["revision"].asString() == o.revision);

    // MG-3807: the version of each reference and the error rates of the detector stand beside the hits.
    CHECK(s["error_rates"]["detector"]["version"].asString() == "mg-085/1");
    CHECK(s["error_rates"]["false_hits"]["of"].asInt() == 100 && s["error_rates"]["misses"]["of"].asInt() == 160);
    for (const auto& reference : s["sources"].asArray()) CHECK(reference["version"].asString().starts_with("sha256:"));

    // Transposed +5: hit per the transposition rule; caller threshold reported as caller_set.
    Json t = target;
    t["references"] = Json(JsonArray{reference("up a fourth", "approved:fixture", items, 5)});
    t["threshold"] = Json(0.9);
    auto rt = f.call("score.screen", t);
    CHECK(!rt.isError);
    CHECK(rt.structured["screen"]["outcome"].asString() == "hit" && rt.structured["screen"]["max_overlap"].asDouble() == 1.0);
    CHECK(rt.structured["screen"]["threshold"]["status"].asString() == "caller_set" && rt.structured["screen"]["threshold"]["value"].asDouble() == 0.9);
    CHECK(rt.structured["screen"]["matches"].asArray()[0]["source"].asString() == "up a fourth");
    CHECK(rt.structured["screen"]["detector"]["transposition"].asString() == "invariant");

    // Refusals: unapproved provenance, no references, duplicate labels, unknown fields, threshold 0.
    Json bad = target;
    bad["references"] = Json(JsonArray{reference("web", "scraped", items, 0)});
    auto rb = f.call("score.screen", bad);
    CHECK(rb.isError && rb.text.find("screen.provenance") != std::string::npos);
    Json none = target;
    none["references"] = Json::array();
    CHECK(f.call("score.screen", none).isError);
    CHECK(f.call("score.screen", target).isError);
    Json dup = target;
    dup["references"] = Json(JsonArray{reference("a", "original", items, 0), reference("a", "original", items, 0)});
    CHECK(f.call("score.screen", dup).isError);
    Json extra = a;
    extra["path"] = Json("C:/x.mid");
    CHECK(f.call("score.screen", extra).isError);
    Json zero = a;
    zero["threshold"] = Json(0.0);
    CHECK(f.call("score.screen", zero).isError);

    // MG-2634 T017: the scope, the intervals and the comparison of the detectors, asked for one by one; the default report has none.
    CHECK(!s.contains("scope") && !s.contains("restricted_to") && !s.contains("detector_comparison") &&
          !s["error_rates"]["false_hits"].contains("interval") && s["error_rates"].dump().find("wilson") == std::string::npos);
    auto with = [&](const char* key, Json value) {
        Json more = a;
        more[key] = std::move(value);
        return f.call("score.screen", more);
    };
    const auto lead = with("tracks", Json(JsonArray{Json("LEAD")}));
    CHECK(!lead.isError && lead.structured["screen"]["outcome"].asString() == "hit" &&
          lead.structured["screen"]["restricted_to"]["tracks"].asArray().at(0).asString() == "LEAD");
    const auto noTrack = with("tracks", Json(JsonArray{Json("nope")}));
    CHECK(noTrack.isError && noTrack.text.find("screen.unknown_track") != std::string::npos);
    const auto bars = with("bars", Json("1-1"));
    CHECK(!bars.isError && bars.structured["screen"]["scope"]["bars"].dump() == "[1,1]");
    const auto wrongOrder = with("bars", Json("4-1"));
    CHECK(wrongOrder.isError && wrongOrder.text.find("mcp.screen.bars") != std::string::npos);
    const auto outside = with("bars", Json("900-901"));
    CHECK(outside.isError && outside.text.find("screen.scope") != std::string::npos);
    const auto compared = with("compare_detectors", Json(true));
    CHECK(!compared.isError && compared.structured["screen"]["detector_comparison"]["entries"].size() == 1);
    const auto rates = with("uncertainty", Json(true));
    CHECK(!rates.isError && rates.structured["screen"]["error_rates"].dump() != s["error_rates"].dump() &&
          rates.structured["screen"]["matches"].dump() == s["matches"].dump());

    // Read only: the project revision is unchanged.
    auto summary = f.call("score.summary", target);
    CHECK(!summary.isError && summary.structured["revision"].asString() == o.revision);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_mcp_screen_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: r6_mcp_screen_check <source dir>\n");
        return 2;
    }
    if (int rc = run(fs::path(argv[1]))) return rc;
    std::printf("r6_mcp_screen_check: OK\n");
    return 0;
}
