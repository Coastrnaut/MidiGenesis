// MG-2239 AC-1 backlog.cap_0598.ac01_minimal_conflict_set: an impossible constrained-melody request names the smallest
// group of the musician's constraints that cannot hold together (QuickXplain over an exact feasibility check).
// Spec: specs/2239-mg-2239-mgl-plan-and-diagnostics-musician-persist-continued-2-of-2-8.
//   1. three planted clashes give exactly the expected set;
//   2. each set is a conflict (alone it is impossible) and minimal (without any one member it is possible), checked with
//      this file's own loosening of the request;
//   3. a feasible request is reported feasible; the beam search and the exact check agree on the planted requests;
//   4. a planted reporter that names every constraint fails the comparison (the ledger's fail text);
//   5. the MCP melody.constrained refusal keeps search.infeasible and names the set; a feasible request still answers.
// Qt-free, offline.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/random.h"
#include "midigenesis/generators/generators.h"
#include "midigenesis/mcp/music_tools.h"
#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/server.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::gen;
using Names = std::vector<std::string>;

Context ctxDminor(int bars = 8) {  // D minor, i VI III VII per bar (Dm Bb F C)
    Context c;
    c.timeMap.setTempo(0, 120);
    c.key = {2, "minor"};
    const char* prog[] = {"i", "VI", "III", "VII"};
    for (int b = 0; b < bars; ++b) {
        auto ch = theory::romanToChord(prog[b % 4], c.key).value();
        ChordEvent e;
        e.start = c.timeMap.barToTick(b);
        e.duration = c.timeMap.ticksPerBar(b);
        e.roman = prog[b % 4];
        e.symbol = ch.symbol(true);
        e.root = ch.root;
        e.pitchClasses = ch.pitchClasses();
        c.chords.push_back(e);
    }
    return c;
}

// This file's own loosening (the spec's loosest forms), independent of the library's.
bool feasibleKeeping(SearchConstraints c, const Names& kept, const Context& ctx) {
    auto has = [&kept](const char* n) { return std::find(kept.begin(), kept.end(), n) != kept.end(); };
    if (!has("range")) { c.low = 21; c.high = 108; }
    if (!has("max_leap")) c.maxLeap = 127;
    if (!has("chord_tones_on_strong_beats")) c.chordTonesOnStrongBeats = false;
    if (has("end_pitch_class")) return melodyFeasible(c, ctx);
    for (int p = 0; p < 12; ++p) {
        c.endPitchClass = p;
        if (melodyFeasible(c, ctx)) return true;
    }
    return false;
}

struct Clash {
    const char* what;
    SearchConstraints c;
    Names expected;
};

std::vector<Clash> clashes() {
    std::vector<Clash> out;
    SearchConstraints a;  // E..F only, but the line must end on the tonic D
    a.bars = 2; a.low = 64; a.high = 65; a.maxLeap = 7;
    out.push_back({"range vs tonic ending", a, {"range", "end_pitch_class"}});
    SearchConstraints b;  // one repeated pitch, but Dm Bb F C share no chord tone on their downbeats
    b.bars = 4; b.low = 50; b.high = 80; b.maxLeap = 0;
    out.push_back({"no leap vs strong-beat chord tones", b, {"max_leap", "chord_tones_on_strong_beats"}});
    SearchConstraints d;  // only E, ending on E, but E is no tone of Dm on the downbeat
    d.bars = 2; d.low = 64; d.high = 64; d.endPitchClass = 4; d.maxLeap = 7;
    out.push_back({"one-pitch range vs strong-beat chord tones", d, {"range", "chord_tones_on_strong_beats"}});
    return out;
}

using Reporter = std::function<MelodyConflict(const SearchConstraints&, const Context&)>;

int checkReporter(const Reporter& report, const Context& ctx) {
    for (const Clash& k : clashes()) {
        RandomStream rng(1);
        const auto beam = constrainedMelody(k.c, ctx, rng);
        CHECK(!beam.ok() && beam.error().code == "search.infeasible");
        CHECK(!melodyFeasible(k.c, ctx));
        const MelodyConflict m = report(k.c, ctx);
        if (m.kind != MelodyConflict::Kind::Conflict || m.names != k.expected) {
            std::fprintf(stderr, "%s: reported", k.what);
            for (const auto& n : m.names) std::fprintf(stderr, " %s", n.c_str());
            std::fprintf(stderr, "\n");
            return 1;
        }
        CHECK(m.names.size() < 4);
        CHECK(!feasibleKeeping(k.c, m.names, ctx));  // a conflict
        for (std::size_t i = 0; i < m.names.size(); ++i) {  // minimal
            Names less = m.names;
            less.erase(less.begin() + static_cast<std::ptrdiff_t>(i));
            CHECK(feasibleKeeping(k.c, less, ctx));
        }
        std::printf("%s: minimal conflict set:", k.what);
        for (const auto& n : m.names) std::printf(" %s", n.c_str());
        std::printf("\n");
    }
    return 0;
}

int checkFeasible(const Context& ctx) {
    SearchConstraints ok;
    ok.bars = 2;
    CHECK(melodyFeasible(ok, ctx));
    CHECK(minimalMelodyConflict(ok, ctx).kind == MelodyConflict::Kind::Feasible);
    RandomStream rng(3);
    CHECK(constrainedMelody(ok, ctx, rng).ok());
    // Background only: with no position to fill (zero bars), even the loosest request has no melody, so no constraint
    // set is to blame.
    SearchConstraints none;
    none.bars = 0;
    CHECK(!melodyFeasible(none, ctx));
    CHECK(minimalMelodyConflict(none, ctx).kind == MelodyConflict::Kind::BackgroundOnly);
    CHECK(minimalMelodyConflict(none, ctx).names.empty());
    return 0;
}

// FR-006: a failure of the beam search alone names no set. A narrow beam (width 1) can dead-end where a melody exists;
// the first such request on a fixed grid (deterministic: fixed seeds) must be reported Feasible.
int checkBeamOnly(const Context& ctx) {
    for (int leap = 1; leap <= 3; ++leap)
        for (int low = 55; low <= 70; ++low)
            for (int width = 3; width <= 9; ++width)
                for (int end = 0; end < 12; ++end)
                    for (int seed = 1; seed <= 3; ++seed) {
                        SearchConstraints c;
                        c.bars = 2; c.notesPerBeat = 2; c.low = low; c.high = low + width; c.maxLeap = leap; c.endPitchClass = end;
                        c.beamWidth = 1;
                        RandomStream rng(static_cast<std::uint64_t>(seed));
                        if (constrainedMelody(c, ctx, rng).ok() || !melodyFeasible(c, ctx)) continue;
                        const MelodyConflict m = minimalMelodyConflict(c, ctx);
                        CHECK(m.kind == MelodyConflict::Kind::Feasible && m.names.empty());
                        std::printf("beam-only failure (leap %d, range %d..%d, end pc %d, seed %d): reported feasible\n", leap, low,
                                    low + width, end, seed);
                        return 0;
                    }
    std::fprintf(stderr, "no beam-only failure found on the grid\n");
    return 1;
}

int checkPlanted(const Context& ctx) {
    const Reporter everything = [](const SearchConstraints&, const Context&) {
        MelodyConflict m;
        m.kind = MelodyConflict::Kind::Conflict;
        m.names = {"range", "max_leap", "end_pitch_class", "chord_tones_on_strong_beats"};
        return m;
    };
    std::fprintf(stderr, "planted every-constraint reporter (expected to be caught):\n");
    CHECK(checkReporter(everything, ctx) != 0);
    return 0;
}

Json call(mcp::McpServer& s, int id, Json arguments) {
    Json meta = Json::object();
    meta[mcp::kMetaProtocolVersion] = Json(mcp::kModernRevision);
    meta[mcp::kMetaClientCapabilities] = Json::object();
    Json params = Json::object();
    params["name"] = Json("melody.constrained");
    params["arguments"] = std::move(arguments);
    params["_meta"] = meta;
    Json msg = Json::object();
    msg["jsonrpc"] = Json("2.0");
    msg["id"] = Json(id);
    msg["method"] = Json("tools/call");
    msg["params"] = std::move(params);
    return *s.handle(msg);
}

Json request(int low, int high) {
    Json meter = Json::object();
    meter["numerator"] = Json(4);
    meter["denominator"] = Json(4);
    Json key = Json::object();
    key["tonic"] = Json("D");
    key["scale"] = Json("minor");
    Json a = Json::object();
    a["meter"] = meter;
    a["key"] = key;
    a["start_bar"] = Json(1);
    a["bars"] = Json(2);
    a["low"] = Json(low);
    a["high"] = Json(high);
    a["seed"] = Json(1);
    a["max_leap"] = Json(7);
    a["chords"] = Json(JsonArray{Json("Dm"), Json("Bb")});
    return a;
}

int checkMcp() {
    mcp::ToolRegistry r;
    mcp::registerMelodyTools(r);
    mcp::McpServer server(std::move(r), mcp::ServerOptions{});
    const Json refused = call(server, 1, request(64, 65));
    const std::string text = refused.contains("error") ? refused["error"]["message"].asString()
                                                       : refused["result"]["content"].asArray()[0]["text"].asString();
    std::printf("mcp refusal: %s\n", text.c_str());
    CHECK(refused.contains("error") || refused["result"]["isError"].asBool(false));
    CHECK(text.find("search.infeasible: ") != std::string::npos);
    CHECK(text.find("; minimal conflict set: range, end_pitch_class") != std::string::npos);
    const Json fine = call(server, 2, request(60, 84));
    CHECK(!fine.contains("error") && !fine["result"]["isError"].asBool(false));
    CHECK(fine["result"]["structuredContent"]["notes"].asArray().size() == 8);
    return 0;
}
}  // namespace

MG_TEST_MAIN(melody_conflict_check) {
    const Context ctx = ctxDminor();
    if (checkReporter(minimalMelodyConflict, ctx) || checkFeasible(ctx) || checkBeamOnly(ctx) || checkPlanted(ctx) || checkMcp()) {
        std::printf("melody_conflict_check: FAILED\n");
        return 1;
    }
    std::printf("melody_conflict_check: OK\n");
    return 0;
}
