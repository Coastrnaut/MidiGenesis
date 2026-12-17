// MG-3642: per-title headroom report under the current guards (specs/3642-mg-3642-title-headroom-report/). Cases:
//   core - planted dev witnesses built from tests/fixtures/chart/funk-002.mgchart with chart.write (lane transpositions and a
//          flattened lead, an added note) and planted mg.accept.verdict/1 objects: term rows and their arithmetic against
//          chart analyze, best values from passing witnesses only, the twelve guards (report-only verdict still fails by
//          lanes, no verdict, stale hash, error, pending, inconclusive, old stamp, unmeasured silent keys, E1 slack sign,
//          lead mismatch), RG7/decision-154 numbers, decision-171 population, ceilings, slices, passing_witness |
//          no_passing_witness | no_witness (heuristic, no infeasible, no mixed bound), refusals, determinism, pinned
//          output SHA-256 and the time for eight witnesses.
//   cli  - `studio chart headroom` (in process) gives the core object byte for byte; verdict files matched by hash;
//          unmatched and duplicate verdicts, a missing --original refused; the input files unchanged.
//   mcp  - the MCP tool chart.headroom gives the core object byte for byte and refuses bad witnesses.
// Argument 2 is the fixture folder (tests/fixtures/chart). Dev fixtures only; reads nothing else.
#include "mg_test_main.h"
#include "midigenesis/analysis/chart_analysis.h"
#include "midigenesis/analysis/chart_headroom.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mgl/chart_writer.h"
#include "studio_core.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#define EXPECT_HEADROOM(x) do { if (!(x)) { std::fprintf(stderr, "chart headroom failed line %d: %s\n", __LINE__, #x); return 1; } } while (false)

namespace {
namespace fs = std::filesystem;
using mg::Json;
using mg::JsonArray;
using mg::JsonObject;

// Pinned SHA-256 of the main planted report (core case) and of the industrial no-witness report.
constexpr const char* kPinnedFunk = "975dd8308f555b842fc879367373714e810ddd95e7e38cef3d43df200f4a6087";
constexpr const char* kPinnedIndustrial = "dcd93b058c7b050188a7d554f961e6fa9e5ffe28beff823384384ccd0d2d3efb";

std::string slurp(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>{f}, {});
}
void spit(const fs::path& p, const std::string& text) {
    std::ofstream o(p, std::ios::binary);
    o << text;
}

// Every section of one lane rewritten by chart.write: transposed by `semis`, or every pitch set to `flat` when flat > 0;
// with add > 0, only the first section with notes gains one note (a copy of its first note, `add` semitones up).
std::string rewriteLane(std::string text, const std::string& lane, int semis, int flat = 0, int add = 0) {
    for (int section = 1; section <= 64; ++section) {
        const Json query = JsonObject{{"dialect", "funk"}, {"source", text}, {"lane", lane}, {"section", section}};
        auto take = mg::chart::extractChart(query);
        if (!take.ok()) continue;
        Json request = take.value()["request"];
        if (!request["notes"].isArray() || !request["notes"].size()) continue;
        request["source"] = text;
        if (add > 0) {
            Json extra = request["notes"].asArray().front();
            extra["pitch"] = extra["pitch"].asInt() + add;
            request["notes"].push(std::move(extra));
        } else if (flat > 0) {
            for (auto& n : request["notes"].mutArray()) n["pitch"] = flat;
        } else {
            request["transpose"] = semis;
        }
        auto written = mg::chart::writeChart(request);
        if (!written.ok()) {
            std::fprintf(stderr, "chart_headroom_check: write %s section %d: %s %s\n", lane.c_str(), section,
                         written.error().code.c_str(), written.error().message.c_str());
            continue;
        }
        text = written.value()["source"].asString();
        if (add > 0) break;
    }
    return text;
}

// funk-002 has no sounding lead lane, so every report here measures the alto sax alone as the lead (lead_lane option);
// accept.py records the lead by its MIDI track name.
constexpr const char* kLeadLane = "SAX";
std::string trackOf(const std::string& code) {
    for (const auto& lane : mg::chart::dialectInfo(mg::chart::Dialect::Funk).lanes)
        if (lane.code == code) return lane.trackName;
    return code;
}

// A complete current-shape verdict (MG-3640: stamp +E1, rule_hashes, e1 block, lane_counts) with planted guard numbers.
Json verdictFor(const std::string& text, Json rg7 = Json::array(), Json hd1 = Json::array(), const std::string& lead = "06 Lead") {
    const auto rule = [](Json lanes) { return Json(JsonObject{{"lanes", std::move(lanes)}, {"blocking", false}}); };
    Json v = JsonObject{{"schema", "mg.accept.verdict/1"}, {"verdict", "strict pass"}, {"rules_stamp", "128-142+RG7+HD1+E1"}};
    v["rule_hashes"] = JsonObject{{"files", JsonObject{{"accept.py", "planted"}}}, {"rules", Json::array()}};
    v["causes"] = Json::array();
    v["hashes"] = JsonObject{{"final", JsonObject{{"source", mg::sha256Hex(text)}, {"midi", "planted"}}}};
    const Json noMissing = JsonObject{{"o_only", Json::array()}, {"cand_only", Json::array()}};
    v["register"] = JsonObject{{"flagged", std::move(rg7)}, {"blocking", false}, {"missing_lanes", noMissing},  // as under --register-report-only
        {"rule", JsonObject{{"margin", 7}, {"max_median_shift", 7}}},
        {"lanes", JsonObject{{"06 Lead", JsonObject{{"o_min", 60}, {"o_max", 72}, {"o_median", 66}, {"cand_median", 78}, {"shift", 12},
                                                    {"out", 5}, {"total", 20}, {"codes", Json::array()}}}}}};
    v["harmony_drift"] = JsonObject{{"rules", JsonObject{{"HD1", rule(std::move(hd1))}, {"pcset30", rule(Json::array())},
                                                         {"bass_line", rule(Json::array())}}},
        {"rule", JsonObject{{"same_interval_share", 0.5}, {"new_pc_limit", 0.3}}}, {"missing_lanes", noMissing},
        {"lanes", JsonObject{{"05 Clav", JsonObject{{"same_interval", 2}, {"same_interval_share", 0.625}, {"new_pc", 3}, {"new_pc_share", 0.125}}}}},
        {"bass_line", JsonObject{{"03 Bass", JsonObject{{"lowest", 10}, {"changed", 0}}}}}};
    v["legato"] = JsonObject{{"rules", JsonObject{{"legato", rule(Json::array())}, {"held_ratio", rule(Json::array())}}},
        {"rule", JsonObject{{"ratio_limit", 1.25}}}, {"missing_lanes", noMissing},
        {"lanes", JsonObject{{"10 Stab", JsonObject{{"ratio", 1.5}, {"longer_than_o", 2}, {"largest_stretch", 30}}}}}};
    v["silent"] = JsonObject{{"silent_new", 0}, {"unknown_new", 0}, {"unresolved_new", 0}, {"lanes", Json::array()}};
    v["lengths"] = JsonObject{{"below", 0}, {"lanes", Json::object()}};
    v["e1"] = JsonObject{{"delta", -0.015625}, {"outcome", "pass"}, {"blocking_mode", true}, {"registration", JsonObject{{"status", "new"}}},
                         {"moving_intervals", JsonObject{{"final", 12}, {"o", 12}}}, {"flags", JsonArray{Json("e1_short_lead")}}, {"lead", lead}};
    v["lane_counts"] = JsonObject{{"lanes", Json::object()}, {"note", "decision 171: report only; never affects a verdict"}};
    return v;
}

Json witness(const std::string& id, const std::string& text, Json verdict = Json()) {
    Json w = JsonObject{{"id", id}, {"source", text}};
    if (!verdict.isNull()) w["verdict"] = std::move(verdict);
    return w;
}

struct Planted {
    std::string o, pass, rg7, flat, added, current, lead;
    Json input;
};

Planted planted(const fs::path& fixtures) {
    Planted p;
    p.o = slurp(fixtures / "funk-002.mgchart");
    p.current = p.o;
    const std::string leadCode = kLeadLane;
    p.lead = trackOf(leadCode);
    p.pass = rewriteLane(p.o, "BASS", -12);
    p.rg7 = rewriteLane(p.o, leadCode, 12);
    p.flat = rewriteLane(p.o, leadCode, 0, 69);
    p.added = rewriteLane(p.o, "BASS", 0, 0, 3);
    Json stale = verdictFor(p.pass, Json::array(), Json::array(), p.lead);
    stale["hashes"]["final"]["source"] = std::string(64, '0');
    Json error = JsonObject{{"schema", "mg.accept.verdict/1"}, {"verdict", "error"}, {"causes", JsonArray{Json("planted")}}};
    Json mismatch = verdictFor(p.current, Json::array(), Json::array(), "99 Nowhere");
    p.input = JsonObject{{"original", p.o}, {"current", p.current}, {"dialect", "funk"}, {"weights", "funk"}, {"lead_lane", kLeadLane}};
    p.input["witnesses"] = JsonArray{witness("w-pass", p.pass, verdictFor(p.pass, Json::array(), Json::array(), p.lead)),
                                     witness("w-rg7", p.rg7, verdictFor(p.rg7, JsonArray{Json("06 Lead")}, Json::array(), p.lead)),
                                     witness("w-flat", p.flat, verdictFor(p.flat, Json::array(), Json::array(), p.lead)),
                                     witness("w-none", p.pass),
                                     witness("w-stale", p.rg7, stale),
                                     witness("w-error", p.flat, error),
                                     witness("w-current", p.current, mismatch),
                                     witness("w-added", p.added, verdictFor(p.added, Json::array(), Json::array(), p.lead))};
    return p;
}

const Json* findRow(const Json& rows, const char* key, const std::string& value) {
    for (const auto& r : rows.asArray()) if (r[key].asString() == value) return &r;
    return nullptr;
}
const Json* guardOf(const Json& w, const std::string& name) { return findRow(w["guards"], "guard", name); }
bool near(const Json& j, double v) { return j.isNumber() && std::abs(j.asDouble() - v) < 1e-9; }

int caseCore(const fs::path& fixtures) {
    auto p = planted(fixtures);
    std::printf("chart_headroom_check core: planted pass %d rg7 %d flat %d added %d\n", p.pass != p.o, p.rg7 != p.o, p.flat != p.o,
                p.added != p.o);
    EXPECT_HEADROOM(!p.o.empty() && p.pass != p.o && p.rg7 != p.o && p.flat != p.o && p.added != p.o);
    const auto t0 = std::chrono::steady_clock::now();
    auto report = mg::chart::headroomReport(p.input);
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    if (!report.ok()) std::printf("chart_headroom_check: %s %s\n", report.error().code.c_str(), report.error().message.c_str());
    EXPECT_HEADROOM(report.ok());
    const Json& j = report.value();
    std::printf("chart_headroom_check core: eight witnesses in %.0f ms\n", ms);
    EXPECT_HEADROOM(ms < 30000);  // SC-006: under 30 s

    // independent recomputation from chart analyze (v1 official)
    Json opts = JsonObject{{"weights", "funk"}, {"original", p.o}, {"lead_lane", kLeadLane}};
    const auto cur = mg::chart::analyzeChart(p.current, mg::chart::Dialect::Funk, opts).value();
    const auto profile = mg::analysis::weightProfileFor("funk").value();
    EXPECT_HEADROOM(j["schema"].asString() == "mg.chart.headroom/1" && j["lead_lane"].asString() == kLeadLane);
    EXPECT_HEADROOM(j["current"]["chart"].dump() == cur["composite"]["value"].dump());
    EXPECT_HEADROOM(j["current"]["chart_v2"].dump() == cur["chart_v2"]["composite"]["value"].dump());
    const double chart = cur["composite"]["value"].asDouble();
    EXPECT_HEADROOM(near(j["goal"]["needed_points"], std::max(0.0, 90.0 - 100.0 * chart)));
    double knownW = 0, sumPoints = 0;
    std::size_t weighted = 0;
    for (const auto& [term, w] : profile.weights) {
        if (w <= 0) continue;
        ++weighted;
        if (cur["metrics"][term].isNumber()) knownW += w;
    }
    EXPECT_HEADROOM(j["terms"].size() == weighted);
    const double needed = j["goal"]["needed_points"].asDouble();
    for (const auto& row : j["terms"].asArray()) {
        const auto term = row["term"].asString();
        const double w = profile.weights.at(term);
        if (row["current"].isString()) {
            EXPECT_HEADROOM(!cur["metrics"][term].isNumber() && row["where"].asString() == "none");
            continue;
        }
        const double s = row["current"]["score"].asDouble();
        EXPECT_HEADROOM(near(row["current_points"], 100 * w * s / knownW));
        EXPECT_HEADROOM(near(row["missing_points"], 100 * w * (1 - s) / knownW));
        EXPECT_HEADROOM(near(row["alone"]["needed_score"], s + needed * knownW / (100 * w)));
        EXPECT_HEADROOM(row["alone"]["bound_class"].asString() == "conditional");
        EXPECT_HEADROOM(row["alone"]["reachable"].asBool() == (row["alone"]["needed_score"].asDouble() <= 1.0));
        sumPoints += row["current_points"].asDouble();
        if (row["best"].isObject()) {  // only passing witnesses: w-pass, w-current and w-added
            const auto by = row["best"]["witness"].asString();
            EXPECT_HEADROOM(by == "w-pass" || by == "w-current" || by == "w-added");
            EXPECT_HEADROOM(near(row["gain_to_best_points"], 100 * w * (row["best"]["score"].asDouble() - s) / knownW));
        }
        // SC-002: every term with missing points names lanes or bars, or says not applicable for each kind
        if (s < 1.0) {
            const Json& where = row["where"];
            EXPECT_HEADROOM(where.isObject());
            for (const char* kind : {"lanes", "bars"})
                EXPECT_HEADROOM(where[kind].asString() == "not_applicable" || where[kind]["rows"].size() > 0);
            EXPECT_HEADROOM(where["pairs"].isObject() == (term == "arrangement.role_separation"));
            if (where["bars"].isObject()) {
                const auto& rows = where["bars"]["rows"].asArray();
                for (std::size_t k = 1; k < rows.size(); ++k) EXPECT_HEADROOM(rows[k - 1]["missing"].asDouble() >= rows[k]["missing"].asDouble());
            }
        }
    }
    EXPECT_HEADROOM(std::abs(sumPoints - 100 * chart) < 1e-9);

    // guards: twelve in fixed order, read from the verdict (numbers carried) or computed here
    const Json& ws = j["witnesses"];
    EXPECT_HEADROOM(ws.size() == 8);
    const Json* pass = findRow(ws, "id", "w-pass");
    if (!(*pass)["passing"].asBool()) std::printf("chart_headroom_check: w-pass %s\n", (*pass)["guards"].dump().substr(0, 1500).c_str());
    EXPECT_HEADROOM(pass && (*pass)["passing"].asBool() && (*pass)["guards"].size() == 12 && (*pass)["first_unresolved_guard"].asString() == "none");
    const auto order = j["guard_rules"]["order"].asArray();
    for (std::size_t k = 0; k < order.size(); ++k) EXPECT_HEADROOM((*pass)["guards"].asArray()[k]["guard"].asString() == order[k].asString());
    // RG7 envelope and median slack; decision-154 numbers with slack
    const Json& rgN = (*guardOf(*pass, "RG7"))["numbers"]["06 Lead"];
    EXPECT_HEADROOM(near(rgN["envelope"].asArray()[0], 53) && near(rgN["envelope"].asArray()[1], 79) && near(rgN["median_slack"], -5) && rgN["out"].asInt() == 5 && rgN["total"].asInt() == 20);
    EXPECT_HEADROOM(near((*guardOf(*pass, "HD1"))["numbers"]["05 Clav"]["slack"], 0.5 - 0.625));
    EXPECT_HEADROOM(near((*guardOf(*pass, "pcset30"))["numbers"]["05 Clav"]["slack"], 0.3 - 0.125));
    EXPECT_HEADROOM((*guardOf(*pass, "bass_line"))["numbers"]["03 Bass"]["lowest"].asInt() == 10);
    EXPECT_HEADROOM((*guardOf(*pass, "legato"))["numbers"]["10 Stab"]["largest_stretch"].asInt() == 30);
    EXPECT_HEADROOM(near((*guardOf(*pass, "held_ratio"))["numbers"]["10 Stab"]["slack"], 1.25 - 1.5));
    // E1: signed slack, the verdict block carried, the short-lead flag carried (never an exemption)
    const Json* e1p = guardOf(*pass, "E1");
    EXPECT_HEADROOM((*e1p)["numbers"]["slack"].asDouble() >= 0 && (*e1p)["numbers"]["verdict_e1"]["outcome"].asString() == "pass");
    EXPECT_HEADROOM((*e1p)["numbers"]["flags"].dump() == "[\"e1_short_lead\"]");
    EXPECT_HEADROOM(near((*pass)["e1"]["slack"], 0.2 - ((*pass)["e1"]["o"].asDouble() - (*pass)["e1"]["value"].asDouble())));
    const Json* rg7 = findRow(ws, "id", "w-rg7");
    EXPECT_HEADROOM(rg7 && !(*rg7)["passing"].asBool() && (*rg7)["first_unresolved_guard"].asString() == "RG7");
    EXPECT_HEADROOM((*guardOf(*rg7, "RG7"))["status"].asString() == "fail" && (*guardOf(*rg7, "RG7"))["lanes"].asArray()[0].asString() == "06 Lead");
    const Json* flat = findRow(ws, "id", "w-flat");
    const Json* e1 = guardOf(*flat, "E1");
    std::printf("chart_headroom_check core: flattened lead E1 slack %s\n", (*e1)["numbers"]["slack"].dump().c_str());
    EXPECT_HEADROOM((*e1)["status"].asString() == "fail" && (*e1)["numbers"]["slack"].asDouble() < 0 && !(*flat)["passing"].asBool());
    EXPECT_HEADROOM((*guardOf(*findRow(ws, "id", "w-none"), "HD1"))["reason"].asString() == "no_verdict");
    EXPECT_HEADROOM((*guardOf(*findRow(ws, "id", "w-none"), "acceptance"))["reason"].asString() == "no_verdict");
    EXPECT_HEADROOM((*guardOf(*findRow(ws, "id", "w-stale"), "RG7"))["reason"].asString() == "verdict_mismatch");
    EXPECT_HEADROOM((*guardOf(*findRow(ws, "id", "w-stale"), "stamp"))["reason"].asString() == "verdict_mismatch");
    EXPECT_HEADROOM((*guardOf(*findRow(ws, "id", "w-error"), "legato"))["reason"].asString() == "verdict_error");
    const Json* curW = findRow(ws, "id", "w-current");
    EXPECT_HEADROOM((*curW)["passing"].asBool());
    EXPECT_HEADROOM((*guardOf(*curW, "E1"))["numbers"]["flags"].dump() == "[\"e1_short_lead\",\"e1_lead_mismatch\"]");
    EXPECT_HEADROOM((*curW)["population"]["vs_O"]["label"].asString() == "fixed" && (*curW)["population"]["vs_O"]["era"].asString() == "pre-171 shape");
    // decision 171: one added bass note; a transposed bass keeps its counts and onsets but changes keys
    const Json& addPop = (*findRow(ws, "id", "w-added"))["population"]["vs_O"];
    std::printf("chart_headroom_check core: added-note population %s\n", addPop.dump().substr(0, 400).c_str());
    EXPECT_HEADROOM(addPop["label"].asString() == "changed" && addPop["era"].asString() == "post-171 population");
    EXPECT_HEADROOM(addPop["lanes"]["BASS"]["added"].asInt() == 1 && addPop["lanes"]["BASS"]["removed"].asInt() == 0 &&
                    addPop["lanes"]["BASS"]["notes"].asInt() == addPop["lanes"]["BASS"]["ref_notes"].asInt() + 1);
    const Json& passPop = (*pass)["population"]["vs_O"];
    std::printf("chart_headroom_check core: transposed-bass population %s\n", passPop["lanes"]["BASS"].dump().c_str());
    EXPECT_HEADROOM(passPop["label"].asString() == "fixed" && passPop["lanes"]["BASS"]["added"].asInt() > 0 &&
                    passPop["lanes"]["BASS"]["added"].asInt() == passPop["lanes"]["BASS"]["removed"].asInt());
    EXPECT_HEADROOM((*pass)["population"]["lane_counts"].isObject() && j["current"]["population"]["vs_O"]["label"].asString() == "fixed");
    // title: one passing witness, heuristic status, no proven bound, no mixed bound, triage only
    EXPECT_HEADROOM(j["status"].asString() == "passing_witness" && j["top_unresolved_guard"].asString() == "none");
    EXPECT_HEADROOM(j["status_basis"].asString() == "heuristic" && j["proven_bound"]["value"].asString() == "none");
    EXPECT_HEADROOM(j["use"].asString() == "triage only; F19 decides credit" && !j.contains("mixed_bound"));
    const Json& best = j["best_witness"];
    const auto bestId = best["id"].asString();
    EXPECT_HEADROOM(bestId == "w-pass" || bestId == "w-current" || bestId == "w-added");
    EXPECT_HEADROOM(best["raw_v1_above_0_90"].asBool() == (best["chart"].asDouble() > 0.9));
    EXPECT_HEADROOM(near(best["gap_from_best_points"], std::max(0.0, 90 - 100 * best["chart"].asDouble())));
    EXPECT_HEADROOM(near(best["gain_vs_O"], best["chart"].asDouble() - j["original"]["chart"].asDouble()));
    EXPECT_HEADROOM(best["gain_vs_parent"].asString() == "unknown" && !j["parent"]["given"].asBool() && best["found"].asBool());
    // conditional ceiling with its assumptions
    const Json& ceil = j["ceilings"].asArray().front();
    EXPECT_HEADROOM(ceil["id"].asString() == "ceil_frozen5" && ceil["bound_class"].asString() == "conditional");
    EXPECT_HEADROOM(ceil["assumptions"]["guards"].asString() == "ignored" && ceil["assumptions"]["frozen_terms"].isArray());
    EXPECT_HEADROOM(ceil["value"].asDouble() >= chart - 1e-12 && ceil["value"].asDouble() <= 1.0 + 1e-12);

    // determinism and the pinned output
    const auto again = mg::chart::headroomReport(p.input);
    EXPECT_HEADROOM(again.ok() && again.value().dump() == j.dump());
    const auto sha = mg::sha256Hex(j.dump());
    std::printf("chart_headroom_check core: funk report sha256 %s\n", sha.c_str());
    EXPECT_HEADROOM(sha == kPinnedFunk);
    const auto text = j.dump();
    EXPECT_HEADROOM(text.find("infeasible") == std::string::npos && text.find("mixed_bound") == std::string::npos);

    // no passing witness: each witness stopped by a different planted guard
    Json pending = verdictFor(p.pass, Json::array(), Json::array(), p.lead);
    pending["verdict"] = "pending";
    pending["lengths"] = JsonObject{{"below", 2}, {"lanes", JsonObject{{"03 Bass", JsonObject{{"below", 2}}}}}};
    Json inconclusive = verdictFor(p.added, Json::array(), Json::array(), p.lead);
    inconclusive["verdict"] = "inconclusive";
    Json old = verdictFor(p.current, Json::array(), Json::array(), p.lead);
    old["rules_stamp"] = "128-142+RG7+HD1";
    Json unmeasured = verdictFor(p.flat, Json::array(), Json::array(), p.lead);
    unmeasured["silent"] = "not measured (no keymap supplied)";
    Json inf = p.input;
    inf["parent"] = p.pass;
    inf["witnesses"] = JsonArray{witness("a", p.rg7, verdictFor(p.rg7, JsonArray{Json("06 Lead")}, JsonArray{Json("05 Clav")}, p.lead)),
                                 witness("b", p.pass, pending), witness("c", p.added, inconclusive), witness("d", p.current, old),
                                 witness("e", p.flat, unmeasured)};
    auto stopped = mg::chart::headroomReport(inf);
    EXPECT_HEADROOM(stopped.ok());
    const Json& n = stopped.value();
    EXPECT_HEADROOM(n["status"].asString() == "no_passing_witness" && n["status_basis"].asString() == "heuristic");
    const auto firstOf = [&](const char* id) { return (*findRow(n["witnesses"], "id", id))["first_unresolved_guard"].asString(); };
    EXPECT_HEADROOM(firstOf("a") == "RG7" && firstOf("b") == "length_141" && firstOf("c") == "acceptance" && firstOf("d") == "stamp");
    EXPECT_HEADROOM(firstOf("e") == "E1");
    EXPECT_HEADROOM((*guardOf(*findRow(n["witnesses"], "id", "e"), "silent_140"))["reason"].asString() == "receipt_missing");
    EXPECT_HEADROOM((*guardOf(*findRow(n["witnesses"], "id", "b"), "acceptance"))["reason"].asString() == "verdict_pending");
    EXPECT_HEADROOM((*guardOf(*findRow(n["witnesses"], "id", "d"), "stamp"))["reason"].asString() == "stamp_mismatch");
    EXPECT_HEADROOM(n["blocked_by"]["RG7"].asInt() == 1 && n["blocked_by"]["HD1"].asInt() == 1 && n["blocked_by"]["acceptance"].asInt() == 2);
    EXPECT_HEADROOM(n["top_unresolved_guard"].asString() == "acceptance");
    EXPECT_HEADROOM(!n["best_witness"]["found"].asBool() && n["parent"]["given"].asBool() && n["parent"]["chart"].isNumber() && n["parent"]["e1"]["slack"].isNumber());
    for (const auto& row : n["terms"].asArray()) EXPECT_HEADROOM(row["best"].asString() == "none");
    EXPECT_HEADROOM(n.dump().find("infeasible") == std::string::npos);

    // no witness (industrial, pinned)
    const auto industrial = slurp(fixtures / "industrial-035.mgchart");
    Json none = JsonObject{{"original", industrial}, {"current", industrial}, {"dialect", "industrial"}, {"weights", "industrial"}};
    auto nw = mg::chart::headroomReport(none);
    EXPECT_HEADROOM(nw.ok() && nw.value()["status"].asString() == "no_witness" && nw.value()["top_unresolved_guard"].asString() == "none");
    const auto shaI = mg::sha256Hex(nw.value().dump());
    std::printf("chart_headroom_check core: industrial report sha256 %s\n", shaI.c_str());
    EXPECT_HEADROOM(shaI == kPinnedIndustrial);

    // refusals
    Json bad = p.input;
    bad.mutObject().erase("weights");
    EXPECT_HEADROOM(mg::chart::headroomReport(bad).error().code == "chart.headroom.weights");
    bad = p.input;
    bad["witnesses"] = JsonArray{witness("x", p.pass), witness("x", p.rg7)};
    EXPECT_HEADROOM(mg::chart::headroomReport(bad).error().code == "chart.headroom.witnesses");
    bad["witnesses"] = JsonArray{JsonObject{{"id", "x"}, {"source", p.pass}, {"verdict", "pass"}}};
    EXPECT_HEADROOM(mg::chart::headroomReport(bad).error().code == "chart.headroom.witnesses");
    JsonArray many;
    for (int i = 0; i < 33; ++i) many.push_back(witness("w" + std::to_string(i), p.pass));
    bad["witnesses"] = many;
    EXPECT_HEADROOM(mg::chart::headroomReport(bad).error().code == "chart.headroom.witnesses");
    bad = p.input;
    bad["current"] = "not a chart";
    EXPECT_HEADROOM(mg::chart::headroomReport(bad).error().code.rfind("chart.analysis.", 0) == 0);
    std::puts("chart_headroom_check core: OK");
    return 0;
}

struct RunOut {
    int code = -1;
    Json env;
};
RunOut runStudio(const std::vector<std::string>& args) {
    std::ostringstream out, err;
    std::istringstream in;
    mg::studio::Host host;
    host.program = "chart_headroom_check";
    RunOut r;
    r.code = mg::studio::run(args, host, out, err, in);
    auto j = Json::parse(out.str());
    if (j.ok()) r.env = j.value();
    return r;
}

int caseCli(const fs::path& fixtures) {
    auto p = planted(fixtures);
    const fs::path dir = fs::temp_directory_path() / ("mg_chart_headroom_cli_" +
                         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(dir);
    spit(dir / "o.mgchart", p.o);
    spit(dir / "cur.mgchart", p.current);
    spit(dir / "w-pass.mgchart", p.pass);
    spit(dir / "w-rg7.mgchart", p.rg7);
    spit(dir / "w-pass.verdict.json", verdictFor(p.pass, Json::array(), Json::array(), p.lead).dump());
    spit(dir / "w-rg7.verdict.json", verdictFor(p.rg7, JsonArray{Json("06 Lead")}, Json::array(), p.lead).dump());
    std::vector<std::string> base = {"studio", "chart", "headroom", (dir / "cur.mgchart").generic_string(), "--original",
                                     (dir / "o.mgchart").generic_string(), "--dialect", "funk", "--weights", "funk", "--lead-lane", kLeadLane,
                                     "--witness", (dir / "w-pass.mgchart").generic_string(), "--witness", (dir / "w-rg7.mgchart").generic_string(),
                                     "--verdict", (dir / "w-rg7.verdict.json").generic_string(), "--verdict", (dir / "w-pass.verdict.json").generic_string(),
                                     "--parent", (dir / "w-pass.mgchart").generic_string(), "--json"};
    Json input = JsonObject{{"original", p.o}, {"current", p.current}, {"dialect", "funk"}, {"weights", "funk"}, {"lead_lane", kLeadLane}};
    input["parent"] = p.pass;
    input["witnesses"] = JsonArray{witness("w-pass.mgchart", p.pass, verdictFor(p.pass, Json::array(), Json::array(), p.lead)),
                                   witness("w-rg7.mgchart", p.rg7, verdictFor(p.rg7, JsonArray{Json("06 Lead")}, Json::array(), p.lead))};
    const auto core = mg::chart::headroomReport(input);
    EXPECT_HEADROOM(core.ok());
    const auto before = mg::sha256Hex(slurp(dir / "cur.mgchart") + slurp(dir / "o.mgchart") + slurp(dir / "w-pass.mgchart"));
    auto r = runStudio(base);
    if (r.code != 0) std::printf("chart_headroom_check: cli gave %d %s\n", r.code, r.env.dump().substr(0, 600).c_str());
    EXPECT_HEADROOM(r.code == 0 && r.env["ok"].asBool() && r.env["result"].dump() == core.value().dump());
    EXPECT_HEADROOM(mg::sha256Hex(slurp(dir / "cur.mgchart") + slurp(dir / "o.mgchart") + slurp(dir / "w-pass.mgchart")) == before);
    // a verdict that matches no witness; two verdicts for one witness; no --original
    spit(dir / "stray.verdict.json", verdictFor("other text").dump());
    auto stray = base;
    stray.insert(stray.end() - 1, {"--verdict", (dir / "stray.verdict.json").generic_string()});
    EXPECT_HEADROOM(runStudio(stray).code == 2);
    auto twice = base;
    twice.insert(twice.end() - 1, {"--verdict", (dir / "w-pass.verdict.json").generic_string()});
    EXPECT_HEADROOM(runStudio(twice).code == 2);
    auto noO = std::vector<std::string>{"studio", "chart", "headroom", (dir / "cur.mgchart").generic_string(), "--dialect", "funk",
                                        "--weights", "funk", "--json"};
    EXPECT_HEADROOM(runStudio(noO).code == 2);
    auto missing = base;
    missing[3] = (dir / "absent.mgchart").generic_string();
    EXPECT_HEADROOM(runStudio(missing).code == 3);
    std::error_code ec;
    fs::remove_all(dir, ec);
    std::puts("chart_headroom_check cli: OK");
    return 0;
}

int caseMcp(const fs::path& fixtures) {
    auto p = planted(fixtures);
    mg::mcp::ToolRegistry registry;
    try {
        registry = mg::mcp::builtinRegistry();
    } catch (const std::exception& e) {
        std::fprintf(stderr, "chart_headroom_check mcp: %s\n", e.what());
        return 1;
    }
    const auto* spec = registry.find("chart.headroom");
    if (!spec) std::fprintf(stderr, "chart_headroom_check: chart.headroom is not registered\n");
    EXPECT_HEADROOM(spec && spec->sideEffect == mg::mcp::SideEffect::ReadOnly);
    Json input = p.input;
    input["witnesses"] = JsonArray{input["witnesses"].asArray()[0], input["witnesses"].asArray()[1]};
    const auto core = mg::chart::headroomReport(input);
    // MCP inputs are closed objects: the tool takes each verdict as its JSON text; the core gives the same report
    for (auto& w : input["witnesses"].mutArray()) w["verdict"] = w["verdict"].dump();
    const auto asText = mg::chart::headroomReport(input);
    EXPECT_HEADROOM(asText.ok() && core.ok() && asText.value().dump() == core.value().dump());
    EXPECT_HEADROOM(core.ok());
    mg::mcp::ToolContext ctx;
    auto response = registry.call("chart.headroom", input, ctx);
    if (response && response->isError) std::fprintf(stderr, "chart_headroom_check: mcp error %s\n", response->structured.dump().substr(0, 400).c_str());
    EXPECT_HEADROOM(response && !response->isError && response->structured.dump() == core.value().dump());
    Json bad = input;
    bad["witnesses"] = JsonArray{witness("x", p.pass), witness("x", p.rg7)};
    auto refused = registry.call("chart.headroom", bad, ctx);
    EXPECT_HEADROOM(refused && refused->isError);
    std::puts("chart_headroom_check mcp: OK");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(chart_headroom_check, int argc, char** argv) {
    if (argc < 3) {
        std::printf("chart_headroom_check: FAIL usage: chart_headroom_check core|cli|mcp <fixture-dir>\n");
        return 1;
    }
    const std::string c = argv[1];
    if (c == "core") return caseCore(fs::path(argv[2]));
    if (c == "cli") return caseCli(fs::path(argv[2]));
    if (c == "mcp") return caseMcp(fs::path(argv[2]));
    std::printf("chart_headroom_check: FAIL unknown case %s\n", c.c_str());
    return 1;
}
