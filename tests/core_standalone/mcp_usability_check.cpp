// Qt-free MCP usability check (MG-627): links mg_mcp/mg_core and runs in every preset including core-only.
// Drives the real McpServer (built-in tools) over a temporary session workspace root:
//  - contract checks, one per output change: section activity map (score.summary / score.sections), styles list
//    (metrics.styles, unknown-style message), consistent track ids (evaluate.diagnose track_name), per-track metric
//    scope (evaluate.metrics track/section/bars and its refusals), compact outputs (evaluate.metrics, evolve.search),
//    score labels (evolve.rank, evolve.search, evaluate.compare), the named failing gene (mcp.evolve.no_candidate,
//    rejected_gene, genome regions), roman numerals (score.harmony, romanNumeralOf with a key change) and degenerate
//    calibrated bands (band_degenerate, advisory fallback);
//  - the research EP-19 journey, run by a SCRIPTED primed agent (a fixed call sequence in this test, not a model):
//    a corpus song's LEAD reads below its calibrated pop_rock band for melody.stepwise_ratio; the script regenerates
//    the LEAD in the sections it plays in and the stored candidate reads within the band and passes the gate, in at
//    most 8 MCP calls with no failed call. Symbolic metric movement only; no listening and no quality judgement.
#include "mg_test_main.h"
#include "mg_temp_dir.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <optional>
#include <random>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/analysis/calibration.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mcp/harmony_view.h"
#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/workspace.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
namespace mcp = mg::mcp;
namespace fs = std::filesystem;

// LEAD is silent in INTRO; BASS plays in both sections. Chords carry no stored roman numerals.
const char* kFixture = R"MGL(MGL 1
COMPOSITION "Usability"
KEY C_MAJOR
TEMPO 120
METER 4/4
SECTION INTRO 2 BARS { TYPE INTRO; HARMONY h }
SECTION VERSE 4 BARS { TYPE VERSE; HARMONY h }
HARMONY h { C | F | G7 | Am }
TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER C2..C3 }
TRACK LEAD { ENGINE contour_arch; ROLE LEAD; REGISTER C4..C5; SECTIONS VERSE }
)MGL";

struct Harness {
    fs::path root;
    std::unique_ptr<mcp::WorkspaceSessions> sessions;
    std::optional<mcp::McpServer> server;
    int id = 1;
    int calls = 0, errors = 0;
    Harness() {
        std::random_device rd;
        root = fs::temp_directory_path() / ("mg_mcp_usability_" + std::to_string(rd()));
        fs::create_directories(root);
        mcp::WorkspaceConfig cfg;
        cfg.roots = {root};
        sessions = mcp::WorkspaceSessions::create(cfg).take();
        mcp::ServerOptions o;
        // The journey must repeat exactly; a search cut off by the 10 s tool deadline on a loaded machine does not.
        // The deadline itself is tested in tests/unit/test_mcp_fuzz.cpp.
        o.toolBudget = std::chrono::minutes(5);
        o.workspace = sessions.get();
        (void)o.permissions.grantFromLaunch("candidate.write");
        server.emplace(mcp::builtinRegistry(), std::move(o));
    }
    ~Harness() {
        server.reset();
        sessions.reset();
        mgtest::cleanupTemp(root);  // chore C11: read-only files and brief holds no longer leave the folder behind
    }
    void write(const std::string& name, const std::string& text) { std::ofstream(root / name, std::ios::binary) << text; }
    void copyCorpus(const std::string& name) {
        fs::copy_file(fs::path(MG_FIXTURE_DIR) / "mgl" / "corpus" / "songs" / name, root / name, fs::copy_options::overwrite_existing);
    }
    Json call(const char* tool, Json arguments) {
        ++calls;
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
        Json r = *server->handle(msg);
        if (r.contains("error") || r["result"]["isError"].asBool(false)) ++errors;
        return r;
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

// Opens the only project of the harness root (3 calls).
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

Json target(const Opened& o, const std::string& candidate = "") {
    Json a = Json::object();
    a["session_id"] = Json(o.session);
    a["project_id"] = Json(o.project);
    if (!candidate.empty()) a["candidate_id"] = Json(candidate);
    return a;
}

Json strings(std::initializer_list<const char*> v) {
    JsonArray a;
    for (const char* s : v) a.emplace_back(s);
    return Json(std::move(a));
}

std::vector<std::string> stringList(const Json& a) {
    std::vector<std::string> v;
    for (const auto& x : a.asArray()) v.push_back(x.asString());
    return v;
}

const Json* item(const Json& metrics, const std::string& id) {
    for (const auto& x : metrics["items"].asArray())
        if (x["id"].asString() == id) return &x;
    return nullptr;
}

Json objective(const char* metric, const char* sense, double low = 0.0, double high = 1.0) {
    Json o = Json::object();
    o["metric"] = Json(metric);
    o["sense"] = Json(sense);
    if (std::string(sense) == "target") {
        o["low"] = Json(low);
        o["high"] = Json(high);
    }
    return o;
}

Json gene(const char* track, const char* section, std::initializer_list<const char*> strategies) {
    Json g = Json::object();
    g["track"] = Json(track);
    g["section"] = Json(section);
    g["strategies"] = strings(strategies);
    return g;
}

Json searchArgs(const Opened& o, JsonArray genes, Json objectives, std::int64_t seed) {
    Json a = target(o);
    a["base_revision"] = Json(o.revision);
    a["genes"] = Json(std::move(genes));
    a["objectives"] = std::move(objectives);
    a["seed"] = Json(seed);
    a["population"] = Json(4);
    a["generations"] = Json(1);
    a["max_evaluations"] = Json(8);
    a["keep"] = Json(1);
    return a;
}

// ---------------- C-1, C-2: section activity map ----------------
int checkActivityMap() {
    Harness h;
    h.write("fixture.mgl", kFixture);
    auto o = openOnly(h);
    CHECK(o);
    auto s = h.call("score.summary", target(*o));
    CHECK(!isError(s));
    const auto& tracks = sc(s)["tracks"].asArray();
    CHECK(tracks.size() == 2);
    std::set<std::int64_t> ids;
    for (std::size_t i = 0; i < tracks.size(); ++i) {
        CHECK(tracks[i]["index"].asInt() == static_cast<std::int64_t>(i));
        CHECK(tracks[i]["id"].asInt() > 0);
        ids.insert(tracks[i]["id"].asInt());
    }
    CHECK(ids.size() == 2);
    CHECK(tracks[0]["name"].asString() == "BASS" && tracks[1]["name"].asString() == "LEAD");
    CHECK((stringList(tracks[0]["active_sections"]) == std::vector<std::string>{"INTRO", "VERSE"}));
    CHECK((stringList(tracks[1]["active_sections"]) == std::vector<std::string>{"VERSE"}));
    auto sec = h.call("score.sections", target(*o));
    CHECK(!isError(sec));
    const auto& items = sc(sec)["items"].asArray();
    CHECK(items.size() == 2);
    CHECK((stringList(items[0]["active_tracks"]) == std::vector<std::string>{"BASS"}));
    CHECK((stringList(items[1]["active_tracks"]) == std::vector<std::string>{"BASS", "LEAD"}));
    // the gate's stable track_id joins to score.summary id (MG-618 track_index joins to index)
    CHECK(h.errors == 0);
    std::printf("activity map: BASS %zu sections, LEAD [VERSE]; INTRO [BASS], VERSE [BASS, LEAD]\n", stringList(tracks[0]["active_sections"]).size());
    return 0;
}

// ---------------- C-4: styles list ----------------
int checkStyles() {
    Harness h;
    h.write("fixture.mgl", kFixture);
    auto st = h.call("metrics.styles", Json::object());
    CHECK(!isError(st));
    std::vector<std::string> names;
    int calibrated = 0;
    for (const auto& s : sc(st)["styles"].asArray()) {
        names.push_back(s["name"].asString());
        if (s["calibrated"].asBool()) {
            ++calibrated;
            CHECK(s["calibrated_metrics"].asInt() > 0);
        } else {
            CHECK(s["calibrated_metrics"].asInt() == 0 && s["degenerate_bands"].asInt() == 0);
        }
        CHECK(s["degenerate_bands"].asInt() == static_cast<std::int64_t>(s["degenerate_metric_ids"].asArray().size()));
    }
    CHECK(std::is_sorted(names.begin(), names.end()));
    CHECK(std::set<std::string>(names.begin(), names.end()).size() == names.size());
    std::set<std::string> expected;
    for (const auto& n : analysis::styleNames()) expected.insert(n);
    for (const char* n : {"common_practice", "pop_rock", "electronic"}) expected.insert(n);
    CHECK(std::set<std::string>(names.begin(), names.end()) == expected);
    CHECK(calibrated == 3);
    // MG-1888: the output names the calibration set (36 synthetic pieces + their fixed-rule variants), never human-referenced
    const auto pieces = static_cast<std::int64_t>(analysis::syntheticCalibrationSet().size());
    const auto variants = static_cast<std::int64_t>(analysis::richCalibrationSet().size()) - pieces;
    const auto namesSet = [&](const Json& cs) {
        return cs.isObject() && cs["version"].asString() == analysis::kRichCalibrationSetVersion && cs["pieces"].asInt() == pieces &&
               cs["variants"].asInt() == variants && !cs["human_referenced"].asBool() &&
               has(cs["description"].asString(), std::to_string(pieces) + " synthetic pieces + " + std::to_string(variants) + " fixed-rule variants") &&
               has(cs["description"].asString(), "not human-referenced") && has(cs["description"].asString(), "not the MG-661");
    };
    CHECK(pieces == 36 && variants == 180);
    CHECK(sc(st).contains("calibration_set") && namesSet(sc(st)["calibration_set"]));
    // every listed style is accepted by evaluate.metrics; an unknown one is refused and points to metrics.styles
    auto o = openOnly(h);
    CHECK(o);
    for (const auto& n : names) {
        Json a = target(*o);
        a["style"] = Json(n);
        a["ids"] = strings({"melody.stepwise_ratio"});
        auto m = h.call("evaluate.metrics", a);
        CHECK(!isError(m));
        CHECK(sc(m).contains("calibration_set") && namesSet(sc(m)["calibration_set"]));
    }
    Json bad = target(*o);
    bad["style"] = Json("pop");
    auto r = h.call("evaluate.metrics", bad);
    CHECK(isError(r) && has(text(r), "mcp.evaluate.unknown_style") && has(text(r), "metrics.styles"));
    std::printf("styles: %zu listed, %d calibrated\n", names.size(), calibrated);
    return 0;
}

// ---------------- C-6: consistent track ids in evaluate.diagnose ----------------
int checkDiagnoseTrack() {
    Harness h;
    h.write("fixture.mgl", kFixture);
    auto o = openOnly(h);
    CHECK(o);
    auto s = h.call("score.summary", target(*o));
    const auto& tracks = sc(s)["tracks"].asArray();
    Json a = target(*o);
    a["metric"] = Json("pitch.range_semitones");
    a["kinds"] = strings({"track", "bar"});
    a["threshold"] = Json(0.01);
    a["max_flagged"] = Json(50);
    auto d = h.call("evaluate.diagnose", a);
    CHECK(!isError(d));
    int trackSlices = 0, barSlices = 0;
    for (const auto& f : sc(d)["flagged"].asArray()) {
        if (f["kind"].asString() == "track") {
            ++trackSlices;
            const auto ti = static_cast<std::size_t>(f["track"].asInt());
            CHECK(ti < tracks.size());
            CHECK(f["track_name"].asString() == tracks[ti]["name"].asString());
        } else {
            ++barSlices;
            CHECK(f["track"].asInt() == -1 && f["track_name"].asString().empty());
        }
    }
    CHECK(trackSlices >= 1);
    std::printf("diagnose: %d track slices named, %d other slices\n", trackSlices, barSlices);
    return 0;
}

// ---------------- C-5: per-track metric scope ----------------
int checkScope() {
    Harness h;
    h.write("fixture.mgl", kFixture);
    auto o = openOnly(h);
    CHECK(o);
    // unscoped: whole song
    Json w = target(*o);
    w["ids"] = strings({"melody.stepwise_ratio"});
    auto whole = h.call("evaluate.metrics", w);
    CHECK(!isError(whole));
    CHECK(sc(whole)["scope"]["whole_song"].asBool(false));
    CHECK(sc(whole)["scope"]["track_index"].asInt() == -1);
    // the VERSE window in score bars, and the LEAD note count there, from the inspection tools
    auto sec = h.call("score.sections", target(*o));
    const auto& verse = sc(sec)["items"].asArray()[1];
    const std::int64_t from = verse["start_bar"].asInt(), to = from + verse["bars"].asInt() - 1;
    Json na = target(*o);
    na["track"] = Json("LEAD");
    na["from_bar"] = Json(from);
    na["to_bar"] = Json(to);
    na["limit"] = Json(500);
    const std::int64_t leadNotes = sc(h.call("score.notes", na))["total"].asInt();
    CHECK(leadNotes > 0);
    Json bn = na;
    bn["track"] = Json("BASS");
    const std::int64_t bassNotes = sc(h.call("score.notes", bn))["total"].asInt();
    // track + section
    Json a = target(*o);
    a["ids"] = strings({"melody.stepwise_ratio", "pitch.range_semitones"});
    a["track"] = Json("LEAD");
    a["section"] = Json("VERSE");
    auto bySection = h.call("evaluate.metrics", a);
    CHECK(!isError(bySection));
    const Json& scope = sc(bySection)["scope"];
    CHECK(!scope["whole_song"].asBool(true));
    CHECK(scope["track"].asString() == "LEAD" && scope["track_index"].asInt() == 1);
    CHECK(scope["section"].asString() == "VERSE");
    CHECK(scope["from_bar"].asInt() == from && scope["to_bar"].asInt() == to);
    CHECK(scope["notes"].asInt() == leadNotes);
    // the same window as bars gives the same values
    Json b = target(*o);
    b["ids"] = a["ids"];
    b["track"] = Json("LEAD");
    b["from_bar"] = Json(from);
    b["to_bar"] = Json(to);
    auto byBars = h.call("evaluate.metrics", b);
    CHECK(!isError(byBars));
    CHECK(sc(byBars)["scope"]["notes"].asInt() == leadNotes);
    for (const char* id : {"melody.stepwise_ratio", "pitch.range_semitones"})
        CHECK(item(sc(bySection), id) && item(sc(byBars), id) && (*item(sc(bySection), id))["value"].asDouble() == (*item(sc(byBars), id))["value"].asDouble());
    // a region without a track keeps every track's notes in the window
    Json r = target(*o);
    r["ids"] = strings({"pitch.range_semitones"});
    r["section"] = Json("VERSE");
    auto region = h.call("evaluate.metrics", r);
    CHECK(!isError(region) && sc(region)["scope"]["notes"].asInt() == leadNotes + bassNotes);
    // BASS scope differs from LEAD scope (the scope really filters)
    Json bs = b;
    bs["track"] = Json("BASS");
    auto bass = h.call("evaluate.metrics", bs);
    CHECK(!isError(bass));
    CHECK((*item(sc(bass), "pitch.range_semitones"))["value"].asDouble() != (*item(sc(byBars), "pitch.range_semitones"))["value"].asDouble());
    // empty scope: LEAD in INTRO -> note metrics unknown, never zero
    Json e = target(*o);
    e["ids"] = strings({"melody.stepwise_ratio"});
    e["track"] = Json("LEAD");
    e["section"] = Json("INTRO");
    auto empty = h.call("evaluate.metrics", e);
    CHECK(!isError(empty));
    CHECK(sc(empty)["scope"]["notes"].asInt() == 0);
    const Json* st = item(sc(empty), "melody.stepwise_ratio");
    CHECK(st && (*st)["unknown"].asBool(false) && !st->contains("value"));
    // refusals
    const int before = h.errors;
    Json ut = target(*o);
    ut["track"] = Json("NOPE");
    auto r1 = h.call("evaluate.metrics", ut);
    CHECK(isError(r1) && has(text(r1), "mcp.evaluate.unknown_track"));
    Json us = target(*o);
    us["section"] = Json("BRIDGE");
    auto r2 = h.call("evaluate.metrics", us);
    CHECK(isError(r2) && has(text(r2), "mcp.evaluate.unknown_section"));
    Json both = target(*o);
    both["section"] = Json("VERSE");
    both["from_bar"] = Json(1);
    both["to_bar"] = Json(2);
    auto r3 = h.call("evaluate.metrics", both);
    CHECK(isError(r3) && has(text(r3), "mcp.evaluate.scope"));
    Json rev = target(*o);
    rev["from_bar"] = Json(4);
    rev["to_bar"] = Json(2);
    auto r4 = h.call("evaluate.metrics", rev);
    CHECK(isError(r4) && has(text(r4), "mcp.evaluate.scope"));
    CHECK(h.errors == before + 4);
    std::printf("scope: LEAD in VERSE bars %lld-%lld, %lld notes; empty scope unknown; 4 refusals\n", static_cast<long long>(from),
                static_cast<long long>(to), static_cast<long long>(leadNotes));
    return 0;
}

// ---------------- C-7, C-8, C-9: score labels ----------------
int checkScoreLabels() {
    Harness h;
    h.write("fixture.mgl", kFixture);
    auto o = openOnly(h);
    CHECK(o);
    JsonArray objs;
    objs.push_back(objective("melody.stepwise_ratio", "target", 0.458, 0.783));
    objs.push_back(objective("pitch.range_semitones", "more"));
    Json metricsArgs = target(*o);
    metricsArgs["ids"] = strings({"melody.stepwise_ratio", "pitch.range_semitones"});
    const Json projectMetrics = sc(h.call("evaluate.metrics", metricsArgs));
    // evolve.rank
    Json ra = target(*o);
    ra["objectives"] = Json(objs);
    auto rank = h.call("evolve.rank", ra);
    CHECK(!isError(rank));
    for (const auto& v : sc(rank)["ranked"].asArray()[0]["values"].asArray()) {
        CHECK(v.contains("score") && v["score"].asDouble() == v["value"].asDouble());
        CHECK(v["score"].asDouble() >= 0.0 && v["score"].asDouble() <= 1.0);
        CHECK(v["metric_value"].asDouble() == (*item(projectMetrics, v["metric"].asString()))["value"].asDouble());
    }
    // evolve.search objectives
    JsonArray genes;
    genes.push_back(gene("LEAD", "VERSE", {"contour_arch", "antecedent_consequent"}));
    auto search = h.call("evolve.search", searchArgs(*o, genes, Json(objs), 11));
    CHECK(!isError(search));
    int labelled = 0;
    for (const auto& ind : sc(search)["individuals"].asArray()) {
        if (!ind.contains("objectives")) continue;
        for (const auto& v : ind["objectives"].asArray()) {
            CHECK(v["score"].asDouble() == v["value"].asDouble());
            CHECK(v.contains("metric_value"));
            ++labelled;
        }
    }
    CHECK(labelled > 0);
    const std::string cand = sc(search)["stored"].asArray()[0]["candidate_id"].asString();
    // evaluate.compare objectives
    Json ca = target(*o);
    ca["candidate_b"] = Json(cand);
    ca["objectives"] = Json(objs);
    auto cmp = h.call("evaluate.compare", ca);
    CHECK(!isError(cmp));
    const Json candMetrics = sc(h.call("evaluate.metrics", [&] { Json x = metricsArgs; x["candidate_id"] = Json(cand); return x; }()));
    for (const auto& v : sc(cmp)["objectives"].asArray()) {
        CHECK(v["a_score"].asDouble() == v["a"].asDouble() && v["b_score"].asDouble() == v["b"].asDouble());
        CHECK(v["a_value"].asDouble() == (*item(projectMetrics, v["metric"].asString()))["value"].asDouble());
        CHECK(v["b_value"].asDouble() == (*item(candMetrics, v["metric"].asString()))["value"].asDouble());
    }
    std::printf("score labels: rank, search (%d objective entries) and compare carry score and metric values\n", labelled);
    return 0;
}

// ---------------- C-9: named failing gene, genome regions ----------------
int checkSearchGene() {
    Harness h;
    h.write("fixture.mgl", kFixture);
    auto o = openOnly(h);
    CHECK(o);
    JsonArray objs;
    objs.push_back(objective("melody.stepwise_ratio", "more"));
    // LEAD does not play in INTRO: every evaluation is refused by the transaction engine at gene 0's regeneration
    JsonArray genes;
    genes.push_back(gene("LEAD", "INTRO", {"contour_arch"}));
    auto r = h.call("evolve.search", searchArgs(*o, genes, Json(objs), 3));
    CHECK(isError(r));
    const std::string msg = text(r);
    CHECK(has(msg, "mcp.evolve.no_candidate") && has(msg, "mgl.tx.inactive_section"));
    CHECK(has(msg, "gene 0") && has(msg, "LEAD") && has(msg, "INTRO"));
    // a two-gene search: genome entries carry their region; a refused individual names its gene
    JsonArray two;
    two.push_back(gene("LEAD", "VERSE", {"contour_arch"}));
    Json bars = Json::object();
    bars["track"] = Json("LEAD");
    bars["from_bar"] = Json(1);
    bars["to_bar"] = Json(2);  // MGL bars 1-2 = INTRO, where LEAD is silent
    bars["strategies"] = strings({"contour_arch"});
    two.push_back(bars);
    auto r2 = h.call("evolve.search", searchArgs(*o, two, Json(objs), 5));
    CHECK(isError(r2));
    CHECK(has(text(r2), "gene 1") && has(text(r2), "bars 1-2"));
    // successful search: regions in genome entries
    JsonArray ok;
    ok.push_back(gene("LEAD", "VERSE", {"contour_arch"}));
    ok.push_back(gene("BASS", "INTRO", {"bass_root_fifth"}));
    auto r3 = h.call("evolve.search", searchArgs(*o, ok, Json(objs), 5));
    CHECK(!isError(r3));
    for (const auto& ind : sc(r3)["individuals"].asArray()) {
        const auto& g = ind["genome"].asArray();
        CHECK(g.size() == 2);
        CHECK(g[0]["section"].asString() == "VERSE" && g[1]["section"].asString() == "INTRO");
        if (ind.contains("rejected")) CHECK(ind.contains("rejected_gene") || !has(ind["rejected"].asString(), "mgl.tx."));
    }
    // partly refused search (melody guard refusals on a corpus song): each refused individual names its gene
    Harness rock;
    rock.copyCorpus("rock_iron_road.mgl");
    auto ro = openOnly(rock);
    CHECK(ro);
    JsonArray rg;
    for (const char* sec : {"SOLO", "CHORUS_C"})
        rg.push_back(gene("LEAD", sec, {"antecedent_consequent", "phrase_compound_period", "motif_interpolation", "contour_arch"}));
    JsonArray robj;
    robj.push_back(objective("melody.stepwise_ratio", "target", 0.458, 0.783));
    Json rs = searchArgs(*ro, rg, Json(robj), 7);
    rs["population"] = Json(8);
    rs["generations"] = Json(2);
    rs["max_evaluations"] = Json(24);
    auto partly = rock.call("evolve.search", rs);
    CHECK(!isError(partly));
    int refused = 0;
    for (const auto& ind : sc(partly)["individuals"].asArray()) {
        if (!ind.contains("rejected")) continue;
        ++refused;
        CHECK(ind.contains("rejected_gene"));
        const auto gi = ind["rejected_gene"].asInt();
        CHECK(gi == 0 || gi == 1);
    }
    CHECK(refused > 0);
    std::printf("search gene: refusals name gene index, track and region; %d refused individuals name their gene\n", refused);
    return 0;
}

// ---------------- C-5, C-9: compact outputs ----------------
int checkCompact() {
    Harness h;
    h.write("fixture.mgl", kFixture);
    auto o = openOnly(h);
    CHECK(o);
    Json a = target(*o);
    a["limit"] = Json(200);
    a["style"] = Json("pop_rock");
    auto full = h.call("evaluate.metrics", a);
    a["compact"] = Json(true);
    auto compact = h.call("evaluate.metrics", a);
    CHECK(!isError(full) && !isError(compact));
    CHECK(!sc(full)["compact"].asBool(true) && sc(compact)["compact"].asBool(false));
    CHECK(sc(full)["items"].asArray().size() == sc(compact)["items"].asArray().size());
    for (const auto& x : sc(full)["items"].asArray()) CHECK(x.contains("explanation") && x.contains("direction"));
    for (const auto& x : sc(compact)["items"].asArray()) {
        CHECK(!x.contains("explanation") && !x.contains("direction") && !x.contains("family") && !x.contains("units") && !x.contains("advisory_low"));
        CHECK(x.contains("id") && x.contains("confidence") && x.contains("unknown") && x.contains("fit"));
    }
    // without a style, compact keeps the advisory range (the only interpretation available)
    Json ns = target(*o);
    ns["compact"] = Json(true);
    ns["ids"] = strings({"melody.stepwise_ratio"});
    auto noStyle = h.call("evaluate.metrics", ns);
    CHECK(!isError(noStyle) && sc(noStyle)["items"].asArray()[0].contains("advisory_low"));
    const std::size_t fullBytes = sc(full).dump().size(), compactBytes = sc(compact).dump().size();
    CHECK(compactBytes * 2 <= fullBytes);
    // search
    JsonArray objs;
    objs.push_back(objective("melody.stepwise_ratio", "more"));
    JsonArray genes;
    genes.push_back(gene("LEAD", "VERSE", {"contour_arch", "antecedent_consequent"}));
    Json sa = searchArgs(*o, genes, Json(objs), 9);
    auto sfull = h.call("evolve.search", sa);
    Json sa2 = sa;
    sa2["base_revision"] = Json(o->revision);
    sa2["compact"] = Json(true);
    auto scompact = h.call("evolve.search", sa2);
    CHECK(!isError(sfull) && !isError(scompact));
    CHECK(!sc(sfull)["compact"].asBool(true) && sc(sfull)["individuals"].asArray().size() == static_cast<std::size_t>(sc(sfull)["report"]["evaluations"].asInt()));
    CHECK(sc(sfull)["individuals_omitted"].asInt() == 0);
    CHECK(sc(scompact)["compact"].asBool(false) && sc(scompact)["individuals"].asArray().empty());
    CHECK(sc(scompact)["individuals_omitted"].asInt() == sc(scompact)["report"]["evaluations"].asInt());
    CHECK(sc(scompact)["stored"].asArray().size() == 1);
    CHECK(sc(scompact)["stored"].asArray()[0]["revision"].asString() == sc(sfull)["stored"].asArray()[0]["revision"].asString());
    std::printf("compact: metrics %zu -> %zu bytes; search individuals omitted %lld\n", fullBytes, compactBytes,
                static_cast<long long>(sc(scompact)["individuals_omitted"].asInt()));
    return 0;
}

// ---------------- C-3: roman numerals ----------------
int checkRoman() {
    Harness h;
    h.write("fixture.mgl", kFixture);
    auto o = openOnly(h);
    CHECK(o);
    auto hr = h.call("score.harmony", target(*o));
    CHECK(!isError(hr));
    std::vector<std::string> romans;
    for (const auto& c : sc(hr)["items"].asArray()) {
        romans.push_back(c["roman"].asString());
        CHECK(c["roman_source"].asString() == "derived" || c["roman_source"].asString() == "score");
        CHECK(!c.contains("estimated"));  // MG-1602: only for a chord guessed at the import
    }
    // INTRO (2 bars) then VERSE (4 bars) over C | F | G7 | Am in C major
    CHECK((romans == std::vector<std::string>{"I", "IV", "I", "IV", "V7", "vi"}));
    // the function directly: key change, stored numeral, chromatic root, unknown quality
    Composition c;
    c.key = {0, "major"};
    c.keyChanges.push_back({4, {7, "major"}});  // G major from bar 5 (0-based bar 4)
    auto chord = [&](int bar, const char* symbol, int root, std::vector<int> pcs, const char* roman = "") {
        ChordEvent e;
        e.start = c.timeMap.barToTick(bar);
        e.duration = 1920;
        e.symbol = symbol;
        e.root = root;
        e.pitchClasses = std::move(pcs);
        e.roman = roman;
        return e;
    };
    CHECK(mcp::romanNumeralOf(c, chord(0, "D7", 2, {2, 6, 9, 0})).roman == "II7");
    CHECK(mcp::romanNumeralOf(c, chord(4, "D7", 2, {2, 6, 9, 0})).roman == "V7");        // in G major
    CHECK(mcp::romanNumeralOf(c, chord(4, "D7", 2, {2, 6, 9, 0})).source == "derived");
    CHECK(mcp::romanNumeralOf(c, chord(0, "Bb", 10, {10, 2, 5})).roman == "bVII");
    CHECK(mcp::romanNumeralOf(c, chord(0, "Bdim", 11, {11, 2, 5})).roman == "viio");
    CHECK(mcp::romanNumeralOf(c, chord(0, "Dm7", 2, {2, 5, 9, 0})).roman == "ii7");
    const auto stored = mcp::romanNumeralOf(c, chord(0, "C", 0, {0, 4, 7}, "I6"));
    CHECK(stored.roman == "I6" && stored.source == "score");
    const auto none = mcp::romanNumeralOf(c, chord(0, "", 0, {0, 1, 2}));
    CHECK(none.roman.empty() && none.source == "none");
    std::printf("roman: fixture I IV I IV V7 vi; key change, stored, chromatic and unknown cases\n");
    return 0;
}

// ---------------- C-5, review: degenerate calibrated bands ----------------
int checkDegenerate() {
    Harness h;
    h.write("fixture.mgl", kFixture);
    auto o = openOnly(h);
    CHECK(o);
    auto styles = h.call("metrics.styles", Json::object());
    CHECK(!isError(styles));
    for (const auto& s : sc(styles)["styles"].asArray()) {
        if (!s["calibrated"].asBool()) continue;
        const std::string style = s["name"].asString();
        std::int64_t degenerate = 0, calibratedBands = 0, offset = 0;
        std::string list;
        for (;;) {
            Json a = target(*o);
            a["style"] = Json(style);
            a["limit"] = Json(200);
            a["offset"] = Json(offset);
            a["compact"] = Json(true);
            auto m = h.call("evaluate.metrics", a);
            CHECK(!isError(m));
            for (const auto& x : sc(m)["items"].asArray()) {
                if (!x.contains("band_low")) {
                    CHECK(!x.contains("band_degenerate"));
                    continue;
                }
                ++calibratedBands;
                const bool narrow = x["band_high"].asDouble() - x["band_low"].asDouble() <= 2 * analysis::kCalibrationBandMargin + 1e-9;
                CHECK(x["band_degenerate"].asBool(!narrow) == narrow);
                CHECK(x["fit_source"].asString() == (narrow ? "advisory" : "calibrated"));
                if (narrow) {
                    ++degenerate;
                    list += (list.empty() ? "" : ", ") + x["id"].asString();
                }
            }
            offset = sc(m)["next_offset"].asInt();
            if (offset < 0) break;
        }
        CHECK(degenerate == s["degenerate_bands"].asInt());
        CHECK(calibratedBands == s["calibrated_metrics"].asInt());
        std::printf("degenerate bands %s: %lld of %lld: %s\n", style.c_str(), static_cast<long long>(degenerate),
                    static_cast<long long>(calibratedBands), list.c_str());
    }
    // the two bands named by the research trial
    Json a = target(*o);
    a["style"] = Json("pop_rock");
    a["ids"] = strings({"harmony.cadence_strength", "melody.leap_recovery", "melody.stepwise_ratio"});
    auto m = h.call("evaluate.metrics", a);
    CHECK(!isError(m));
    // MG-1888: the richer reference set may give these bands spread; each is flagged exactly when its band (fitted on the
    // richer set) is degenerate, and a flagged band always reads the advisory fit.
    const auto prof = analysis::calibrateMetrics(analysis::richCalibrationSet());
    CHECK(prof.ok());
    for (const char* id : {"harmony.cadence_strength", "melody.leap_recovery", "melody.stepwise_ratio"}) {
        const Json* x = item(sc(m), id);
        const auto* td = analysis::findTarget(prof.value(), "pop_rock", id);
        CHECK(x && td && td->sufficient);
        const bool degenerate = analysis::degenerateBand(*td);
        CHECK((*x)["band_degenerate"].asBool(!degenerate) == degenerate);
        CHECK((*x)["fit_source"].asString() == (degenerate ? "advisory" : "calibrated"));
        std::printf("pop_rock %s: band %s\n", id, degenerate ? "degenerate (advisory fit)" : "calibrated");
    }
    return 0;
}

// ---------------- C-10: the scripted primed agent journey ----------------
struct JourneyResult {
    std::string candidateRevision;
    double before = 0, after = 0;
    std::string metric, fitBefore, fitAfter;
    double low = 0, high = 0;
    int calls = 0, errors = 0;
    bool gate = false;
    std::vector<std::string> sections;
};

constexpr const char* kSong = "rock_iron_road.mgl";
constexpr const char* kStyle = "pop_rock";
// MG-1888: the journey measures the first of these metrics whose calibrated band (richer reference set) is not degenerate
// and does not hold the LEAD (before MG-1888 this was always melody.stepwise_ratio).
const char* const kMetrics[] = {"melody.stepwise_ratio", "melody.interval_entropy", "melody.pitch_entropy", "interval.leap_ratio"};
constexpr const char* kTrack = "LEAD";

std::optional<JourneyResult> runJourney() {
    Harness h;
    h.copyCorpus(kSong);
    JourneyResult jr;
    // 1-3. open the session, list the projects, open the song
    auto o = openOnly(h);
    if (!o) return std::nullopt;
    // 4. where does the LEAD play? (section activity map)
    auto sum = h.call("score.summary", target(*o));
    if (isError(sum)) return std::nullopt;
    for (const auto& t : sc(sum)["tracks"].asArray())
        if (t["name"].asString() == kTrack) jr.sections = stringList(t["active_sections"]);
    if (jr.sections.empty()) return std::nullopt;
    // 5. measure the LEAD against the style's calibrated bands (track scope, compact)
    Json m = target(*o);
    m["track"] = Json(kTrack);
    m["style"] = Json(kStyle);
    m["ids"] = strings({kMetrics[0], kMetrics[1], kMetrics[2], kMetrics[3]});
    m["compact"] = Json(true);
    auto before = h.call("evaluate.metrics", m);
    if (isError(before)) return std::nullopt;
    const Json* b = nullptr;
    for (const char* id : kMetrics) {
        const Json* x = item(sc(before), id);
        if (!x || (*x)["fit_source"].asString() != "calibrated" || (*x)["band_degenerate"].asBool(true)) continue;
        if ((*x)["fit"].asString() == "within") continue;
        b = x;
        jr.metric = id;
        break;
    }
    if (!b) return std::nullopt;
    const std::string kMetric = jr.metric;
    jr.before = (*b)["value"].asDouble();
    jr.fitBefore = (*b)["fit"].asString();
    jr.low = (*b)["band_low"].asDouble();
    jr.high = (*b)["band_high"].asDouble();
    // 6. regenerate the LEAD in the sections it plays in, aiming at the band; keep the best gate-passing candidate
    JsonArray genes;
    for (const auto& s : jr.sections)
        genes.push_back(gene(kTrack, s.c_str(), {"antecedent_consequent", "phrase_compound_period", "motif_interpolation", "contour_arch"}));
    JsonArray objs;
    objs.push_back(objective(kMetric.c_str(), "target", jr.low, jr.high));
    Json sa = searchArgs(*o, genes, Json(objs), 7);
    sa["population"] = Json(8);
    sa["generations"] = Json(4);  // MG-1888: the richer bands are narrower than the old stepwise_ratio miss
    sa["max_evaluations"] = Json(48);
    sa["require_gate"] = Json(true);
    sa["compact"] = Json(true);
    auto search = h.call("evolve.search", sa);
    if (isError(search) || sc(search)["stored"].asArray().empty()) return std::nullopt;
    const std::string cand = sc(search)["stored"].asArray()[0]["candidate_id"].asString();
    jr.candidateRevision = sc(search)["stored"].asArray()[0]["revision"].asString();
    // 7. measure the candidate's LEAD the same way
    Json ma = m;
    ma["candidate_id"] = Json(cand);
    auto after = h.call("evaluate.metrics", ma);
    if (isError(after)) return std::nullopt;
    const Json* a = item(sc(after), kMetric);
    if (!a) return std::nullopt;
    jr.after = (*a)["value"].asDouble();
    jr.fitAfter = (*a)["fit"].asString();
    // 8. the hard gate on the candidate
    auto gate = h.call("evaluate.gate", target(*o, cand));
    if (isError(gate)) return std::nullopt;
    jr.gate = sc(gate)["passed"].asBool(false);
    jr.calls = h.calls;
    jr.errors = h.errors;
    return jr;
}

int checkJourney() {
    auto r = runJourney();
    CHECK(r);
    CHECK(r->calls <= 8);
    CHECK(r->errors == 0);
    std::printf("journey metric %s: %.3f %s -> %.3f %s (band %.3f..%.3f)\n", r->metric.c_str(), r->before, r->fitBefore.c_str(), r->after,
                r->fitAfter.c_str(), r->low, r->high);
    CHECK(r->fitBefore == "below" || r->fitBefore == "above");
    CHECK(r->fitAfter == "within");
    CHECK(r->after >= r->low && r->after <= r->high);
    CHECK(r->gate);
    auto again = runJourney();  // deterministic: same seed, same target, same candidate
    CHECK(again && again->candidateRevision == r->candidateRevision && again->after == r->after);
    std::string secs;
    for (const auto& s : r->sections) secs += (secs.empty() ? "" : ",") + s;
    std::printf("journey (SCRIPTED agent, not a model): song %s, track %s in [%s], style %s, metric %s %.3f %s -> %.3f %s "
                "(band %.3f..%.3f), gate on candidate %s, %d MCP calls, %d errors, repeat run identical\n",
                kSong, kTrack, secs.c_str(), kStyle, r->metric.c_str(), r->before, r->fitBefore.c_str(), r->after, r->fitAfter.c_str(), r->low,
                r->high, r->gate ? "passed" : "failed", r->calls, r->errors);
    return 0;
}

}  // namespace

MG_TEST_MAIN(mcp_usability_core_check) {
    int failed = 0;
    auto run = [&](const char* name, int (*f)()) {
        int rc = 1;
        try {
            rc = f();
        } catch (const std::exception& e) {
            std::fprintf(stderr, "%s threw: %s\n", name, e.what());
        }
        if (rc != 0) {
            std::fprintf(stderr, "FAILED: %s\n", name);
            ++failed;
        }
    };
    run("checkActivityMap", checkActivityMap);
    run("checkStyles", checkStyles);
    run("checkDiagnoseTrack", checkDiagnoseTrack);
    run("checkScope", checkScope);
    run("checkScoreLabels", checkScoreLabels);
    run("checkSearchGene", checkSearchGene);
    run("checkCompact", checkCompact);
    run("checkRoman", checkRoman);
    run("checkDegenerate", checkDegenerate);
    run("checkJourney", checkJourney);
    if (failed) {
        std::fprintf(stderr, "mcp_usability_check: %d group(s) failed\n", failed);
        return 1;
    }
    std::printf("mcp_usability_check: OK\n");
    return 0;
}
