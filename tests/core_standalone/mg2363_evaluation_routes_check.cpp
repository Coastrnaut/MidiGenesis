// MG-2363 (extends MG-192): Qt-free checks of the evaluation routes over the real McpServer.
//  ac01  evaluate.diagnose `exempt`: one region (bars or one section) leaves out the flagged slices wholly inside it,
//        counts them in `exempted`, keeps overlapping slices and flagged_total, applies max_flagged afterwards, refuses
//        malformed regions with mcp.evaluate.exempt, and leaves the default output byte-identical.
//  ac02  one independent check per route (evaluate.gate, metrics, diagnose, compare, uncertainty, adherence) on a sparse
//        song: no unknown entry carries a number, and no result claims musical quality. Each route prints its own line.
// Symbolic measurements only; no provider, no listening, no quality judgement.
#include "mg_test_main.h"
#include "mg_temp_dir.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <optional>
#include <random>
#include <regex>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/analysis/calibration.h"
#include "midigenesis/core/json.h"
#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/workspace.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
namespace mcp = mg::mcp;
namespace fs = std::filesystem;

// Eight bars in three sections; two generated parts so bar, part and phrase slices all exist.
const char* kSectioned = R"MGL(MGL 1
COMPOSITION "Exempt"
KEY C_MAJOR
TEMPO 120
METER 4/4
SECTION INTRO 2 BARS { TYPE INTRO; HARMONY h }
SECTION VERSE 4 BARS { TYPE VERSE; HARMONY h }
SECTION OUTRO 2 BARS { TYPE OUTRO; HARMONY h }
HARMONY h { C | F | G7 | Am }
TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER C2..C3 }
TRACK LEAD { ENGINE contour_arch; ROLE LEAD; REGISTER C4..C5 }
)MGL";

// One short melodic part, no chords: the twelve pitch classes once each, so the notes-only key cannot be estimated
// (flat distribution) and many metrics are unknown.
const char* kSparse = R"MGL(MGL 1
COMPOSITION "Sparse"
TEMPO 100
METER 4/4
SECTION A 3 BARS
TRACK MEL { ROLE lead; CHANNEL 1; PROGRAM 0 }
PATCH TRACK MEL BARS 1..3 {
  NOTE C4 AT BAR 1 BEAT 1 LENGTH 1/4 VELOCITY 80;
  NOTE C#4 AT BAR 1 BEAT 2 LENGTH 1/4 VELOCITY 80;
  NOTE D4 AT BAR 1 BEAT 3 LENGTH 1/4 VELOCITY 80;
  NOTE D#4 AT BAR 1 BEAT 4 LENGTH 1/4 VELOCITY 80;
  NOTE E4 AT BAR 2 BEAT 1 LENGTH 1/4 VELOCITY 80;
  NOTE F4 AT BAR 2 BEAT 2 LENGTH 1/4 VELOCITY 80;
  NOTE F#4 AT BAR 2 BEAT 3 LENGTH 1/4 VELOCITY 80;
  NOTE G4 AT BAR 2 BEAT 4 LENGTH 1/4 VELOCITY 80;
  NOTE G#4 AT BAR 3 BEAT 1 LENGTH 1/4 VELOCITY 80;
  NOTE A4 AT BAR 3 BEAT 2 LENGTH 1/4 VELOCITY 80;
  NOTE A#4 AT BAR 3 BEAT 3 LENGTH 1/4 VELOCITY 80;
  NOTE B4 AT BAR 3 BEAT 4 LENGTH 1/4 VELOCITY 80
}
)MGL";

const char* kStatement =
    "Metric values are estimates of measurable properties with stated confidence; they are not judgements of musical quality.";

struct Harness {
    fs::path root;
    std::unique_ptr<mcp::WorkspaceSessions> sessions;
    std::optional<mcp::McpServer> server;
    int id = 1;
    explicit Harness(const char* name, const char* text) {
        std::random_device rd;
        root = fs::temp_directory_path() / ("mg_mg2363_" + std::to_string(rd()));
        fs::create_directories(root);
        std::ofstream(root / name, std::ios::binary) << text;
        mcp::WorkspaceConfig cfg;
        cfg.roots = {root};
        sessions = mcp::WorkspaceSessions::create(cfg).take();
        mcp::ServerOptions o;
        o.toolBudget = std::chrono::minutes(5);
        o.workspace = sessions.get();
        (void)o.permissions.grantFromLaunch("candidate.write");
        server.emplace(mcp::builtinRegistry(), std::move(o));
    }
    ~Harness() {
        server.reset();
        sessions.reset();
        mgtest::cleanupTemp(root);
    }
    Json call(const char* tool, Json arguments) {
        Json meta = Json::object();
        meta[mcp::kMetaProtocolVersion] = Json(mcp::kModernRevision);
        meta[mcp::kMetaClientCapabilities] = Json::object();
        Json params = Json::object();
        params["name"] = Json(tool);
        params["arguments"] = std::move(arguments);
        params["_meta"] = meta;
        Json msg = Json::object();
        msg["jsonrpc"] = Json("2.0");
        msg["id"] = Json(id++);
        msg["method"] = Json("tools/call");
        msg["params"] = std::move(params);
        return *server->handle(msg);
    }
};

bool isError(const Json& r) { return r.contains("error") || r["result"]["isError"].asBool(false); }
std::string text(const Json& r) {
    if (r.contains("error")) return r["error"]["message"].asString();
    return r["result"]["content"].asArray()[0]["text"].asString();
}
const Json& sc(const Json& r) { return r["result"]["structuredContent"]; }
bool has(const std::string& s, const std::string& part) { return s.find(part) != std::string::npos; }

struct Opened {
    std::string session, project, revision;
};

std::optional<Opened> openOnly(Harness& h) {
    Opened o;
    auto s = h.call("workspace.open_session", Json::object());
    if (isError(s)) return std::nullopt;
    o.session = sc(s)["session_id"].asString();
    Json a = Json::object();
    a["session_id"] = Json(o.session);
    auto l = h.call("workspace.list_projects", a);
    if (isError(l) || sc(l)["projects"].asArray().size() != 1) return std::nullopt;
    o.project = sc(l)["projects"].asArray()[0]["project_id"].asString();
    a["project_id"] = Json(o.project);
    auto p = h.call("workspace.open_project", a);
    if (isError(p)) return std::nullopt;
    o.revision = sc(p)["revision"].asString();
    return o;
}

Json target(const Opened& o) {
    Json a = Json::object();
    a["session_id"] = Json(o.session);
    a["project_id"] = Json(o.project);
    return a;
}
Json with(Json a, const char* key, Json value) {
    a[key] = std::move(value);
    return a;
}

// ---------------- ac01 ----------------

Json bars(std::int64_t from, std::int64_t to) {
    Json x = Json::object();
    x["from_bar"] = Json(from);
    x["to_bar"] = Json(to);
    return x;
}
Json section(const char* label) {
    Json x = Json::object();
    x["section"] = Json(label);
    return x;
}
bool inside(const Json& f, std::int64_t from, std::int64_t to) { return f["start_bar"].asInt() >= from && f["end_bar"].asInt() <= to; }
bool overlaps(const Json& f, std::int64_t from, std::int64_t to) { return f["start_bar"].asInt() <= to && f["end_bar"].asInt() >= from; }

int ac01() {
    Harness h("exempt.mgl", kSectioned);
    const auto o = openOnly(h);
    CHECK(o);
    Json base = with(target(*o), "metric", Json("pitch.range_semitones"));
    base["threshold"] = Json(0.01);
    base["max_flagged"] = Json(50);
    const Json d0 = h.call("evaluate.diagnose", base);
    CHECK(!isError(d0));
    const Json d0b = h.call("evaluate.diagnose", base);
    CHECK(sc(d0).dump() == sc(d0b).dump());  // repeatable, so equality below is meaningful
    CHECK(!sc(d0).contains("exempted"));     // default output carries no exemption field
    const auto& all = sc(d0)["flagged"].asArray();
    const std::int64_t total = sc(d0)["flagged_total"].asInt();
    CHECK(static_cast<std::int64_t>(all.size()) == total);  // the whole list fits, so the expected lists are complete
    {  // MG-192's phrase slices of the sectioned song are still measured (regression check)
        Json k = base;
        k["kinds"] = Json(JsonArray{Json("phrase")});
        const Json ph = h.call("evaluate.diagnose", k);
        CHECK(!isError(ph) && sc(ph)["slices"].asInt() >= 1);
        for (const auto& f : sc(ph)["flagged"].asArray()) CHECK(f["kind"].asString() == "phrase");
    }

    // VERSE is bars 3..6: the same region by bars and by section.
    const std::int64_t F = 3, T = 6;
    std::vector<std::string> kept;
    std::int64_t in = 0, overlapKept = 0;
    for (const auto& f : all) {
        if (inside(f, F, T)) { ++in; continue; }
        if (overlaps(f, F, T)) ++overlapKept;
        kept.push_back(f.dump());
    }
    CHECK(in > 0);           // the region holds findings to exempt
    CHECK(overlapKept > 0);  // and an overlapping finding that must stay
    for (const auto& region : {bars(F, T), section("VERSE")}) {
        const Json e = h.call("evaluate.diagnose", with(base, "exempt", region));
        CHECK(!isError(e));
        const auto& fl = sc(e)["flagged"].asArray();
        CHECK(fl.size() == kept.size());
        for (std::size_t i = 0; i < fl.size(); ++i) CHECK(fl[i].dump() == kept[i]);
        CHECK(sc(e)["flagged_total"].asInt() == total);
        const Json& x = sc(e)["exempted"];
        CHECK(x["from_bar"].asInt() == F && x["to_bar"].asInt() == T && x["count"].asInt() == in);
        CHECK(x["section"].asString() == (region.contains("section") ? "VERSE" : ""));
        for (const char* k : {"revision", "metric", "global", "typical", "slices", "note", "assessment"}) CHECK(sc(e)[k].dump() == sc(d0)[k].dump());
    }
    // max_flagged applies after the exemption.
    {
        Json a = with(base, "exempt", bars(F, T));
        a["max_flagged"] = Json(1);
        const Json e = h.call("evaluate.diagnose", a);
        CHECK(!isError(e) && sc(e)["flagged"].asArray().size() == 1 && sc(e)["flagged"].asArray()[0].dump() == kept[0]);
        CHECK(sc(e)["exempted"]["count"].asInt() == in);
    }
    // An empty region: nothing exempted, the list unchanged, the count 0.
    {
        std::int64_t lastBar = 0;
        for (const auto& f : all) lastBar = std::max<std::int64_t>(lastBar, f["end_bar"].asInt());
        const Json e = h.call("evaluate.diagnose", with(base, "exempt", bars(lastBar + 10, lastBar + 20)));
        CHECK(!isError(e) && sc(e)["exempted"]["count"].asInt() == 0 && sc(e)["flagged"].dump() == sc(d0)["flagged"].dump());
    }
    // Refusals: no figures, the exempt code where the tool decides, the schema refusal for a bar below 1.
    Json both = bars(F, T);
    both["section"] = Json("VERSE");
    Json onlyFrom = Json::object();
    onlyFrom["from_bar"] = Json(F);
    int refused = 0;
    for (const auto& region : {both, Json::object(), onlyFrom, bars(T, F), section("BRIDGE")}) {
        const Json e = h.call("evaluate.diagnose", with(base, "exempt", region));
        CHECK(isError(e) && has(text(e), "mcp.evaluate.exempt") && !sc(e).contains("flagged"));
        ++refused;
    }
    {
        const Json e = h.call("evaluate.diagnose", with(base, "exempt", bars(0, 2)));
        CHECK(isError(e) && !sc(e).contains("flagged"));
        ++refused;
    }
    std::printf("ac01: %zu flagged, %lld inside bars %lld..%lld exempted, %lld overlapping kept, %d refusals\n", all.size(),
                static_cast<long long>(in), static_cast<long long>(F), static_cast<long long>(T), static_cast<long long>(overlapKept), refused);
    std::printf("mg2363_evaluation_routes_check ac01: OK\n");
    return 0;
}

// ---------------- ac02 ----------------

std::string qualityWord(const std::string& s) {
    static const std::regex re(R"(\b(good|better|best|pleasing|beautiful|excellent|high quality)\b)", std::regex::icase);
    std::smatch m;
    return std::regex_search(s, m, re) ? m.str() : std::string();
}

// The general rule: no object marked `unknown: true` carries `value`.
bool unknownHoldsValue(const Json& j) {
    if (j.isObject()) {
        if (j.contains("unknown") && j["unknown"].isBool() && j["unknown"].asBool() && j.contains("value")) return true;
        for (const auto& [k, v] : j.asObject())
            if (unknownHoldsValue(v)) return true;
    } else if (j.isArray()) {
        for (const auto& v : j.asArray())
            if (unknownHoldsValue(v)) return true;
    }
    return false;
}
bool anyKey(const Json& j, const std::string& key) {
    if (j.isObject()) {
        if (j.contains(key)) return true;
        for (const auto& [k, v] : j.asObject())
            if (anyKey(v, key)) return true;
    } else if (j.isArray()) {
        for (const auto& v : j.asArray())
            if (anyKey(v, key)) return true;
    }
    return false;
}

struct RouteResult {
    bool unknownOk = false, aestheticOk = false;
};

struct Ctx {
    Harness& h;
    Opened o;
    std::string candidate;
    std::set<std::string> unknownIds;  // metrics the library reports unknown on the sparse song
    std::string toolDescription(const char* tool) const {
        static const auto reg = mcp::builtinRegistry();
        const auto* t = reg.find(tool);
        return t ? t->title + " " + t->description : std::string();
    }
    bool aesthetic(const char* tool, const Json& r, bool measuring) const {
        if (!qualityWord(r.dump()).empty() || !qualityWord(toolDescription(tool)).empty()) return false;
        if (!measuring) return !sc(r).contains("assessment");  // the gate validates; it measures nothing
        const Json& a = sc(r)["assessment"];
        return a.isObject() && a["aesthetic_judgement"].isBool() && !a["aesthetic_judgement"].asBool() && a["statement"].asString() == kStatement;
    }
};

RouteResult routeGate(const Ctx& c) {
    const Json r = c.h.call("evaluate.gate", target(c.o));
    if (isError(r)) return {};
    return {!unknownHoldsValue(sc(r)) && !anyKey(sc(r), "value"), c.aesthetic("evaluate.gate", r, false)};
}

RouteResult routeMetrics(const Ctx& c) {
    Json a = target(c.o);
    a["limit"] = Json(200);
    const Json r = c.h.call("evaluate.metrics", a);
    if (isError(r)) return {};
    std::set<std::string> seen;
    bool ok = !unknownHoldsValue(sc(r));
    for (const auto& e : sc(r)["items"].asArray())
        if (c.unknownIds.count(e["id"].asString())) {
            seen.insert(e["id"].asString());
            ok = ok && e["unknown"].asBool() && !e.contains("value");
        }
    ok = ok && !seen.empty() && sc(r)["summary"]["unknown"].asInt() >= static_cast<std::int64_t>(seen.size());
    return {ok, c.aesthetic("evaluate.metrics", r, true)};
}

RouteResult routeDiagnose(const Ctx& c) {
    // Library-unknown metrics in id order, up to the first unknown global: an unknown global or slice never carries a value. The
    // localizer measures some metrics differently from the metric vector, so at least one global must itself be unknown.
    bool ok = true, aesthetic = true;
    int unknownGlobals = 0;
    for (const auto& id : c.unknownIds) {
        const Json r = c.h.call("evaluate.diagnose", with(target(c.o), "metric", Json(id)));
        if (isError(r)) continue;
        const Json& g = sc(r)["global"];
        ok = ok && !unknownHoldsValue(sc(r)) && g["unknown"].asBool() == !g.contains("value");
        if (g["unknown"].asBool()) ++unknownGlobals;
        aesthetic = aesthetic && c.aesthetic("evaluate.diagnose", r, true);
        if (unknownGlobals > 0) break;  // one real unknown is enough; the server's per-session call limits stay untouched
    }
    return {ok && unknownGlobals > 0, aesthetic};
}

RouteResult routeCompare(const Ctx& c) {
    const Json r = c.h.call("evaluate.compare", with(target(c.o), "candidate_b", Json(c.candidate)));
    if (isError(r)) return {};
    std::size_t seen = 0;
    bool ok = !unknownHoldsValue(sc(r));
    for (const auto& e : sc(r)["rows"].asArray())
        if (c.unknownIds.count(e["metric"].asString())) {
            ++seen;
            ok = ok && !e.contains("a") && !e.contains("delta");  // side a is unknown, so is the difference
        }
    return {ok && seen > 0, c.aesthetic("evaluate.compare", r, true)};
}

RouteResult routeUncertainty(const Ctx& c) {
    const Json r = c.h.call("evaluate.uncertainty", with(target(c.o), "perturbation", Json("transpose")));
    if (isError(r)) return {};
    bool ok = !unknownHoldsValue(sc(r)) && sc(r)["confidence"]["unknown"].asInt() == static_cast<std::int64_t>(c.unknownIds.size());
    std::size_t seen = 0;
    for (const auto& row : sc(r)["rows"].asArray())
        if (c.unknownIds.count(row["metric"].asString()) && row["classification"].asString() == "unknown") {
            ++seen;
            const auto& vals = row["values"].asArray();
            ok = ok && !vals.empty() && !vals[0].contains("value");  // step 0 is the song as it is
        }
    return {ok && seen > 0, c.aesthetic("evaluate.uncertainty", r, true)};
}

RouteResult routeAdherence(const Ctx& c) {
    Json brief = Json::object();
    brief["key"] = Json("C major");  // the notes-only key cannot be estimated on the flat sparse song
    const Json r = c.h.call("evaluate.adherence", with(target(c.o), "brief", brief));
    if (isError(r)) return {};
    const Json& asks = sc(r)["adherence"]["asks"];
    std::int64_t unmeasured = 0;
    bool ok = !unknownHoldsValue(sc(r)) && !anyKey(sc(r), "value");
    for (const auto& row : asks["items"].asArray())
        if (row["status"].asString() == "unmeasured") {
            ++unmeasured;
            ok = ok && !row.contains("satisfied");
        }
    ok = ok && unmeasured > 0 && asks["unmeasured"].asInt() == unmeasured && asks["met"].asInt() == 0 &&
         asks["met"].asInt() + asks["not_met"].asInt() + unmeasured == asks["total"].asInt();
    return {ok, c.aesthetic("evaluate.adherence", r, true)};
}

int ac02() {
    Harness h("sparse.mgl", kSparse);
    const auto o = openOnly(h);
    CHECK(o);
    auto* s = h.sessions->session(o->session);
    CHECK(s);
    Ctx c{h, *o, {}, {}};
    for (const auto& v : analysis::computeSymbolicMetrics(s->open.at(o->project).project.score))
        if (v.unknown) c.unknownIds.insert(v.id);
    CHECK(!c.unknownIds.empty());  // the checks below are not vacuous
    Json cand = target(*o);
    cand["transaction"] = Json(R"({"mgl_patch":1,"base_revision":")" + o->revision + R"(","ops":[{"op":"adjust_track","track":"MEL","transpose":2}]})");
    const Json made = h.call("candidate.create", cand);
    if (isError(made)) std::fprintf(stderr, "%s\n", text(made).c_str());
    CHECK(!isError(made));
    c.candidate = sc(made)["candidate_id"].asString();

    struct Route {
        const char* tool;
        std::function<RouteResult(const Ctx&)> run;
    };
    const std::vector<Route> routes = {{"evaluate.gate", routeGate},           {"evaluate.metrics", routeMetrics},
                                       {"evaluate.diagnose", routeDiagnose},   {"evaluate.compare", routeCompare},
                                       {"evaluate.uncertainty", routeUncertainty}, {"evaluate.adherence", routeAdherence}};
    bool all = true;
    for (const auto& r : routes) {
        const RouteResult x = r.run(c);
        std::printf("route %s: unknown-value %s, aesthetic %s\n", r.tool, x.unknownOk ? "ok" : "FAIL", x.aestheticOk ? "ok" : "FAIL");
        all = all && x.unknownOk && x.aestheticOk;
    }
    std::printf("ac02: %zu library-unknown metrics on the sparse song\n", c.unknownIds.size());
    CHECK(all);
    std::printf("mg2363_evaluation_routes_check ac02: OK\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg2363_evaluation_routes_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    if (which == "ac01") return ac01();
    if (which == "ac02") return ac02();
    std::fprintf(stderr, "usage: mg2363_evaluation_routes_check ac01|ac02\n");
    return 2;
}
