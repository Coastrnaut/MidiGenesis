// MG-3642: per-title headroom report under the current guards. Contract: specs/3642-mg-3642-title-headroom-report/
// contracts/headroom-contract.md. Report-only: every value is read from chart analyze (v1 official, chart_v2 beside it)
// and from the acceptance verdicts the caller supplies; nothing is written, rescored or stored.
#include "midigenesis/analysis/chart_headroom.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/analysis/chart_analysis.h"
#include "midigenesis/analysis/section_trajectory.h"
#include "midigenesis/core/project.h"

namespace mg::chart {
namespace {
using R = Result<Json>;
constexpr double kGoal = 0.9;     // accept.py GOAL: a CHART counts only when strictly above
constexpr double kE1Limit = 0.2;  // E1: the lead interval entropy may drop at most this much against O
constexpr std::size_t kMaxWitnesses = 32, kTop = 5;
constexpr const char* kRole = "arrangement.role_separation";
constexpr const char* kEntropy = "melody.interval_entropy";
const std::vector<std::string>& guardOrder() {
    static const std::vector<std::string> order = {"RG7", "HD1", "pcset30", "bass_line", "legato", "held_ratio", "E1"};
    return order;
}

Json numberOr(std::optional<double> v, const char* otherwise = "unknown") { return v ? Json(*v) : Json(otherwise); }
std::optional<double> number(const Json& j) { return j.isNumber() ? std::optional<double>(j.asDouble()) : std::nullopt; }

// One analysed chart: its term scores (profile target rule applied) for the weighted terms it knows.
struct Scored {
    std::string id, sha;
    Json report;
    std::map<std::string, double> score;
    std::optional<double> chart, chartV2, entropy;
};

double termScore(const analysis::WeightProfile& p, const std::string& id, double value) {
    const auto t = p.targets.find(id);
    return t == p.targets.end() ? value : 1.0 - std::abs(value - t->second);
}

Scored scored(std::string id, const std::string& text, Json report, const analysis::WeightProfile& p) {
    Scored s;
    s.id = std::move(id);
    s.sha = sha256Hex(text);
    for (const auto& [term, w] : p.weights)
        if (w > 0)
            if (auto v = number(report["metrics"][term])) s.score[term] = termScore(p, term, *v);
    s.chart = number(report["composite"]["value"]);
    s.chartV2 = number(report["chart_v2"]["composite"]["value"]);
    s.entropy = number(report["metrics"][kEntropy]);
    s.report = std::move(report);
    return s;
}

Json guard(const std::string& name, const char* status, Json lanes = Json(), const char* reason = nullptr) {
    Json g = JsonObject{{"guard", name}, {"status", status}};
    if (!lanes.isNull()) g["lanes"] = std::move(lanes);
    if (reason) g["reason"] = reason;
    return g;
}

// The six verdict guards, read from the recorded lanes (never from the blocking flags: under the current guards every
// rule blocks, so a report-only switch at acceptance time does not make a guard pass here).
std::vector<Json> verdictGuards(const Json& verdict, const std::string& sha) {
    const char* why = nullptr;
    if (verdict.isNull()) why = "no_verdict";
    else if (verdict["verdict"].asString() == "error") why = "verdict_error";
    else if (!verdict["hashes"]["final"]["source"].isString()) why = "verdict_unbound";
    else if (verdict["hashes"]["final"]["source"].asString() != sha) why = "verdict_mismatch";
    std::vector<Json> out;
    const auto read = [&](const std::string& name, const Json& lanes) {
        if (why) return out.push_back(guard(name, "unknown", Json(), why));
        if (!lanes.isArray()) return out.push_back(guard(name, "unknown", Json(), "section_missing"));
        out.push_back(lanes.size() ? guard(name, "fail", lanes) : guard(name, "pass"));
    };
    read("RG7", verdict["register"]["flagged"]);
    for (const char* name : {"HD1", "pcset30", "bass_line"}) read(name, verdict["harmony_drift"]["rules"][name]["lanes"]);
    for (const char* name : {"legato", "held_ratio"}) read(name, verdict["legato"]["rules"][name]["lanes"]);
    return out;
}

Json e1Guard(std::optional<double> original, std::optional<double> witness) {
    if (!original || !witness) return guard("E1", "unknown", Json(), "entropy_unknown");
    const double drop = *original - *witness;
    Json g = drop > kE1Limit ? guard("E1", "fail", Json(JsonArray{Json("lead")})) : guard("E1", "pass");
    g["drop"] = drop;
    return g;
}

// ---- slices of the current chart (where the missing points sit) ----
struct Slice {
    Json name;  // lane code, [a, b] or bar number (1-based)
    int notes = 0;
    std::vector<analysis::MetricResult> metrics;
};

int noteCount(const Composition& s) {
    int n = 0;
    for (const auto& t : s.tracks) n += static_cast<int>(t.notes.size());
    return n;
}

bool pitchedTrack(const Track& t) { return t.role != TrackRole::Drums && t.role != TrackRole::Percussion; }

Slice measure(Composition cut, Json name, Dialect d, const std::string& lead, const Json& key) {
    Slice s;
    s.name = std::move(name);
    s.notes = noteCount(cut);
    s.metrics = chartTerms(cut, d, lead, &key).metrics;
    return s;
}

struct Slices { std::vector<Slice> lanes, pairs, bars; };

Slices slicesOf(const Composition& score, Dialect d, const std::string& lead, const Json& key, bool pairs) {
    Slices out;
    const auto& lanes = dialectInfo(d).lanes;
    const auto code = [&](std::size_t i) { return i < lanes.size() ? lanes[i].code : "track" + std::to_string(i + 1); };
    for (std::size_t i = 0; i < score.tracks.size(); ++i) {
        if (score.tracks[i].notes.empty()) continue;
        Composition cut = score;
        for (std::size_t k = 0; k < cut.tracks.size(); ++k) if (k != i) cut.tracks[k].notes.clear();
        out.lanes.push_back(measure(std::move(cut), Json(code(i)), d, lead, key));
    }
    if (pairs)
        for (std::size_t i = 0; i < score.tracks.size(); ++i)
            for (std::size_t j = i + 1; j < score.tracks.size(); ++j) {
                const auto& a = score.tracks[i];
                const auto& b = score.tracks[j];
                if (a.notes.empty() || b.notes.empty() || !pitchedTrack(a) || !pitchedTrack(b)) continue;
                Composition cut = score;
                for (std::size_t k = 0; k < cut.tracks.size(); ++k) if (k != i && k != j) cut.tracks[k].notes.clear();
                out.pairs.push_back(measure(std::move(cut), Json(JsonArray{Json(code(i)), Json(code(j))}), d, lead, key));
            }
    const int bars = score.totalBars();
    for (int b = 0; b < bars; ++b) {
        mg::Section one;
        one.label = "bar " + std::to_string(b + 1);
        one.startBar = b;
        one.bars = 1;
        Composition cut = analysis::sectionCut(score, one);
        if (!noteCount(cut)) continue;
        out.bars.push_back(measure(std::move(cut), Json(b + 1), d, lead, key));
    }
    return out;
}

Json where(const std::vector<Slice>& slices, const char* field, const std::string& term, const analysis::WeightProfile& p) {
    struct Row { std::size_t at; double score, missing; };
    std::vector<Row> rows;
    bool known = false;
    for (std::size_t i = 0; i < slices.size(); ++i)
        for (const auto& m : slices[i].metrics) {
            if (m.id != term || m.unknown) continue;
            known = true;
            const double s = termScore(p, term, m.value);
            if (s < 1.0) rows.push_back({i, s, (1.0 - s) * slices[i].notes});
        }
    if (!known) return "not_applicable";
    const std::size_t below = rows.size();
    std::stable_sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) { return a.missing > b.missing; });
    Json list = Json::array();
    for (std::size_t k = 0; k < rows.size() && k < kTop; ++k)
        list.push(JsonObject{{field, slices[rows[k].at].name}, {"score", rows[k].score}, {"notes", slices[rows[k].at].notes},
                             {"missing", rows[k].missing}});
    return JsonObject{{"below_full", static_cast<std::int64_t>(below)}, {"rows", std::move(list)}};
}

R refuse(const char* code, const std::string& why) { return R::fail(code, why); }
}  // namespace

R headroomReport(const Json& input) {
    if (!input.isObject()) return refuse("chart.headroom.input", "expected an object");
    const auto weights = input["weights"].asString();
    if (!input["weights"].isString() || weights.empty()) return refuse("chart.headroom.weights", "name a weight profile explicitly");
    auto profile = analysis::weightProfileFor(weights);
    if (!profile.ok()) return profile.error();
    const auto& p = profile.value();
    const auto dialect = dialectFromName(input["dialect"].asString());
    if (!dialect) return refuse("chart.headroom.dialect", "dialect is industrial or funk");
    for (const char* k : {"original", "current"})
        if (!input[k].isString() || input[k].asString().empty())
            return refuse("chart.headroom.input", std::string(k) + " must be MG Chart text");
    const Json& list = input["witnesses"];
    if (!list.isNull() && !list.isArray()) return refuse("chart.headroom.witnesses", "witnesses must be an array");
    if (list.isArray() && list.size() > kMaxWitnesses) return refuse("chart.headroom.witnesses", "at most 32 witnesses");
    std::set<std::string> ids;
    if (list.isArray())
        for (const auto& w : list.asArray()) {
            const auto id = w["id"].asString();
            if (!w.isObject() || !w["id"].isString() || id.empty() || id.size() > 80 || !ids.insert(id).second)
                return refuse("chart.headroom.witnesses", "each witness needs a unique id of 1 to 80 characters");
            if (!w["source"].isString() || w["source"].asString().empty())
                return refuse("chart.headroom.witnesses", "witness " + id + " needs its MG Chart source");
            if (w.contains("verdict") && !w["verdict"].isObject())
                return refuse("chart.headroom.witnesses", "witness " + id + ": verdict must be an mg.accept.verdict/1 object");
        }
    const bool hasLead = input.contains("lead_lane");
    const auto lead = input["lead_lane"].asString();
    const auto& original = input["original"].asString();
    Json options = JsonObject{{"weights", weights}};
    if (hasLead) options["lead_lane"] = input["lead_lane"];
    const auto analyse = [&](const std::string& text, bool withO) {
        Json o = options;
        if (withO) o["original"] = original;
        return analyzeChart(text, *dialect, o);
    };
    auto oReport = analyse(original, false);
    if (!oReport.ok()) return oReport.error();
    const Scored O = scored("original", original, std::move(oReport).take(), p);
    const auto& currentText = input["current"].asString();
    auto cReport = analyse(currentText, true);
    if (!cReport.ok()) return cReport.error();
    const Scored C = scored("current", currentText, std::move(cReport).take(), p);

    // witnesses: analysis, guards, guard-passing
    std::vector<Scored> W;
    std::vector<bool> passing;
    Json witnessRows = Json::array();
    std::map<std::string, std::int64_t> blocked;
    for (const auto& g : guardOrder()) blocked[g] = 0;
    if (list.isArray())
        for (const auto& w : list.asArray()) {
            auto rep = analyse(w["source"].asString(), true);
            if (!rep.ok()) return R::fail(rep.error().code, "witness " + w["id"].asString() + ": " + rep.error().message);
            Scored s = scored(w["id"].asString(), w["source"].asString(), std::move(rep).take(), p);
            const Json& verdict = w["verdict"];
            auto guards = verdictGuards(verdict, s.sha);
            guards.push_back(e1Guard(O.entropy, s.entropy));
            bool pass = true;
            Json rows = Json::array();
            for (auto& g : guards) {
                if (g["status"].asString() != "pass") {
                    pass = false;
                    ++blocked[g["guard"].asString()];
                }
                rows.push(std::move(g));
            }
            witnessRows.push(JsonObject{{"id", s.id}, {"sha256", s.sha}, {"chart", numberOr(s.chart)}, {"chart_v2", numberOr(s.chartV2)},
                {"verdict", verdict["verdict"].isString() ? verdict["verdict"] : Json("none")},
                {"rules_stamp", verdict["rules_stamp"].isString() ? verdict["rules_stamp"] : Json("none")},
                {"guards", std::move(rows)}, {"guard_passing", pass}});
            W.push_back(std::move(s));
            passing.push_back(pass);
        }

    // title values
    double totalW = 0, knownW = 0;
    for (const auto& [term, w] : p.weights)
        if (w > 0) {
            totalW += w;
            if (C.score.count(term)) knownW += w;
        }
    const bool currentKnown = knownW > 0 && C.chart.has_value();
    const std::optional<double> needed = currentKnown ? std::optional<double>(std::max(0.0, 100.0 * kGoal - 100.0 * *C.chart)) : std::nullopt;
    std::optional<std::size_t> bestWitness;
    for (std::size_t i = 0; i < W.size(); ++i)
        if (passing[i] && W[i].chart && (!bestWitness || *W[i].chart > *W[*bestWitness].chart)) bestWitness = i;
    const bool anyPassing = std::find(passing.begin(), passing.end(), true) != passing.end();

    // slices only when some weighted term has missing points on the current chart
    bool anyMissing = false, roleMissing = false;
    for (const auto& [term, s] : C.score)
        if (s < 1.0) {
            anyMissing = true;
            if (term == kRole) roleMissing = true;
        }
    Slices slices;
    if (anyMissing) {
        auto score = chartScore(currentText, *dialect, weights);
        if (!score.ok()) return score.error();
        auto whole = std::move(score).take();
        const auto terms = chartTerms(whole, *dialect, lead);  // sets the estimated key on whole, as chart analyze does
        slices = slicesOf(whole, *dialect, lead, terms.keyEstimate, roleMissing);
    }

    Json termRows = Json::array();
    double mixed = 0;
    for (const auto& [term, w] : p.weights) {
        if (w <= 0) continue;
        Json row = JsonObject{{"term", term}, {"weight_share", w / totalW}};
        const auto cur = C.score.find(term);
        const bool known = cur != C.score.end();
        std::optional<std::size_t> best;
        for (std::size_t i = 0; i < W.size(); ++i) {
            if (!passing[i]) continue;
            const auto b = W[i].score.find(term);
            if (b != W[i].score.end() && (!best || b->second > W[*best].score.at(term))) best = i;
        }
        row["best"] = best ? Json(JsonObject{{"score", W[*best].score.at(term)}, {"witness", W[*best].id}}) : Json("none");
        if (!known || !currentKnown) {
            row["current"] = "unknown";
            for (const char* k : {"current_points", "missing_points", "gain_to_best_points", "alone_needed_score", "reachable_alone"}) row[k] = "unknown";
            row["where"] = "none";
            termRows.push(std::move(row));
            continue;
        }
        const double s = cur->second;
        mixed += w * (best ? W[*best].score.at(term) : s);
        row["current"] = JsonObject{{"value", C.report["metrics"][term]}, {"score", s}};
        row["current_points"] = 100.0 * w * s / knownW;
        row["missing_points"] = 100.0 * w * (1.0 - s) / knownW;
        row["gain_to_best_points"] = best ? Json(100.0 * w * (W[*best].score.at(term) - s) / knownW) : Json("none");
        const double alone = s + *needed * knownW / (100.0 * w);
        row["alone_needed_score"] = alone;
        row["reachable_alone"] = alone <= 1.0;
        if (s < 1.0)
            row["where"] = JsonObject{{"lanes", where(slices.lanes, "lane", term, p)},
                                      {"pairs", term == kRole ? where(slices.pairs, "pair", term, p) : Json("not_applicable")},
                                      {"bars", where(slices.bars, "bar", term, p)}};
        else
            row["where"] = "none";
        termRows.push(std::move(row));
    }

    Json out = Json::object();
    out["schema"] = "mg.chart.headroom/1";
    out["dialect"] = dialectName(*dialect);
    out["weights"] = weights;
    out["lead_lane"] = hasLead ? Json(lead) : Json("auto");
    out["interpretation"] = "Report only: CHART v1 is the basis (chart_v2 beside it); nothing is changed or rescored. Best values come only "
                            "from guard-passing witnesses. The mixed bound combines each term's best value and is a bound, not a "
                            "reproduced score. Slice rows are diagnostics of where a term is weak, not a decomposition of the composite.";
    Json order = Json::array();
    for (const auto& g : guardOrder()) order.push(g);
    out["guard_rules"] = JsonObject{{"order", order}, {"e1_limit", kE1Limit}, {"goal", kGoal},
        {"source", "RG7, HD1, pcset30, bass_line, legato and held_ratio from the recorded lanes of each witness's mg.accept.verdict/1 "
                   "(bound by hashes.final.source); E1 computed here from melody.interval_entropy against O"}};
    out["original"] = JsonObject{{"sha256", O.sha}, {"chart", numberOr(O.chart)}};
    Json excluded = C.report["composite"]["excluded"];
    out["current"] = JsonObject{{"sha256", C.sha}, {"chart", currentKnown ? numberOr(C.chart) : Json("unknown")},
                                {"chart_v2", numberOr(C.chartV2)}, {"coverage", C.report["composite"]["coverage"]}, {"excluded", excluded}};
    out["goal"] = JsonObject{{"threshold", kGoal}, {"needed_points", numberOr(needed)}};
    out["status"] = W.empty() ? "no_witness" : anyPassing ? "feasible" : "infeasible";
    Json blockedBy = Json::object();
    std::string blocking;
    std::int64_t most = 0;
    for (const auto& g : guardOrder()) {
        blockedBy[g] = blocked[g];
        if (blocked[g] > most) { most = blocked[g]; blocking = g; }
    }
    out["blocked_by"] = std::move(blockedBy);
    out["blocking_guard"] = (!W.empty() && !anyPassing && !blocking.empty()) ? Json(blocking) : Json("none");
    out["best_witness"] = bestWitness ? Json(JsonObject{{"id", W[*bestWitness].id}, {"chart", *W[*bestWitness].chart},
                                                        {"chart_v2", numberOr(W[*bestWitness].chartV2)},
                                                        {"above_goal", *W[*bestWitness].chart > kGoal}})
                                      : Json("none");
    out["mixed_bound"] = anyPassing && currentKnown
                             ? Json(JsonObject{{"value", mixed / knownW},
                                               {"note", "each term at its best guard-passing value at once, over the current chart's known terms; a bound, not a score"}})
                             : Json("none");
    out["terms"] = std::move(termRows);
    out["witnesses"] = std::move(witnessRows);
    return out;
}

Json headroomInputSchema() {
    return Json::parse(R"js({"type":"object","additionalProperties":false,"required":["original","current","dialect","weights"],
      "properties":{"original":{"type":"string","minLength":1,"maxLength":262144,"description":"original (O) MG Chart text"},
      "current":{"type":"string","minLength":1,"maxLength":262144,"description":"the title's current MG Chart text"},
      "dialect":{"type":"string","enum":["industrial","funk"],"maxLength":10,"description":"chart dialect"},
      "weights":{"type":"string","minLength":1,"maxLength":128,"description":"explicit composite profile"},
      "lead_lane":{"type":"string","minLength":1,"maxLength":32,"description":"use this sounding pitched lane alone for melody metrics, e.g. EP"},
      "witnesses":{"type":"array","maxItems":32,"description":"witness charts (earlier steps or experiments), each with its optional acceptance verdict",
      "items":{"type":"object","additionalProperties":false,"required":["id","source"],"properties":{
      "id":{"type":"string","minLength":1,"maxLength":80},"source":{"type":"string","minLength":1,"maxLength":262144},
      "verdict":{"type":"object","description":"the witness's mg.accept.verdict/1 from accept.py; bound by hashes.final.source"}}}}}})js").value();
}

Json headroomOutputSchema() {
    return Json::parse(R"js({"type":"object","additionalProperties":false,
      "required":["schema","dialect","weights","lead_lane","interpretation","guard_rules","original","current","goal","status","blocked_by","blocking_guard","best_witness","mixed_bound","terms","witnesses"],
      "properties":{"schema":{"type":"string","enum":["mg.chart.headroom/1"]},"dialect":{"type":"string","enum":["industrial","funk"]},
      "weights":{"type":"string"},"lead_lane":{"type":"string"},"interpretation":{"type":"string"},"guard_rules":{"type":"object"},
      "original":{"type":"object"},"current":{"type":"object"},"goal":{"type":"object"},
      "status":{"type":"string","enum":["feasible","infeasible","no_witness"]},"blocked_by":{"type":"object"},
      "blocking_guard":{"type":"string"},"best_witness":{},"mixed_bound":{},
      "terms":{"type":"array","items":{"type":"object","properties":{"term":{"type":"string"}}}},
      "witnesses":{"type":"array","items":{"type":"object","properties":{"id":{"type":"string"},"guard_passing":{"type":"boolean"}}}}}})js").value();
}

}  // namespace mg::chart
