// MG-622 Qt-free check: anti-gaming melody guards. Links mg_mcp (and through it mg_core) and runs in every preset.
// Steps: legacy golden digests (guards off reproduces the pre-feature evolve.search/rank/refine responses), the
// versioned guard table and its sources, the region measure oracle against the melody metrics, synthetic guard
// fixtures (trill rejected, stepwise ceiling is an alarm only, sweep rejected), song guards and the guarded ranking,
// the MCP tools with guards on/off and require_gate on the pre-repair lofi_rain_study copy (MG-616 pin; the repaired corpus song passes the gate), a reduced cookbook lead sweep
// and the design note table. No provider, no network.
#include "mg_test_main.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "../support/mcp_workspace_fixture.h"
#include "../support/melody_guard_sweep.h"
#include "midigenesis/analysis/calibration.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/core/json.h"
#include "midigenesis/evolution/melody_guards.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mcp/workspace.h"

namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

std::uint64_t fnv1a(const std::string& s) {
    std::uint64_t h = 1469598103934665603ULL;
    for (unsigned char c : s) {
        h ^= c;
        h *= 1099511628211ULL;
    }
    return h;
}

std::string hex(std::uint64_t v) {
    char b[17];
    std::snprintf(b, sizeof b, "%016llx", static_cast<unsigned long long>(v));
    return b;
}

std::string readText(const std::string& p) {
    std::ifstream in(p, std::ios::binary);
    std::stringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

using mgtest::args;
using mg::Json;
using mg::JsonArray;

const char* kDuo = R"(MGL 1
COMPOSITION "Duo study"
TEMPO 112
KEY D_MINOR
METER 4/4
SECTION A 4 BARS
SECTION B 4 BARS
HARMONY main { i | VI | III | VII }
TRACK BASS { ROLE bass; ENGINE bass_octave; FOLLOW HARMONY; REGISTER D2..D3 }
TRACK LEAD { ROLE lead; ENGINE contour_arch }
)";

// Fields added by MG-622 and MG-627 (descriptive only); the legacy view removes them so guards:false can be compared with the
// pre-feature responses.
void stripNew(Json& j) {
    if (j.isObject()) {
        auto& o = j.mutObject();
        for (const char* k : {"guards", "gate_passed", "eligible", "guard_findings", "guard_alarms", "best_guard_findings", "best_gate_passed",
                              // MG-4139: the range check version beside each gate verdict (additive, descriptive)
                              "gate_range_check_version", "best_gate_range_check_version",
                              // MG-4274 FR-010/FR-014: the number of engine swaps, also when it is 0. The list "engine_swaps"
                              // is absent without a swap, so it stays: a swap in these searches would still show here.
                              "engine_swap_count",
                              // MG-627 score labels and the named failing gene (additive, descriptive)
                              "score", "metric_value", "rejected_gene", "compact", "individuals_omitted"}) o.erase(k);
        if (o.count("strategy") && o.count("seed"))  // MG-627: a search genome entry names its gene's region
            for (const char* k : {"section", "from_bar", "to_bar"}) o.erase(k);
        for (auto& [k, v] : o) stripNew(v);
    } else if (j.isArray()) {
        for (auto& v : j.mutArray()) stripNew(v);
    }
}

Json target(const mgtest::McpWorkspaceFixture::Opened& o) { return args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}}); }

Json legacySearchArgs(const mgtest::McpWorkspaceFixture::Opened& o) {
    Json a = target(o);
    a["base_revision"] = Json(o.revision);
    a["genes"] = Json(JsonArray{args({{"track", Json("LEAD")}, {"section", Json("B")},
                                      {"strategies", Json(JsonArray{Json("contour_arch"), Json("contour_wave"), Json("contour_ascending")})}}),
                                args({{"track", Json("BASS")}, {"from_bar", Json(1)}, {"to_bar", Json(4)},
                                      {"strategies", Json(JsonArray{Json("bass_octave"), Json("bass_walking")})}})});
    a["objectives"] = Json(JsonArray{args({{"metric", Json("melody.stepwise_ratio")}, {"sense", Json("more")}}),
                                     args({{"metric", Json("melody.motif_recurrence")}, {"sense", Json("more")}})});
    a["population"] = Json(4);
    a["generations"] = Json(2);
    a["max_evaluations"] = Json(10);
    a["keep"] = Json(2);
    a["seed"] = Json(7);
    return a;
}

// Load-robust budget (chore C8, 2026-12-06): every tool call gets 10 minutes instead of the server's 10 s. The checks
// compare seeded searches (digests, guard rejections, stored candidates); on a busy machine (parallel ctest, other build
// slots, a gate) a search could end at the 10 s deadline with fewer individuals and a different result. The deadline
// itself is covered by the tool-registry tests, not here.
constexpr std::chrono::milliseconds kSearchBudget = std::chrono::minutes(10);

// Digests of the three tool responses on fixed requests, in the legacy view (candidate ids replaced by their order).
struct Digests { std::string search, rank, refine, searchNow; };  // searchNow: with the rule in the patch text (MG-5404)
Digests legacyDigests(bool passGuardsOff) {
    mgtest::McpWorkspaceFixture f({{"duo.mgl", kDuo}});
    f.setToolBudget(kSearchBudget);
    const auto o = f.open("duo.mgl");
    Json sa = legacySearchArgs(o);
    if (passGuardsOff) sa["guards"] = Json(false);
    auto s = f.call("evolve.search", sa);
    check(!s.isError, "legacy search ok: " + s.text);
    if (s.isError) return {"error", "error", "error", "error"};
    Json sv = s.structured;
    std::map<std::string, std::string> alias;
    JsonArray cands;
    for (auto& st : sv.mutObject().at("stored").mutArray()) {
        const std::string id = st["candidate_id"].asString();
        alias[id] = "c" + std::to_string(alias.size());
        cands.emplace_back(id);
        st.mutObject().erase("candidate_id");
    }
    stripNew(sv);
    const std::string searchNow = hex(fnv1a(sv.dump()));
    // MG-5404: the patch text of a stored candidate names the rule for early first notes. Without that one field the answer is the
    // pre-feature one, and with it the revision (a hash of plan and notes) of each stored candidate and the values of every song tried.
    for (auto& st : sv.mutObject().at("stored").mutArray()) {
        Json tx = Json::parse(st["transaction"].asString()).take();
        for (auto& op : tx.mutObject().at("ops").mutArray()) {
            if (op["op"].asString() != "regenerate_phrase") continue;
            check(op["early_notes"].isInt() && op["early_notes"].asInt() == 1, "a new patch names the rule 1 for early first notes");
            op.mutObject().erase("early_notes");
        }
        st["transaction"] = Json(tx.dump());
    }
    Json ra = target(o);
    ra["candidates"] = Json(cands);
    ra["objectives"] = legacySearchArgs(o)["objectives"];
    if (passGuardsOff) ra["guards"] = Json(false);
    auto r = f.call("evolve.rank", ra);
    check(!r.isError, "legacy rank ok: " + r.text);
    if (r.isError) return {"error", "error", "error", "error"};
    Json rv = r.structured;
    for (auto& e : rv.mutObject().at("ranked").mutArray())
        if (alias.count(e["id"].asString())) e["id"] = Json(alias[e["id"].asString()]);
    for (auto& fr : rv.mutObject().at("fronts").mutArray())
        for (auto& x : fr.mutArray())
            if (alias.count(x.asString())) x = Json(alias[x.asString()]);
    for (auto& x : rv.mutObject().at("archive").mutArray())
        if (alias.count(x.asString())) x = Json(alias[x.asString()]);
    stripNew(rv);
    Json fa = target(o);
    fa["method"] = Json("hill_climb");
    fa["objectives"] = legacySearchArgs(o)["objectives"];
    fa["iterations"] = Json(12);
    fa["seed"] = Json(3);
    if (passGuardsOff) fa["guards"] = Json(false);
    auto rf = f.call("evolve.refine", fa);
    check(!rf.isError, "legacy refine ok: " + rf.text);
    Json fv = rf.structured;
    stripNew(fv);
    return {hex(fnv1a(sv.dump())), hex(fnv1a(rv.dump())), hex(fnv1a(fv.dump())), searchNow};
}

// Recorded on the pre-feature code (HEAD d967bd4b, before any MG-622 product change; .autonomy/evidence/MG-622/legacy-golden-prefeature.log).
constexpr const char* kLegacySearch = "997c5f9045819cb2";
constexpr const char* kSearchWithRule = "023c9bb8bf653b42";  // MG-5404 research.md R6: the same answer, its four patch steps name the rule
constexpr const char* kLegacyRank = "f3d85ee363b01751";
constexpr const char* kLegacyRefine = "3d4285a0eb0ae2d4";

void stepLegacyGolden() {
    const auto d = legacyDigests(true);
    std::printf("legacy digests: search %s rank %s refine %s, search with the rule %s\n", d.search.c_str(), d.rank.c_str(), d.refine.c_str(),
                d.searchNow.c_str());
    check(d.search == kLegacySearch, "guards:false search equals the pre-feature response");
    check(d.searchNow == kSearchWithRule, "guards:false search differs from it only by the rule in the patch text");
    check(d.rank == kLegacyRank, "guards:false rank equals the pre-feature response");
    check(d.refine == kLegacyRefine, "guards:false refine equals the pre-feature response");
}


// ---------------- table ----------------
void stepTable() {
    namespace evo = mg::evo;
    static_assert(evo::kMinGuardIntervals == 8);
    const auto& b = evo::defaultGuardBands();
    check(std::string(evo::kMelodyGuardsVersion) == "mg.melody_guards.v1", "guard table version");
    check(b.size() == 5, "five guard bands");
    std::map<std::string, const evo::GuardBand*> by;
    for (const auto& x : b) {
        by[x.id] = &x;
        check(!x.source.empty(), "band " + x.id + " has a source");
    }
    auto has = [&](const char* id, evo::GuardMeasure m, bool ceiling, double bound, evo::GuardLevel l) {
        auto it = by.find(id);
        check(it != by.end() && it->second->measure == m && it->second->ceiling == ceiling && it->second->bound == bound && it->second->level == l,
              std::string("band ") + id);
    };
    has("interval_entropy_floor", evo::GuardMeasure::IntervalEntropy, false, 0.5, evo::GuardLevel::Reject);
    has("range_ceiling", evo::GuardMeasure::RangeSemitones, true, 36.0, evo::GuardLevel::Reject);
    has("stepwise_ceiling", evo::GuardMeasure::StepwiseRatio, true, 0.75, evo::GuardLevel::Alarm);
    has("range_alarm", evo::GuardMeasure::RangeSemitones, true, 24.0, evo::GuardLevel::Alarm);
    has("note_count_floor", evo::GuardMeasure::NoteCountRatio, false, 0.5, evo::GuardLevel::Alarm);
    const auto& o = evo::defaultGuardObjectives();
    check(o.size() == 3, "three guard objectives");
    for (const auto& x : o) {
        check(!x.source.empty(), "objective " + x.objective.metricId + " has a source");
        check(x.objective.sense == mg::analysis::ObjectiveSense::Target && x.objective.low < x.objective.high, "objective is a target band");
        check(mg::analysis::findMetricSpec(x.objective.metricId) != nullptr, "objective metric is registered: " + x.objective.metricId);
    }
    check(evo::withGuardObjectives({}, false).empty() && evo::withGuardObjectives({}, true).size() == 3, "withGuardObjectives on/off");
    {
        mg::analysis::Objective mine;
        mine.metricId = "melody.stepwise_ratio";
        const auto ext = evo::withGuardObjectives({mine}, true);
        check(ext.size() == 3 && ext[0].sense == mg::analysis::ObjectiveSense::More, "a caller objective on a guard metric takes precedence (no duplicate)");
    }
    std::printf("table: %zu bands, %zu objectives, all sourced\n", b.size(), o.size());
}

// ---------------- measure oracle ----------------
void stepMeasureOracle() {
    namespace evo = mg::evo;
    int compared = 0;
    for (const char* preset : {"synthwave", "jazz", "piano_solo"}) {
        mg::gen::ComposeRequest r;
        r.preset = preset;
        r.seed = 2;
        auto c = mg::gen::composeSong(r);
        check(c.ok(), std::string("compose ") + preset);
        if (!c.ok()) continue;
        const mg::Track* lead = nullptr;
        for (const auto& t : c.value().tracks)
            if (t.role == mg::TrackRole::Lead && !t.notes.empty()) { lead = &t; break; }
        if (!lead) continue;
        const auto m = evo::measureMelodyLine(evo::regionLine(*lead, 0, c.value().endTick() + 1));
        const auto metrics = mg::analysis::computeSymbolicMetrics(c.value());
        auto val = [&](const char* id) { for (const auto& x : metrics) if (x.id == id) return x.value; return -1.0; };
        check(std::abs(m.stepwise - val("melody.stepwise_ratio")) < 1e-12, std::string("stepwise oracle ") + preset);
        check(std::abs(m.intervalEntropy - val("melody.interval_entropy")) < 1e-12, std::string("interval entropy oracle ") + preset);
        check(std::abs(std::min(1.0, m.rangeSemitones / 24.0) - val("melody.range_usage")) < 1e-12, std::string("range oracle ") + preset);
        ++compared;
    }
    check(compared >= 2, "oracle compared on at least two presets");
    std::printf("measure oracle: region measure equals the melody metrics on %d preset songs\n", compared);
}

// ---------------- synthetic fixtures ----------------
mg::Composition lineSong(mg::TrackRole role, const std::vector<int>& pitches) {
    mg::Composition c;
    mg::Track t;
    t.name = "LINE";
    t.role = role;
    mg::Tick at = 0;
    for (int p : pitches) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = at;
        n.duration = 240;
        n.pitch = p;
        t.notes.push_back(n);
        at += 240;
    }
    c.tracks.push_back(t);
    return c;
}
std::vector<int> fromIntervals(int start, const std::vector<int>& iv) {
    std::vector<int> p{start};
    for (int x : iv) p.push_back(p.back() + x);
    return p;
}
bool hasCode(const std::vector<std::string>& v, const std::string& c) { return std::find(v.begin(), v.end(), c) != v.end(); }

void stepSynthetic() {
    namespace evo = mg::evo;
    auto region = [](const mg::Composition& c) { return std::vector<evo::GuardRegion>{{0, 0, c.endTick() + 1, "LINE"}}; };
    std::vector<int> trill;
    for (int i = 0; i < 16; ++i) trill.push_back(i % 2 ? 67 : 69);
    const auto tr = lineSong(mg::TrackRole::Lead, trill);
    auto r1 = evo::checkRegionGuards(tr, tr, region(tr));
    check(!r1.passed && hasCode(r1.rejectCodes(), "evolve.guard.interval_entropy"), "A4/G4 trill rejected by the interval entropy floor");
    check(hasCode(r1.alarmCodes(), "evolve.guard_alarm.stepwise_ceiling"), "trill also raises the stepwise alarm");
    // stepwise 15/19 = 0.789 > 0.75 with interval entropy 0.578 >= 0.5: alarm only, never a rejection
    const std::vector<int> iv = {1, -2, 1, 2, -1, 2, -2, 1, -2, 2, -1, 2, -2, 1, -2, 0, 3, -4, 5, -7};
    const auto st = lineSong(mg::TrackRole::Lead, fromIntervals(64, iv));
    const auto mst = evo::measureMelodyLine(evo::regionLine(st.tracks[0], 0, st.endTick() + 1));
    check(mst.stepwise > 0.75 && mst.intervalEntropy >= 0.5, "stepwise fixture: stepwise above 0.75, entropy at least 0.5");
    auto r2 = evo::checkRegionGuards(st, st, region(st));
    check(r2.passed, "stepwise above 0.75 is not a rejection");
    check(r2.alarmCodes() == std::vector<std::string>{"evolve.guard_alarm.stepwise_ceiling"}, "stepwise above 0.75 is a soft alarm");
    // wide sweep: 51 semitones with varied intervals
    const auto sw = lineSong(mg::TrackRole::Lead, fromIntervals(30, {5, 7, 3, 4, 6, 5, 7, 8, 2, 4}));
    auto r3 = evo::checkRegionGuards(sw, sw, region(sw));
    check(!r3.passed && r3.rejectCodes() == std::vector<std::string>{"evolve.guard.range_semitones"}, "51-semitone sweep rejected by the range ceiling only");
    check(hasCode(r3.alarmCodes(), "evolve.guard_alarm.range_alarm"), "sweep raises the two-octave alarm");
    // note count: 6 of 16 notes kept (too short to measure): alarm only
    const auto few = lineSong(mg::TrackRole::Lead, {60, 62, 64, 65, 67, 69});
    auto r4 = evo::checkRegionGuards(few, tr, {{0, 0, tr.endTick() + 1, "LINE"}});
    check(r4.passed && r4.alarmCodes() == std::vector<std::string>{"evolve.guard_alarm.note_count_floor"}, "regenerated region keeping 6 of 16 notes: note-count alarm only");
    check(!r4.measures.empty() && !r4.measures.front().second.known, "fewer than 8 intervals: measures unknown");
    // non-melodic role and short region
    const auto bass = lineSong(mg::TrackRole::Bass, trill);
    check(evo::checkRegionGuards(bass, bass, region(bass)).findings.empty(), "bass track is not guarded");
    const auto shortTrill = lineSong(mg::TrackRole::Lead, {69, 67, 69, 67, 69});
    check(evo::checkRegionGuards(shortTrill, shortTrill, region(shortTrill)).passed, "short region: no hard guard fires");
    // refine rule: only new hard findings count
    check(evo::newHardFindings(r1, r1).empty() && evo::newHardFindings(r2, r1) == std::vector<std::string>{"interval_entropy_floor"}, "newHardFindings");
    std::printf("synthetic: trill rejected (entropy %.3f), stepwise %.3f alarm only, sweep %d semitones rejected, note-count alarm\n",
                evo::measureMelodyLine(evo::regionLine(tr.tracks[0], 0, tr.endTick() + 1)).intervalEntropy, mst.stepwise,
                evo::measureMelodyLine(evo::regionLine(sw.tracks[0], 0, sw.endTick() + 1)).rangeSemitones);
}

// ---------------- song guards and guarded ranking ----------------
mg::analysis::MetricValue mv(const char* id, double v, bool unknown = false) {
    mg::analysis::MetricValue m;
    m.id = id;
    m.value = v;
    m.raw = v;
    m.unknown = unknown;
    m.confidence = 1.0;
    return m;
}

void stepSongAndRanking() {
    namespace evo = mg::evo;
    namespace an = mg::analysis;
    auto gamed = evo::checkSongGuards({mv("melody.interval_entropy", 0.31), mv("melody.stepwise_ratio", 0.95), mv("melody.range_usage", 0.4)});
    check(!gamed.passed && gamed.codes() == std::vector<std::string>{"evolve.guard.interval_entropy", "evolve.guard_alarm.stepwise_ceiling"}, "song guards on the cookbook's gamed lead");
    check(evo::checkSongGuards({mv("melody.interval_entropy", 0.0, true)}).findings.empty(), "unknown melody: no song finding");
    check(evo::checkSongGuards({mv("melody.range_usage", 1.0)}).codes() == std::vector<std::string>{"evolve.guard_alarm.range_alarm"}, "two-octave song range is an alarm");
    std::vector<an::RankCandidate> c = {
        {"gamed", {mv("melody.motif_recurrence", 0.96), mv("melody.stepwise_ratio", 0.95), mv("melody.interval_entropy", 0.31), mv("melody.range_usage", 0.5)}},
        {"varied", {mv("melody.motif_recurrence", 0.70), mv("melody.stepwise_ratio", 0.65), mv("melody.interval_entropy", 0.62), mv("melody.range_usage", 0.6)}},
        {"plain", {mv("melody.motif_recurrence", 0.60), mv("melody.stepwise_ratio", 0.60), mv("melody.interval_entropy", 0.55), mv("melody.range_usage", 0.6)}}};
    an::RankingOptions o;
    an::Objective a, b;
    a.metricId = "melody.motif_recurrence";
    b.metricId = "melody.stepwise_ratio";
    o.objectives = {a, b};
    auto lib = an::rankCandidates(c, o);
    auto off = evo::rankWithGuards(c, {}, o, false, false);
    check(lib.ok() && off.ok(), "rankings ok");
    if (!lib.ok() || !off.ok()) return;
    bool same = lib.value().ranked.size() == off.value().ranked.size();
    for (std::size_t i = 0; same && i < lib.value().ranked.size(); ++i) same = lib.value().ranked[i].id == off.value().ranked[i].ranked.id && off.value().ranked[i].rank == i;
    check(same, "guards off: exactly the library order");
    check(off.value().ranked.front().ranked.id == "gamed", "guards off: the gamed lead wins on more-is-better objectives");
    auto on = evo::rankWithGuards(c, {}, o, true, false);
    if (!on.ok()) { check(false, "guarded ranking ok"); return; }
    check(on.ok() && on.value().ranked.front().ranked.id != "gamed" && on.value().ranked.back().ranked.id == "gamed" && !on.value().ranked.back().eligible,
          "guards on: the gamed lead is listed last and ineligible");
    auto gate = evo::rankWithGuards(c, {true, false, true}, o, true, true);
    if (!gate.ok()) { check(false, "gated ranking ok"); return; }
    check(gate.ok() && gate.value().ranked.front().ranked.id == "plain" && gate.value().ranked.front().eligible, "require_gate: the only eligible version is first");
    check(!evo::rankWithGuards(c, {true}, o, true, true).ok(), "gate results for some candidates only is refused");
    std::printf("ranking: guards off top '%s', guards on top '%s', with gate top '%s'\n", off.value().ranked.front().ranked.id.c_str(),
                on.value().ranked.front().ranked.id.c_str(), gate.value().ranked.front().ranked.id.c_str());
}

// ---------------- MCP tools ----------------
const mg::mgl::Project* candidateProject(mgtest::McpWorkspaceFixture& f, const std::string& session, const std::string& id) {
    auto* s = f.ws()->session(session);
    if (!s) return nullptr;
    auto it = s->candidates.find(id);
    return it == s->candidates.end() ? nullptr : &it->second.project;
}

mg::evo::GuardRegion regionOfSection(const mg::Composition& c, const std::string& track, const std::string& section) {
    mg::evo::GuardRegion r;
    for (std::size_t k = 0; k < c.tracks.size(); ++k)
        if (c.tracks[k].name == track) r.track = k;
    for (const auto& s : c.sections)
        if (s.label == section) {
            r.from = c.timeMap.barToTick(s.startBar);
            r.to = c.timeMap.barToTick(s.startBar + s.bars);
        }
    r.label = track + " " + section;
    return r;
}

void stepSearchGuards() {
    mgtest::McpWorkspaceFixture f({{"duo.mgl", kDuo}});
    f.setToolBudget(kSearchBudget);
    const auto o = f.open("duo.mgl");
    const mg::Composition base = f.ws()->session(o.session)->open.at(o.project).project.score;
    Json a = target(o);
    a["base_revision"] = Json(o.revision);
    a["genes"] = Json(JsonArray{args({{"track", Json("LEAD")}, {"section", Json("B")},
                                      {"strategies", Json(JsonArray{Json("lsys_dragon_turns"), Json("hocket"), Json("contour_arch"), Json("antecedent_consequent")})}})});
    a["objectives"] = Json(JsonArray{args({{"metric", Json("melody.motif_recurrence")}, {"sense", Json("more")}}),
                                     args({{"metric", Json("melody.stepwise_ratio")}, {"sense", Json("more")}})});
    a["population"] = Json(8);
    a["generations"] = Json(3);
    a["max_evaluations"] = Json(32);
    a["keep"] = Json(4);
    a["seed"] = Json(11);
    auto on = f.call("evolve.search", a);
    check(!on.isError, "guarded search ok: " + on.text);
    check(on.structured["guards"]["enabled"].asBool(false) && on.structured["guards"]["version"].asString() == "mg.melody_guards.v1" &&
              on.structured["guards"]["bands"].size() == 5,
          "search reports the guards block");
    int guardRejects = 0, alarms = 0;
    for (const auto& ind : on.structured["individuals"].asArray()) {
        if (ind["rejected"].asString().rfind("evolve.guard.", 0) == 0) ++guardRejects;
        alarms += static_cast<int>(ind["guard_alarms"].size());
    }
    const auto region = regionOfSection(base, "LEAD", "B");
    int stored = 0;
    for (const auto& s : on.structured["stored"].asArray()) {
        const auto* p = candidateProject(f, o.session, s["candidate_id"].asString());
        check(p != nullptr, "stored candidate exists");
        if (!p) continue;
        ++stored;
        auto rep = mg::evo::checkRegionGuards(p->score, base, {region});
        check(rep.passed, "stored candidate passes the hard region guards (independent check)");
        check(s["gate_passed"].isBool(), "stored entry reports gate_passed");
    }
    check(stored >= 1, "guarded search stores a candidate");
    check(guardRejects >= 1, "at least one individual is rejected by a hard guard (lsys_dragon_turns / hocket among the strategies)");
    Json off = a;
    off["guards"] = Json(false);
    auto r2 = f.call("evolve.search", off);
    check(!r2.isError && !r2.structured["guards"]["enabled"].asBool(true), "guards false: search reports guards off");
    int offRejects = 0;
    for (const auto& ind : r2.structured["individuals"].asArray()) offRejects += ind["rejected"].asString().rfind("evolve.guard", 0) == 0 ? 1 : 0;
    check(offRejects == 0, "guards false: no guard rejections");
    std::printf("search: %d guard rejections, %d alarms, %d stored candidates pass the region guards; guards off: %d guard rejections\n",
                guardRejects, alarms, stored, offRejects);
}

void stepLofi() {
    const std::string lofi = readText(std::string(MG_FIXTURE_DIR) + "/round5/pre-repair/lofi_rain_study.mgl");
    check(!lofi.empty(), "lofi_rain_study fixture readable");
    mgtest::McpWorkspaceFixture f({{"lofi.mgl", lofi}});
    f.setToolBudget(kSearchBudget);
    const auto o = f.open("lofi.mgl");
    const mg::Composition base = f.ws()->session(o.session)->open.at(o.project).project.score;
    auto g0 = f.call("evaluate.gate", target(o));
    std::string gateCode;
    for (const auto& d : g0.structured["diagnostics"].asArray())
        if (d["severity"].asString() == "error") { gateCode = d["code"].asString(); break; }
    check(!g0.isError && !g0.structured["passed"].asBool(true) && !gateCode.empty(), "lofi base fails the hard gate (" + gateCode + ")");
    Json melody = args({{"track", Json("MELODY")}, {"section", Json("B2")},
                        {"strategies", Json(JsonArray{Json("contour_flat"), Json("antecedent_consequent"), Json("phrase_sentence")})}});
    Json bands = Json(JsonArray{args({{"metric", Json("melody.stepwise_ratio")}, {"sense", Json("target")}, {"low", Json(0.5)}, {"high", Json(0.8)}}),
                                args({{"metric", Json("melody.pitch_entropy")}, {"sense", Json("target")}, {"low", Json(0.5)}, {"high", Json(0.85)}}),
                                args({{"metric", Json("melody.motif_recurrence")}, {"sense", Json("target")}, {"low", Json(0.3)}, {"high", Json(0.8)}})});
    auto req = [&](JsonArray genes, bool requireGate, bool guards) {
        Json a = target(o);
        a["base_revision"] = Json(o.revision);
        a["genes"] = Json(std::move(genes));
        a["objectives"] = bands;
        a["population"] = Json(6);
        a["generations"] = Json(3);
        a["max_evaluations"] = Json(24);
        a["seed"] = Json(22);
        a["require_gate"] = Json(requireGate);
        a["guards"] = Json(guards);
        return a;
    };
    // (1) require_gate with genes that cannot repair the BASS range error: nothing is stored, the gate code is named
    auto r1 = f.call("evolve.search", req(JsonArray{melody}, true, true));
    check(r1.isError && r1.text.find("mcp.evolve.no_candidate") != std::string::npos && r1.text.find(gateCode) != std::string::npos,
          "require_gate on lofi with a melody gene only: no candidate, gate code named: " + r1.text);
    check(f.ws()->session(o.session)->candidates.empty(), "nothing stored");
    // (2) with the BASS genes on B1 and B2 the stored winner passes the gate
    Json b1 = args({{"track", Json("BASS")}, {"section", Json("B1")}, {"strategies", Json(JsonArray{Json("bass_octave")})}});
    Json b2 = args({{"track", Json("BASS")}, {"section", Json("B2")}, {"strategies", Json(JsonArray{Json("bass_octave")})}});
    auto r2 = f.call("evolve.search", req(JsonArray{melody, b1, b2}, true, true));
    check(!r2.isError, "require_gate with BASS genes: ok: " + r2.text);
    std::string winner;
    if (!r2.isError && r2.structured["stored"].size() >= 1) {
        const auto& s = r2.structured["stored"].asArray()[0];
        winner = s["individual"].asString();
        check(s["gate_passed"].asBool(false), "stored winner reports gate_passed");
        Json ga = target(o);
        ga["candidate_id"] = s["candidate_id"];
        auto g = f.call("evaluate.gate", ga);
        check(!g.isError && g.structured["passed"].asBool(false), "stored winner passes evaluate.gate (independent)");
        const auto* p = candidateProject(f, o.session, s["candidate_id"].asString());
        check(p && mg::evo::checkRegionGuards(p->score, base, {regionOfSection(base, "MELODY", "B2")}).passed, "winner's MELODY B2 passes the hard guards");
        if (p) {
            const auto m = mg::evo::measureMelodyLine(mg::evo::regionLine(p->score.tracks[regionOfSection(base, "MELODY", "B2").track],
                                                                          regionOfSection(base, "MELODY", "B2").from, regionOfSection(base, "MELODY", "B2").to));
            std::printf("lofi require_gate winner %s: gate passed, MELODY B2 notes %zu, interval entropy %.3f, stepwise %.3f, range %d\n", winner.c_str(), m.notes,
                        m.intervalEntropy, m.stepwise, m.rangeSemitones);
        }
    } else {
        check(false, "require_gate with BASS genes stores a winner");
    }
    // (3) measured, not asserted: the winner of the melody-only search without the gate requirement, guards off (the
    // i22 situation) and on
    for (const bool guardsOn : {false, true}) {
        mgtest::McpWorkspaceFixture f2({{"lofi.mgl", lofi}});
        f2.setToolBudget(kSearchBudget);
        const auto o2 = f2.open("lofi.mgl");
        Json a3 = req(JsonArray{melody}, false, guardsOn);
        a3["session_id"] = Json(o2.session);
        a3["project_id"] = Json(o2.project);
        a3["base_revision"] = Json(o2.revision);
        auto r3 = f2.call("evolve.search", a3);
        if (r3.isError || r3.structured["stored"].size() < 1) continue;
        const auto& s = r3.structured["stored"].asArray()[0];
        const auto* p = candidateProject(f2, o2.session, s["candidate_id"].asString());
        if (!p) continue;
        std::string strategy;
        for (const auto& ind : r3.structured["individuals"].asArray())
            if (ind["id"].asString() == s["individual"].asString()) strategy = ind["genome"].asArray()[0]["strategy"].asString();
        const auto reg = regionOfSection(base, "MELODY", "B2");
        const auto m = mg::evo::measureMelodyLine(mg::evo::regionLine(p->score.tracks[reg.track], reg.from, reg.to));
        const auto before = mg::evo::regionLine(base.tracks[reg.track], reg.from, reg.to).size();
        std::printf("lofi guards %s winner %s (%s, gate_passed %s): MELODY B2 notes %zu of %zu, interval entropy %.3f, stepwise %.3f, range %d (measured, not asserted)\n",
                    guardsOn ? "on" : "off", s["individual"].asString().c_str(), strategy.c_str(), s["gate_passed"].asBool(false) ? "true" : "false", m.notes, before,
                    m.intervalEntropy, m.stepwise, m.rangeSemitones);
    }
}

void stepRankAndRefine() {
    const std::string lofi = readText(std::string(MG_FIXTURE_DIR) + "/round5/pre-repair/lofi_rain_study.mgl");
    mgtest::McpWorkspaceFixture f({{"lofi.mgl", lofi}, {"duo.mgl", kDuo}});
    f.setToolBudget(kSearchBudget);
    const auto o = f.open("lofi.mgl");
    Json ra = target(o);
    ra["objectives"] = Json(JsonArray{args({{"metric", Json("melody.motif_recurrence")}, {"sense", Json("more")}})});
    auto r = f.call("evolve.rank", ra);
    check(!r.isError && r.structured["guards"]["enabled"].asBool(false), "rank reports guards on by default");
    if (r.isError || r.structured["ranked"].size() == 0) { check(false, "rank returned entries"); return; }
    const auto& e = r.structured["ranked"].asArray()[0];
    check(e["eligible"].isBool() && e["guard_findings"].isArray() && e["gate_passed"].isBool() && !e["gate_passed"].asBool(true), "rank entry fields (lofi gate fails)");
    ra["require_gate"] = Json(true);
    auto rg = f.call("evolve.rank", ra);
    check(!rg.isError && rg.structured["ranked"].size() > 0 && !rg.structured["ranked"].asArray()[0]["eligible"].asBool(true), "require_gate: gate-failing project is ineligible");
    // refine: require_gate on a gate-failing start is refused with the gate codes
    Json fa = target(o);
    fa["method"] = Json("hill_climb");
    fa["objectives"] = ra["objectives"];
    fa["iterations"] = Json(5);
    fa["seed"] = Json(1);
    fa["require_gate"] = Json(true);
    auto rf = f.call("evolve.refine", fa);
    check(rf.isError && rf.text.find("mcp.evolve.gate_failed") != std::string::npos && rf.text.find("gate.") != std::string::npos, "refine require_gate on a failing start: " + rf.text);
    // refine with guards on: no new hard finding in the best state
    mgtest::McpWorkspaceFixture fd({{"duo.mgl", kDuo}});
    fd.setToolBudget(kSearchBudget);
    const auto od = fd.open("duo.mgl");
    const mg::Composition start = fd.ws()->session(od.session)->open.at(od.project).project.score;
    Json da = target(od);
    da["method"] = Json("hill_climb");
    da["objectives"] = Json(JsonArray{args({{"metric", Json("melody.stepwise_ratio")}, {"sense", Json("more")}})});
    da["iterations"] = Json(20);
    da["seed"] = Json(5);
    auto rd = fd.call("evolve.refine", da);
    check(!rd.isError && rd.structured["guards"]["enabled"].asBool(false), "guarded refine ok: " + rd.text);
    const auto startSong = mg::evo::checkSongGuards(mg::analysis::computeSymbolicMetrics(start));
    bool noNew = true;
    for (const auto& c : rd.structured["best_guard_findings"].asArray())
        if (c.asString().rfind("evolve.guard.", 0) == 0 && !hasCode(startSong.rejectCodes(), c.asString())) noNew = false;
    check(noNew, "refined best state adds no hard guard finding");
    check(rd.structured["best_gate_passed"].isBool(), "refine reports best_gate_passed");
    std::printf("rank/refine: lofi gate-failing project ineligible with require_gate; refine refused (gate_failed); guarded refine %s -> %s\n",
                std::to_string(rd.structured["initial_score"].asDouble()).c_str(), std::to_string(rd.structured["best_score"].asDouble()).c_str());
}

// ---------------- reduced cookbook sweep ----------------
void stepSweepReduced() {
    const std::vector<std::string> engines = {"lsys_dragon_turns", "contour_flat", "antecedent_consequent", "motif_sequence_up", "phrase_sentence", "motif_interpolation"};
    int genres = 0, offLow = 0;
    for (const char* p : {"synthwave", "jazz", "piano_solo"}) {
        if (!mgtest::presetHasLead(p)) continue;
        const auto t = mgtest::sweepPreset(p, engines, {1});
        ++genres;
        check(t.entropyOn >= 0.5 && t.topOnEligible, std::string("guards on: top lead interval entropy >= 0.5 for ") + p);
        offLow += (t.entropyOff >= 0 && t.entropyOff < 0.5) ? 1 : 0;
        std::printf("sweep %s: guards on top %s (entropy %.3f), guards off top %s (entropy %.3f)\n", p, t.topOn.c_str(), t.entropyOn, t.topOff.c_str(), t.entropyOff);
    }
    check(genres == 3, "three reduced-sweep genres have a lead");
    std::printf("sweep (reduced): %d genres; guards off top below 0.5 in %d\n", genres, offLow);
}

// SC-001 for every genre of the cookbook with a lead, with the same six engines and one seed (core.melody_guards_genres).
void stepSweepGenres() {
    const std::vector<std::string> engines = {"lsys_dragon_turns", "contour_flat", "antecedent_consequent", "motif_sequence_up", "phrase_sentence", "motif_interpolation"};
    int genres = 0;
    for (const auto& p : mgtest::cookbookPresets()) {
        if (!mgtest::presetHasLead(p)) continue;
        const auto t = mgtest::sweepPreset(p, engines, {1});
        ++genres;
        std::printf("sweep %s: guards on top %s (entropy %.3f), guards off top %s (entropy %.3f)\n", p.c_str(), t.topOn.c_str(), t.entropyOn, t.topOff.c_str(), t.entropyOff);
        check(t.entropyOn >= 0.5 && t.topOnEligible, "guards on: top lead interval entropy >= 0.5 for " + p);
    }
    check(genres >= 10, "ten or more genres with a lead were swept, got " + std::to_string(genres));
}

// ---------------- design note ----------------
std::vector<std::vector<std::string>> tableRows(const std::string& doc, const std::string& heading) {
    std::vector<std::vector<std::string>> rows;
    const auto at = doc.find(heading);
    if (at == std::string::npos) return rows;
    std::istringstream in(doc.substr(at + heading.size()));
    std::string line;
    bool started = false;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.rfind("## ", 0) == 0) break;
        if (line.rfind("| `", 0) != 0) {
            if (started && line.rfind("|", 0) != 0) { if (!rows.empty()) break; }
            continue;
        }
        started = true;
        std::vector<std::string> cells;
        std::string cell;
        for (std::size_t i = 1; i < line.size(); ++i) {
            if (line[i] == '|') {
                while (!cell.empty() && cell.front() == ' ') cell.erase(cell.begin());
                while (!cell.empty() && cell.back() == ' ') cell.pop_back();
                cells.push_back(cell);
                cell.clear();
            } else cell += line[i];
        }
        rows.push_back(cells);
    }
    return rows;
}

void stepDesignNote() {
    namespace evo = mg::evo;
    // the part of this feature in the page that holds the studio's research notes
    const std::string page = readText(std::string(MG_DOCS_DIR) + "/lab/engineering/research/studio-research-notes.md");
    const std::string mark = "<!-- note: MG-622 -->";
    auto at = page.find(mark);
    if (at != std::string::npos && page.find(mark, at + 1) != std::string::npos) at = std::string::npos;  // a doubled mark is no mark
    const auto next = at == std::string::npos ? at : page.find("<!-- note: ", at + mark.size());
    const std::string doc = at == std::string::npos ? std::string() : page.substr(at, next == std::string::npos ? next : next - at);
    check(!doc.empty(), "design note exists");
    const auto bands = tableRows(doc, "## Guard bands");
    check(bands.size() == evo::defaultGuardBands().size(), "design note lists every band");
    for (std::size_t i = 0; i < bands.size() && i < evo::defaultGuardBands().size(); ++i) {
        const auto& b = evo::defaultGuardBands()[i];
        const auto& r = bands[i];
        std::string scopes = std::string(b.regionScope ? "region" : "") + (b.regionScope && b.songScope ? ", " : "") + (b.songScope ? "song" : "");
        check(r.size() >= 7 && r[0] == "`" + b.id + "`" && r[1] == evo::guardMeasureName(b.measure) && r[2] == (b.ceiling ? "ceiling" : "floor") &&
                  std::stod(r[3]) == b.bound && r[4] == evo::guardLevelName(b.level) && r[5] == scopes && !r[6].empty(),
              "design note band row matches the core table: " + b.id);
    }
    const auto objs = tableRows(doc, "## Guard objectives");
    check(objs.size() == evo::defaultGuardObjectives().size(), "design note lists every guard objective");
    for (std::size_t i = 0; i < objs.size() && i < evo::defaultGuardObjectives().size(); ++i) {
        const auto& o = evo::defaultGuardObjectives()[i].objective;
        check(objs[i].size() >= 4 && objs[i][0] == "`" + o.metricId + "`" && std::stod(objs[i][1]) == o.low && std::stod(objs[i][2]) == o.high && !objs[i][3].empty(),
              "design note objective row matches: " + o.metricId);
    }
    check(doc.find("not judgements of musical quality") != std::string::npos && doc.find("heuristic") != std::string::npos, "design note states the limits");
    std::printf("design note: %zu bands and %zu objectives match the core table\n", bands.size(), objs.size());
}

}  // namespace

MG_TEST_MAIN_ARGS(melody_guards_check, int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    if (argc == 2 && std::string(argv[1]) == "genres") {
        stepSweepGenres();
        if (!failures) std::printf("melody_guards_check genres: OK\n");
        return failures ? 1 : 0;
    }
    stepLegacyGolden();
    stepTable();
    stepMeasureOracle();
    stepSynthetic();
    stepSongAndRanking();
    stepSearchGuards();
    stepLofi();
    stepRankAndRefine();
    stepSweepReduced();
    stepDesignNote();
    if (failures) {
        std::printf("melody_guards_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("melody_guards_check: OK\n");
    return 0;
}
