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
constexpr std::size_t kMaxVerdictBytes = 1024u * 1024u;  // MCP string cap for a verdict given as JSON text
constexpr const char* kRole = "arrangement.role_separation";
constexpr const char* kEntropy = "melody.interval_entropy";
constexpr const char* kStamp = "128-142+RG7+HD1+E1";  // accept.py after MG-3640 with every rule blocking
constexpr double kGainFloor = 1e-9;                  // accept.py FLOOR: a gain counts only when above it
const std::vector<std::string>& guardOrder() {
    static const std::vector<std::string> order = {"RG7", "HD1", "pcset30", "bass_line", "legato", "held_ratio", "E1",
                                                   "silent_140", "length_141", "terms_equal_O", "stamp", "acceptance"};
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
    return analysis::termFit(p, id, value);  // MG-3683: the composite's own per-term rule (FR-012a)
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

double numOr(const Json& j, double def) { return j.isNumber() ? j.asDouble() : def; }
bool nonEmpty(const Json& j) { return (j.isArray() || j.isObject()) && j.size() > 0; }
bool lanesMissing(const Json& section) {
    return nonEmpty(section["missing_lanes"]["o_only"]) || nonEmpty(section["missing_lanes"]["cand_only"]);
}

// The listed fields of every lane row of a verdict section, with a slack to the limit when one is named.
Json laneNumbers(const Json& rows, const std::vector<const char*>& fields, const char* slackOf = nullptr, double limit = 0) {
    Json out = Json::object();
    if (!rows.isObject()) return out;
    for (const auto& [lane, row] : rows.asObject()) {
        Json r = Json::object();
        bool any = false;
        for (const char* f : fields)
            if (row.contains(f)) { r[f] = row[f]; any = true; }
        if (!any) continue;
        if (slackOf) r["slack"] = row[slackOf].isNumber() ? Json(limit - row[slackOf].asDouble()) : Json("unknown");
        out[lane] = std::move(r);
    }
    return out;
}

Json rg7Numbers(const Json& reg) {
    const double margin = numOr(reg["rule"]["margin"], 7), maxShift = numOr(reg["rule"]["max_median_shift"], 7);
    Json out = Json::object();
    if (!reg["lanes"].isObject()) return out;
    for (const auto& [lane, row] : reg["lanes"].asObject()) {
        Json r = JsonObject{{"o_min", row["o_min"]}, {"o_max", row["o_max"]}, {"o_median", row["o_median"]},
                            {"cand_median", row["cand_median"]}, {"shift", row["shift"]}, {"out", row["out"]}, {"total", row["total"]}};
        r["envelope"] = row["o_min"].isNumber() && row["o_max"].isNumber()
                            ? Json(JsonArray{Json(row["o_min"].asDouble() - margin), Json(row["o_max"].asDouble() + margin)})
                            : Json("none (O does not play this lane)");
        r["median_slack"] = row["shift"].isNumber() ? Json(maxShift - std::abs(row["shift"].asDouble())) : Json("unknown");
        out[lane] = std::move(r);
    }
    return out;
}

const char* verdictProblem(const Json& verdict, const std::string& sha) {
    if (verdict.isNull()) return "no_verdict";
    if (verdict["verdict"].asString() == "error") return "verdict_error";
    if (!verdict["hashes"]["final"]["source"].isString()) return "verdict_unbound";
    if (verdict["hashes"]["final"]["source"].asString() != sha) return "verdict_mismatch";
    return nullptr;
}

// The verdict-read guards: lanes and receipts as recorded, never the blocking flags (under the current guards every rule
// blocks, so a report-only switch at acceptance time does not make a guard pass here).
std::map<std::string, Json> verdictGuards(const Json& verdict, const char* why) {
    std::map<std::string, Json> out;
    const auto read = [&](const std::string& name, const Json& section, const Json& lanes, Json numbers) {
        Json g;
        if (why) g = guard(name, "unknown", Json(), why);
        else if (!section.isObject() || !lanes.isArray()) g = guard(name, "unknown", Json(), "section_missing");
        else if (lanes.size()) g = guard(name, "fail", lanes);
        else if (lanesMissing(section)) g = guard(name, "unknown", section["missing_lanes"], "lanes_missing");
        else g = guard(name, "pass");
        if (!why && section.isObject()) g["numbers"] = std::move(numbers);
        out[name] = std::move(g);
    };
    const Json& reg = verdict["register"];
    const Json& hd = verdict["harmony_drift"];
    const Json& lg = verdict["legato"];
    read("RG7", reg, reg["flagged"], rg7Numbers(reg));
    read("HD1", hd, hd["rules"]["HD1"]["lanes"],
         laneNumbers(hd["lanes"], {"same_interval", "same_interval_share"}, "same_interval_share", numOr(hd["rule"]["same_interval_share"], 0.5)));
    read("pcset30", hd, hd["rules"]["pcset30"]["lanes"],
         laneNumbers(hd["lanes"], {"new_pc", "new_pc_share"}, "new_pc_share", numOr(hd["rule"]["new_pc_limit"], 0.30)));
    read("bass_line", hd, hd["rules"]["bass_line"]["lanes"], laneNumbers(hd["bass_line"], {"lowest", "changed"}));
    read("legato", lg, lg["rules"]["legato"]["lanes"], laneNumbers(lg["lanes"], {"longer_than_o", "largest_stretch"}));
    read("held_ratio", lg, lg["rules"]["held_ratio"]["lanes"],
         laneNumbers(lg["lanes"], {"ratio"}, "ratio", numOr(lg["rule"]["ratio_limit"], 1.25)));

    // decision 140: silent keys; anything not proven audible is unknown (receipt missing), a new silent note fails
    const Json& silent = verdict["silent"];
    if (why) out["silent_140"] = guard("silent_140", "unknown", Json(), why);
    else if (silent.isString()) {
        out["silent_140"] = guard("silent_140", "unknown", Json(), "receipt_missing");
        out["silent_140"]["numbers"] = silent;
    } else if (!silent.isObject()) out["silent_140"] = guard("silent_140", "unknown", Json(), "section_missing");
    else {
        const auto n = [&](const char* k) { return silent[k].asInt(); };
        Json g = n("silent_new") > 0 ? guard("silent_140", "fail", silent["lanes"])
                 : n("unknown_new") + n("unresolved_new") > 0
                     ? guard("silent_140", "unknown", JsonObject{{"unknown", silent["unknown_lanes"]}, {"unresolved", silent["unresolved_lanes"]}}, "receipt_missing")
                     : guard("silent_140", "pass");
        g["numbers"] = JsonObject{{"silent_new", silent["silent_new"]}, {"unknown_new", silent["unknown_new"]}, {"unresolved_new", silent["unresolved_new"]}};
        out["silent_140"] = std::move(g);
    }
    // decision 141: note lengths below O's shortest need a length receipt
    const Json& len = verdict["lengths"];
    if (why) out["length_141"] = guard("length_141", "unknown", Json(), why);
    else if (!len.isObject() || !len["below"].isNumber()) out["length_141"] = guard("length_141", "unknown", Json(), "section_missing");
    else {
        Json lanes = Json::array();
        if (len["lanes"].isObject())
            for (const auto& [lane, row] : len["lanes"].asObject()) if (row["below"].asInt() > 0) lanes.push(lane);
        Json g = len["below"].asInt() > 0 ? guard("length_141", "unknown", lanes, "receipt_missing") : guard("length_141", "pass");
        g["numbers"] = JsonObject{{"below", len["below"]}};
        out["length_141"] = std::move(g);
    }
    // rules stamp and rule hashes
    if (why) out["stamp"] = guard("stamp", "unknown", Json(), why);
    else {
        const bool same = verdict["rules_stamp"].isString() && verdict["rules_stamp"].asString() == kStamp;
        Json g = !same ? guard("stamp", "unknown", Json(), "stamp_mismatch")
                 : !verdict["rule_hashes"].isObject() ? guard("stamp", "unknown", Json(), "rule_hashes_missing")
                                                       : guard("stamp", "pass");
        g["numbers"] = JsonObject{{"stamp", verdict["rules_stamp"].isString() ? verdict["rules_stamp"] : Json("none")}, {"expected", kStamp}};
        out["stamp"] = std::move(g);
    }
    // the verdict itself: strict pass, or a retained reference held back only by the CHART goal or a gain
    if (why) out["acceptance"] = guard("acceptance", "unknown", Json(), why);
    else {
        const auto v = verdict["verdict"].asString();
        Json other = Json::array();
        if (verdict["causes"].isArray())
            for (const auto& c : verdict["causes"].asArray()) {
                const auto s = c.asString();
                if (s.rfind("CHART ", 0) != 0 && s.rfind("gain against ", 0) != 0) other.push(c);
            }
        Json g = v == "strict pass" ? guard("acceptance", "pass")
                 : v == "retained reference" ? (other.size() ? guard("acceptance", "fail") : guard("acceptance", "pass"))
                 : v == "pending" ? guard("acceptance", "unknown", Json(), "verdict_pending")
                 : v == "inconclusive" ? guard("acceptance", "unknown", Json(), "verdict_inconclusive")
                                       : guard("acceptance", "unknown", Json(), "verdict_error");
        g["numbers"] = JsonObject{{"verdict", v}, {"other_causes", std::move(other)}};
        out["acceptance"] = std::move(g);
    }
    return out;
}

// E1 against O for one chart: signed slack 0.2 - (O - x); negative means over the limit.
Json e1Row(std::optional<double> original, std::optional<double> x) {
    if (!original || !x) return JsonObject{{"o", numberOr(original)}, {"value", numberOr(x)}, {"slack", "unknown"}};
    return JsonObject{{"o", *original}, {"value", *x}, {"slack", kE1Limit - (*original - *x)}};
}

std::set<std::string> leadLanes(const Json& report) {
    std::set<std::string> out;
    if (report["leads"].isArray())
        for (const auto& r : report["leads"].asArray()) out.insert(r["lane"].asString());
    return out;
}

std::int64_t leadMoves(const Json& report) {
    std::int64_t n = 0;
    if (report["leads"].isArray())
        for (const auto& r : report["leads"].asArray()) n += r["moves"].asInt();
    return n;
}

Json e1Guard(const Json& row, const Json& verdict, const char* why, const Json& report, Dialect d) {
    Json g = !row["slack"].isNumber() ? guard("E1", "unknown", Json(), "entropy_unknown")
             : row["slack"].asDouble() < 0 ? guard("E1", "fail", Json(JsonArray{Json("lead")}))
                                           : guard("E1", "pass");
    Json flags = Json::array();
    Json carried = "none";
    const Json& e = verdict["e1"];
    if (!why && e.isObject()) {
        carried = JsonObject{{"delta", e["delta"]}, {"outcome", e["outcome"]}, {"blocking_mode", e["blocking_mode"]},
                             {"registration", e["registration"]["status"]}, {"moving_intervals", e["moving_intervals"]},
                             {"flags", e["flags"]}, {"lead", e["lead"]}};
        if (e["flags"].isArray())
            for (const auto& f : e["flags"].asArray()) flags.push(f);
        if (e["lead"].isString()) {
            const auto name = e["lead"].asString();
            std::string code = name.substr(0, name.find(' '));
            for (const auto& lane : dialectInfo(d).lanes)
                if (lane.trackName == name) code = lane.code;
            const auto measured = leadLanes(report);
            if (!measured.count(code)) flags.push("e1_lead_mismatch");
        }
    }
    g["numbers"] = JsonObject{{"o", row["o"]}, {"value", row["value"]}, {"slack", row["slack"]}, {"verdict_e1", std::move(carried)},
                              {"flags", std::move(flags)}};
    return g;
}

Json termsGuard(const Json& report, const Json& oReport) {
    std::set<std::string> mine, theirs;
    for (const auto& [k, v] : report["metrics"].asObject()) if (v.isNumber()) mine.insert(k);
    for (const auto& [k, v] : oReport["metrics"].asObject()) if (v.isNumber()) theirs.insert(k);
    Json missing = Json::array(), extra = Json::array();
    for (const auto& k : theirs) if (!mine.count(k)) missing.push(k);
    for (const auto& k : mine) if (!theirs.count(k)) extra.push(k);
    const auto lanesOf = [](const std::set<std::string>& s) { Json a = Json::array(); for (const auto& x : s) a.push(x); return a; };
    const auto lead = leadLanes(report), oLead = leadLanes(oReport);
    const bool same = !missing.size() && !extra.size() && lead == oLead;
    Json g = same ? guard("terms_equal_O", "pass") : guard("terms_equal_O", "fail");
    g["numbers"] = JsonObject{{"missing_terms", std::move(missing)}, {"extra_terms", std::move(extra)}, {"lead", lanesOf(lead)},
                              {"o_lead", lanesOf(oLead)}};
    return g;
}

// Decision 171 population of a chart against a reference: per lane notes, distinct onsets, added and removed notes
// (matched by onset tick and key, each once).
Json population(const Composition& a, const Json& aReport, const Composition& ref, const Json& refReport, Dialect d) {
    const auto& lanes = dialectInfo(d).lanes;
    const auto code = [&](std::size_t i) { return i < lanes.size() ? lanes[i].code : "track" + std::to_string(i + 1); };
    using Key = std::pair<Tick, int>;
    std::map<std::string, std::map<Key, int>> A, B;
    for (std::size_t i = 0; i < a.tracks.size(); ++i) for (const auto& n : a.tracks[i].notes) ++A[code(i)][{n.start, n.pitch}];
    for (std::size_t i = 0; i < ref.tracks.size(); ++i) for (const auto& n : ref.tracks[i].notes) ++B[code(i)][{n.start, n.pitch}];
    std::set<std::string> names;
    for (const auto& [k, v] : A) names.insert(k);
    for (const auto& [k, v] : B) names.insert(k);
    bool sameCounts = true, sameOnsets = true;
    Json rows = Json::object();
    for (const auto& lane : names) {
        const auto& x = A[lane];
        const auto& y = B[lane];
        std::int64_t notes = 0, refNotes = 0, added = 0, removed = 0;
        std::set<Tick> on, refOn;
        for (const auto& [k, c] : x) { notes += c; on.insert(k.first); const auto f = y.find(k); added += std::max(0, c - (f == y.end() ? 0 : f->second)); }
        for (const auto& [k, c] : y) { refNotes += c; refOn.insert(k.first); const auto f = x.find(k); removed += std::max(0, c - (f == x.end() ? 0 : f->second)); }
        if (!notes && !refNotes) continue;
        sameCounts = sameCounts && notes == refNotes;
        sameOnsets = sameOnsets && on == refOn;
        rows[lane] = JsonObject{{"notes", notes}, {"ref_notes", refNotes}, {"onsets", static_cast<std::int64_t>(on.size())},
                                {"ref_onsets", static_cast<std::int64_t>(refOn.size())}, {"added", added}, {"removed", removed}};
    }
    const char* label = !sameCounts ? "changed" : !sameOnsets ? "in_place" : "fixed";
    const char* era = !sameCounts ? "post-171 population" : !sameOnsets ? "post-171 in place" : "pre-171 shape";
    return JsonObject{{"label", label}, {"era", era}, {"lanes", std::move(rows)}, {"lead_moving_intervals", leadMoves(aReport)},
                      {"ref_lead_moving_intervals", leadMoves(refReport)}};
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

// A verdict is the mg.accept.verdict/1 object, or its JSON text (MCP inputs are closed objects, so the tool takes the
// verdict file's text); anything else is not an object and is refused.
Json verdictOf(const Json& v) {
    if (v.isObject()) return v;
    if (!v.isString() || v.asString().size() > kMaxVerdictBytes) return Json();
    auto parsed = Json::parse(v.asString());
    return parsed.ok() && parsed.value().isObject() ? parsed.value() : Json();
}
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
    if (input.contains("parent") && (!input["parent"].isString() || input["parent"].asString().empty()))
        return refuse("chart.headroom.input", "parent must be MG Chart text");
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
            if (w.contains("verdict") && !verdictOf(w["verdict"]).isObject())
                return refuse("chart.headroom.witnesses", "witness " + id + ": verdict must be an mg.accept.verdict/1 object or its JSON text");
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
    // MG-3683 amendment 003 (FR-028): a banded profile anchors to O, so O is analysed with itself as its original.
    auto oReport = analyse(original, analysis::bandedProfile(p));
    if (!oReport.ok()) return oReport.error();
    const Scored O = scored("original", original, std::move(oReport).take(), p);
    const auto& currentText = input["current"].asString();
    auto cReport = analyse(currentText, true);
    if (!cReport.ok()) return cReport.error();
    const Scored C = scored("current", currentText, std::move(cReport).take(), p);

    // optional parent (gains and E1 only)
    std::optional<Scored> P;
    if (input.contains("parent")) {
        const auto& parentText = input["parent"].asString();
        auto pReport = analyse(parentText, true);
        if (!pReport.ok()) return R::fail(pReport.error().code, "parent: " + pReport.error().message);
        P = scored("parent", parentText, std::move(pReport).take(), p);
    }
    // notes of each chart for the decision-171 population (read as chart analyze reads them)
    const auto notesOf = [&](const std::string& text) { return chartScore(text, *dialect, weights); };
    auto oNotes = notesOf(original);
    if (!oNotes.ok()) return oNotes.error();
    auto cNotes = notesOf(currentText);
    if (!cNotes.ok()) return cNotes.error();

    // witnesses: analysis, twelve guards, passing, first unresolved guard
    std::vector<Scored> W;
    std::vector<bool> passing;
    Json witnessRows = Json::array();
    std::map<std::string, std::int64_t> blocked;
    for (const auto& g : guardOrder()) blocked[g] = 0;
    if (list.isArray())
        for (const auto& w : list.asArray()) {
            const auto& text = w["source"].asString();
            auto rep = analyse(text, true);
            if (!rep.ok()) return R::fail(rep.error().code, "witness " + w["id"].asString() + ": " + rep.error().message);
            Scored s = scored(w["id"].asString(), text, std::move(rep).take(), p);
            auto wNotes = notesOf(text);
            if (!wNotes.ok()) return R::fail(wNotes.error().code, "witness " + s.id + ": " + wNotes.error().message);
            const Json verdict = w.contains("verdict") ? verdictOf(w["verdict"]) : Json();
            const char* why = verdictProblem(verdict, s.sha);
            auto guards = verdictGuards(verdict, why);
            const Json e1 = e1Row(O.entropy, s.entropy);
            guards["E1"] = e1Guard(e1, verdict, why, s.report, *dialect);
            guards["terms_equal_O"] = termsGuard(s.report, O.report);
            bool pass = true;
            std::string first;
            Json rows = Json::array();
            for (const auto& name : guardOrder()) {
                Json& g = guards[name];
                if (g["status"].asString() != "pass") {
                    pass = false;
                    ++blocked[name];
                    if (first.empty()) first = name;
                }
                rows.push(std::move(g));
            }
            Json pop = JsonObject{{"vs_O", population(wNotes.value(), s.report, oNotes.value(), O.report, *dialect)},
                                  {"vs_current", population(wNotes.value(), s.report, cNotes.value(), C.report, *dialect)},
                                  {"lane_counts", !why && verdict["lane_counts"].isObject() ? verdict["lane_counts"] : Json("none")}};
            witnessRows.push(JsonObject{{"id", s.id}, {"sha256", s.sha}, {"chart", numberOr(s.chart)}, {"chart_v2", numberOr(s.chartV2)},
                {"verdict", verdict["verdict"].isString() ? verdict["verdict"] : Json("none")},
                {"rules_stamp", verdict["rules_stamp"].isString() ? verdict["rules_stamp"] : Json("none")},
                {"guards", std::move(rows)}, {"passing", pass}, {"first_unresolved_guard", first.empty() ? Json("none") : Json(first)},
                {"e1", e1}, {"population", std::move(pop)}});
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
    std::optional<std::size_t> bestWitness;  // one single passing witness; values of different witnesses are never combined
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
        auto whole = cNotes.value();
        const auto terms = chartTerms(whole, *dialect, lead);  // sets the estimated key on whole, as chart analyze does
        slices = slicesOf(whole, *dialect, lead, terms.keyEstimate, roleMissing);
    }

    const Json aloneAssumptions = JsonObject{{"frozen_terms", "every other weighted term at its current score"},
                                             {"fixed_population", true}, {"fixed_timing", false}, {"guards", "ignored"}};
    Json termRows = Json::array();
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
            for (const char* k : {"current_points", "missing_points", "gain_to_best_points"}) row[k] = "unknown";
            row["alone"] = JsonObject{{"bound_class", "conditional"}, {"assumptions", aloneAssumptions}, {"needed_score", "unknown"},
                                      {"reachable", "unknown"}};
            row["where"] = "none";
            termRows.push(std::move(row));
            continue;
        }
        const double s = cur->second;
        row["current"] = JsonObject{{"value", C.report["metrics"][term]}, {"score", s}};
        row["current_points"] = 100.0 * w * s / knownW;
        row["missing_points"] = 100.0 * w * (1.0 - s) / knownW;
        row["gain_to_best_points"] = best ? Json(100.0 * w * (W[*best].score.at(term) - s) / knownW) : Json("none");
        const double alone = s + *needed * knownW / (100.0 * w);
        row["alone"] = JsonObject{{"bound_class", "conditional"}, {"assumptions", aloneAssumptions}, {"needed_score", alone},
                                  {"reachable", alone <= 1.0}};
        if (s < 1.0)
            row["where"] = JsonObject{{"lanes", where(slices.lanes, "lane", term, p)},
                                      {"pairs", term == kRole ? where(slices.pairs, "pair", term, p) : Json("not_applicable")},
                                      {"bars", where(slices.bars, "bar", term, p)}};
        else
            row["where"] = "none";
        termRows.push(std::move(row));
    }

    // conditional ceiling of Music's a50 method: five terms frozen at the current score, every other known term at 1
    Json ceilings = Json::array();
    {
        static const std::vector<std::string> frozen = {"melody.stepwise_ratio", "expression.velocity_range", "expression.microtiming",
                                                        "rhythm.meter_coherence", "rhythm.syncopation"};
        Json used = Json::array();
        double sum = 0;
        for (const auto& [term, w] : p.weights) {
            if (w <= 0 || !C.score.count(term)) continue;
            const bool f = std::find(frozen.begin(), frozen.end(), term) != frozen.end();
            if (f) used.push(term);
            sum += w * (f ? C.score.at(term) : 1.0);
        }
        ceilings.push(JsonObject{{"id", "ceil_frozen5"}, {"bound_class", "conditional"},
            {"assumptions", JsonObject{{"frozen_terms", std::move(used)}, {"other_known_terms", "at 1"}, {"fixed_population", false},
                                       {"fixed_timing", true}, {"guards", "ignored"}}},
            {"value", currentKnown ? Json(sum / knownW) : Json("unknown")},
            {"note", "conditional on its assumptions; never compared with 0.90 and not a score"}});
    }

    Json out = Json::object();
    out["schema"] = "mg.chart.headroom/1";
    out["use"] = "triage only; F19 decides credit";
    out["dialect"] = dialectName(*dialect);
    out["weights"] = weights;
    out["lead_lane"] = hasLead ? Json(lead) : Json("auto");
    out["interpretation"] = "Report only: CHART v1 is the basis (chart_v2 beside it); nothing is changed or rescored. Best values come only "
                            "from passing witnesses, and no value combines different witnesses. The status is heuristic: it covers only "
                            "the witnesses supplied and never retires an id. Ceilings are conditional on their listed assumptions. "
                            "Slice rows are diagnostics of where a term is weak, not a decomposition of the composite.";
    out["chart_v2_assumptions"] = "frozen no-CHORDS (v2) contract; not extended to changed contracts; v1 official";
    Json order = Json::array();
    for (const auto& g : guardOrder()) order.push(g);
    out["guard_rules"] = JsonObject{{"order", order}, {"e1_limit", kE1Limit}, {"goal", kGoal}, {"stamp", kStamp},
        {"source", "RG7, HD1, pcset30, bass_line, legato, held_ratio, silent_140, length_141, stamp and acceptance from each witness's "
                   "mg.accept.verdict/1 (bound by hashes.final.source); E1 and terms_equal_O computed here against O"}};
    out["original"] = JsonObject{{"sha256", O.sha}, {"chart", numberOr(O.chart)}};
    out["parent"] = P ? Json(JsonObject{{"given", true}, {"sha256", P->sha}, {"chart", numberOr(P->chart)}, {"e1", e1Row(O.entropy, P->entropy)}})
                      : Json(JsonObject{{"given", false}});
    Json excluded = C.report["composite"]["excluded"];
    out["current"] = JsonObject{{"sha256", C.sha}, {"chart", currentKnown ? numberOr(C.chart) : Json("unknown")},
                                {"chart_v2", numberOr(C.chartV2)}, {"coverage", C.report["composite"]["coverage"]}, {"excluded", excluded},
                                {"e1", e1Row(O.entropy, C.entropy)},
                                {"population", JsonObject{{"vs_O", population(cNotes.value(), C.report, oNotes.value(), O.report, *dialect)}}}};
    out["goal"] = JsonObject{{"threshold", kGoal}, {"needed_points", numberOr(needed)}};
    out["status"] = W.empty() ? "no_witness" : anyPassing ? "passing_witness" : "no_passing_witness";
    out["status_basis"] = "heuristic";
    out["proven_bound"] = JsonObject{{"value", "none"},
        {"reason", "no bound over every authorised route (including decision-171 population changes) is computed; a search that "
                   "finds no passing witness bounds nothing"}};
    Json blockedBy = Json::object();
    std::string top;
    std::int64_t most = 0;
    for (const auto& g : guardOrder()) {
        blockedBy[g] = blocked[g];
        if (blocked[g] > most) { most = blocked[g]; top = g; }
    }
    out["blocked_by"] = std::move(blockedBy);
    out["top_unresolved_guard"] = (!W.empty() && !anyPassing && !top.empty()) ? Json(top) : Json("none");
    if (bestWitness) {
        const auto& b = W[*bestWitness];
        const auto gain = [&](const std::optional<double>& ref) { return ref ? Json(*b.chart - *ref) : Json("unknown"); };
        const auto above = [&](const std::optional<double>& ref) { return ref ? Json(*b.chart - *ref > kGainFloor) : Json("unknown"); };
        const std::optional<double> parentChart = P ? P->chart : std::nullopt;
        out["best_witness"] = JsonObject{{"found", true}, {"id", b.id}, {"chart", *b.chart}, {"chart_v2", numberOr(b.chartV2)},
                                         {"raw_v1_above_0_90", *b.chart > kGoal}, {"gap_from_best_points", std::max(0.0, 100.0 * kGoal - 100.0 * *b.chart)},
                                         {"gain_vs_O", gain(O.chart)}, {"gain_vs_O_above_1e-9", above(O.chart)},
                                         {"gain_vs_parent", gain(parentChart)}, {"gain_vs_parent_above_1e-9", above(parentChart)}};
    } else {
        out["best_witness"] = JsonObject{{"found", false}};
    }
    out["ceilings"] = std::move(ceilings);
    out["terms"] = std::move(termRows);
    out["witnesses"] = std::move(witnessRows);
    return out;
}

Json headroomInputSchema() {
    return Json::parse(R"js({"type":"object","additionalProperties":false,"required":["original","current","dialect","weights"],
      "properties":{"original":{"type":"string","minLength":1,"maxLength":262144,"description":"original (O) MG Chart text"},
      "current":{"type":"string","minLength":1,"maxLength":262144,"description":"the title's current MG Chart text"},
      "parent":{"type":"string","minLength":1,"maxLength":262144,"description":"optional parent MG Chart text (gains and E1)"},
      "dialect":{"type":"string","enum":["industrial","funk"],"maxLength":10,"description":"chart dialect"},
      "weights":{"type":"string","minLength":1,"maxLength":128,"description":"explicit composite profile"},
      "lead_lane":{"type":"string","minLength":1,"maxLength":32,"description":"use this sounding pitched lane alone for melody metrics, e.g. EP"},
      "witnesses":{"type":"array","maxItems":32,"description":"witness charts (earlier steps or experiments), each with its optional acceptance verdict",
      "items":{"type":"object","additionalProperties":false,"required":["id","source"],"properties":{
      "id":{"type":"string","minLength":1,"maxLength":80},"source":{"type":"string","minLength":1,"maxLength":262144},
      "verdict":{"type":"string","minLength":2,"maxLength":1048576,"description":"the JSON text of the witness's mg.accept.verdict/1 from accept.py; bound by hashes.final.source"}}}}}})js").value();
}

Json headroomOutputSchema() {
    return Json::parse(R"js({"type":"object","additionalProperties":false,
      "required":["schema","use","dialect","weights","lead_lane","interpretation","chart_v2_assumptions","guard_rules","original","parent","current","goal","status","status_basis","proven_bound","blocked_by","top_unresolved_guard","best_witness","ceilings","terms","witnesses"],
      "properties":{"schema":{"type":"string","enum":["mg.chart.headroom/1"]},"use":{"type":"string"},"dialect":{"type":"string","enum":["industrial","funk"]},
      "weights":{"type":"string"},"lead_lane":{"type":"string"},"interpretation":{"type":"string"},"chart_v2_assumptions":{"type":"string"},
      "guard_rules":{"type":"object"},"original":{"type":"object"},"parent":{"type":"object","properties":{"given":{"type":"boolean"}}},"current":{"type":"object"},"goal":{"type":"object"},
      "status":{"type":"string","enum":["passing_witness","no_passing_witness","no_witness"]},"status_basis":{"type":"string","enum":["heuristic"]},
      "proven_bound":{"type":"object"},"blocked_by":{"type":"object"},"top_unresolved_guard":{"type":"string"},"best_witness":{"type":"object","properties":{"found":{"type":"boolean"}}},
      "ceilings":{"type":"array","items":{"type":"object","properties":{"id":{"type":"string"},"bound_class":{"type":"string","enum":["conditional"]}}}},
      "terms":{"type":"array","items":{"type":"object","properties":{"term":{"type":"string"}}}},
      "witnesses":{"type":"array","items":{"type":"object","properties":{"id":{"type":"string"},"passing":{"type":"boolean"},"first_unresolved_guard":{"type":"string"}}}}}})js").value();
}

}  // namespace mg::chart
