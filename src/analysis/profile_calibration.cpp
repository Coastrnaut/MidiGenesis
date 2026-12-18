// MG-3683: the industrial weight profile v2 and its calibration; see the header.
#include "midigenesis/analysis/profile_calibration.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <utility>

#include "midigenesis/analysis/chart_analysis.h"
#include "midigenesis/analysis/lead_map.h"
#include "midigenesis/core/project.h"

namespace mg::analysis {

namespace {

Error profileError(const std::string& why) { return Error{"score.unknown_profile", "industrial-v2 profile: " + why}; }
Error inputError(const std::string& why) { return Error{"profile_calibration.input", why}; }

bool digits3(const std::string& s) {
    return s.size() == 3 && std::all_of(s.begin(), s.end(), [](char c) { return c >= '0' && c <= '9'; });
}

Json distribution(std::vector<double> values) {
    std::stable_sort(values.begin(), values.end());
    if (values.empty()) return JsonObject{{"n", 0}};
    return JsonObject{{"n", static_cast<std::int64_t>(values.size())}, {"min", values.front()},
        {"q1", quantile(values, 0.25)}, {"median", quantile(values, 0.5)}, {"q3", quantile(values, 0.75)},
        {"max", values.back()}};
}

Json titles(const std::vector<std::string>& v) {
    Json a = Json::array();
    for (const auto& t : v) a.push(t);
    return a;
}

}  // namespace

double quantile(const std::vector<double>& sorted, double p) {
    const double h = (static_cast<double>(sorted.size()) - 1.0) * p;
    const auto lo = static_cast<std::size_t>(std::floor(h));
    if (lo + 1 >= sorted.size()) return sorted[lo];
    return sorted[lo] + (h - static_cast<double>(lo)) * (sorted[lo + 1] - sorted[lo]);
}

Split seededSplit(const std::vector<std::string>& all, const std::vector<std::string>& excluded, std::int64_t seed) {
    Split split;
    const std::set<std::string> skip(excluded.begin(), excluded.end());
    std::vector<std::pair<std::string, std::string>> keyed;
    for (const auto& t : all) {
        if (skip.count(t)) { split.excluded.push_back(t); continue; }
        keyed.emplace_back(sha256Hex(std::to_string(seed) + ":" + t), t);
    }
    std::stable_sort(keyed.begin(), keyed.end());
    const std::size_t half = (keyed.size() + 1) / 2;
    for (std::size_t i = 0; i < keyed.size(); ++i) (i < half ? split.calibrate : split.check).push_back(keyed[i].second);
    for (auto* v : {&split.calibrate, &split.check, &split.excluded}) std::stable_sort(v->begin(), v->end());
    return split;
}

Result<WeightProfile> readProfileDocument(std::string_view text) {
    auto parsed = Json::parse(text);
    if (!parsed.ok() || !parsed.value().isObject()) return profileError("not a JSON object");
    const Json& doc = parsed.value();
    if (doc["schema"].asString() != kWeightProfileSchema) return profileError("schema is not mg.weight_profile/1");
    if (!doc["version"].isString() || doc["version"].asString().empty()) return profileError("no version");
    if (!doc["terms"].isObject() || doc["terms"].asObject().empty()) return profileError("no terms");
    WeightProfile p;
    p.name = p.version = doc["version"].asString();
    p.basis = doc["basis"].isString() ? doc["basis"].asString() : std::string("calibrated");
    for (const auto& [id, t] : doc["terms"].asObject()) {
        for (const char* k : {"weight", "target", "tolerance", "scale"})
            if (!t[k].isNumber()) return profileError("term " + id + " has no " + k);
        if (t["weight"].asDouble() <= 0) return profileError("term " + id + " weight must be above 0");
        if (t["tolerance"].asDouble() < 0) return profileError("term " + id + " tolerance must not be negative");
        if (t["scale"].asDouble() <= 0) return profileError("term " + id + " scale must be above 0");
        p.weights[id] = t["weight"].asDouble();
        p.targets[id] = t["target"].asDouble();
        p.tolerances[id] = t["tolerance"].asDouble();
        p.scales[id] = t["scale"].asDouble();
    }
    return p;
}

Result<WeightProfile> industrialV2Profile() {
    static const Result<WeightProfile> loaded = []() -> Result<WeightProfile> {
        const auto text = embeddedResource(kIndustrialV2ResourceId);
        if (text.empty()) return profileError("the build carries no analysis.profile.industrial-v2 resource");
        auto p = readProfileDocument(text);
        if (!p.ok()) return p.error();
        auto value = std::move(p).take();
        value.sha256 = sha256Hex(text);
        return value;
    }();
    return loaded;
}

Result<CalibrationOutput> calibrateIndustrialProfile(const CalibrationInput& in) {
    std::set<std::string> seen;
    std::vector<std::string> names;
    std::map<std::string, const CalibrationTitle*> byTitle;
    for (const auto& t : in.titles) {
        if (!digits3(t.title)) return inputError("title '" + t.title + "' must be three digits");
        if (!seen.insert(t.title).second) return inputError("duplicate title " + t.title);
        names.push_back(t.title);
        byTitle[t.title] = &t;
    }
    std::vector<std::string> excluded;
    for (const auto& t : in.excluded) {
        if (!digits3(t)) return inputError("excluded title '" + t + "' must be three digits");
        if (seen.count(t)) excluded.push_back(t);
    }
    const auto split = seededSplit(names, excluded, in.seed);
    if (split.calibrate.empty() || split.check.empty()) return inputError("at least two titles must remain after exclusions");

    const auto base = weightProfileFor("industrial");
    if (!base.ok()) return base.error();
    auto leadMap = industrialLeadMap();
    if (!leadMap.ok()) return leadMap.error();

    // One analysis per included title: its metrics (unknown terms absent) and its v1 composite.
    struct Measured { std::map<std::string, double> metrics; std::optional<double> v1; std::string sha; std::string lead; };
    std::map<std::string, Measured> measured;
    for (const auto* half : {&split.calibrate, &split.check})
        for (const auto& title : *half) {
            const auto& text = byTitle.at(title)->chartText;
            auto report = chart::analyzeChart(text, chart::Dialect::Industrial,
                JsonObject{{"weights", "industrial"}, {"lead_title", title}});
            if (!report.ok()) return Error{report.error().code, "title " + title + ": " + report.error().message};
            Measured m;
            m.sha = sha256Hex(text);
            m.lead = report.value()["lead_map"]["label"].asString();
            for (const auto& [id, v] : report.value()["metrics"].asObject())
                if (v.isNumber()) m.metrics[id] = v.asDouble();
            const auto& c = report.value()["composite"]["value"];
            if (c.isNumber()) m.v1 = c.asDouble();
            measured[title] = std::move(m);
        }

    // Per term of v1's positive-weight terms: statistics on the calibration half.
    Json termStats = Json::object(), excludedTerms = Json::object();
    std::vector<std::pair<std::string, std::vector<double>>> kept;
    for (const auto& [id, w] : base.value().weights) {
        if (w <= 0) continue;
        std::vector<double> values;
        for (const auto& t : split.calibrate)
            if (auto it = measured[t].metrics.find(id); it != measured[t].metrics.end()) values.push_back(it->second);
        std::stable_sort(values.begin(), values.end());
        const auto known = static_cast<std::int64_t>(values.size());
        const auto unknown = static_cast<std::int64_t>(split.calibrate.size()) - known;
        const bool keep = known > 0 && unknown * 2 <= static_cast<std::int64_t>(split.calibrate.size());
        Json row = JsonObject{{"known", known}, {"unknown", unknown}, {"kept", keep}};
        if (known > 0) {
            const double q1 = quantile(values, 0.25), q3 = quantile(values, 0.75);
            row["q1"] = q1;
            row["median"] = quantile(values, 0.5);
            row["q3"] = q3;
            row["iqr"] = q3 - q1;
        }
        termStats[id] = row;
        if (keep) kept.emplace_back(id, std::move(values));
        else excludedTerms[id] = JsonObject{{"known", known}, {"unknown", unknown}};
    }
    if (kept.empty()) return inputError("no term is known on at least half of the calibration split");

    WeightProfile v2;
    v2.name = v2.version = kIndustrialV2Profile;
    Json terms = Json::object();
    const double weight = 1.0 / static_cast<double>(kept.size());
    for (const auto& [id, values] : kept) {
        const double median = quantile(values, 0.5), iqr = quantile(values, 0.75) - quantile(values, 0.25);
        const double scale = std::max(iqr, kBandScaleFloor);
        v2.weights[id] = weight;
        v2.targets[id] = median;
        v2.tolerances[id] = iqr / 2;
        v2.scales[id] = scale;
        terms[id] = JsonObject{{"weight", weight}, {"target", median}, {"tolerance", iqr / 2}, {"scale", scale},
            {"iqr", iqr}, {"scale_floored", iqr < kBandScaleFloor}, {"origin", kTypicalityOrigin}};
    }
    const std::string basis = "calibrated:industrial-v2 (" + std::string(kTypicalityOrigin) + "; research Q46; seed " +
                              std::to_string(in.seed) + ")";

    Json charts = Json::array();
    for (const auto& t : names) charts.push(JsonObject{{"title", t}, {"sha256", sha256Hex(byTitle.at(t)->chartText)}});
    CalibrationOutput out;
    out.profile = JsonObject{{"schema", kWeightProfileSchema}, {"version", kIndustrialV2Profile}, {"base", "industrial"},
        {"dialect", "industrial"}, {"basis", basis}, {"seed", in.seed}, {"terms", terms}, {"excluded_terms", excludedTerms},
        {"split", JsonObject{{"calibrate", titles(split.calibrate)}, {"check", titles(split.check)},
                             {"excluded", titles(split.excluded)}}},
        {"inputs", JsonObject{{"list_sha256", in.listSha256}, {"charts", charts}, {"lead_map_sha256", leadMap.value().sha256},
                              {"format_sha256", in.formatSha256 ? Json(*in.formatSha256) : Json()},
                              {"format_note", "The industrial FORMAT document states chart syntax only, no style value for any scored term: every target is typicality."},
                              {"keymap", "kit.keymap.industrial-full5 (primary kit; no CHART term reads it)"}}},
        {"rule", "fit = clamp(1 - max(0, |value - target| - tolerance) / scale, 0, 1); tolerance = IQR/2; scale = max(IQR, 0.01); equal weights; type-7 quantiles on the calibration split"},
        {"note", "Freeze: research signs this file's sha256; any change makes a new version. 90 is a convention for industrial."}};

    std::string splitText = "title\thalf\n";
    std::map<std::string, std::string> halves;
    for (const auto& t : split.calibrate) halves[t] = "calibrate";
    for (const auto& t : split.check) halves[t] = "check";
    for (const auto& t : split.excluded) halves[t] = "excluded";
    for (const auto& [t, h] : halves) splitText += t + "\t" + h + "\n";
    out.split = std::move(splitText);

    std::vector<double> v1s, v2s;
    std::int64_t partial = 0;
    Json checkRows = Json::array();
    for (const auto& t : split.check) {
        const auto& m = measured[t];
        std::vector<MetricResult> metrics;
        for (const auto& [id, v] : m.metrics) metrics.push_back(MetricResult{id, MetricCategory::Melody, v, 1.0, false, {}});
        const auto c2 = compositeScore(metrics, v2);
        const std::optional<double> v2v = c2.coverage > 0 ? std::optional<double>(c2.score) : std::nullopt;
        const bool complete = v2v && c2.excluded.empty();  // amendment 002 FR-022: only complete values enter quantiles
        if (m.v1) v1s.push_back(*m.v1);
        if (complete) v2s.push_back(*v2v);
        else ++partial;
        checkRows.push(JsonObject{{"title", t}, {"lead", m.lead}, {"v1", m.v1 ? Json(*m.v1) : Json("unknown")},
            {"v2", v2v ? Json(*v2v) : Json("unknown")}, {"v2_coverage", c2.coverage}, {"complete", complete},
            {"v2_state", complete ? "complete" : "v2 partial (lead unknown)"},
            {"pass_mark", Json()}});  // filled below, once the complete-only q1 is known
    }
    if (!v2s.empty()) {  // FR-023: the floor is this report's check-half q1 over complete titles
        std::stable_sort(v2s.begin(), v2s.end());
        V2Floor floor{quantile(v2s, 0.25), ""};
        std::size_t i = 0;
        for (const auto& t : split.check) {
            (void)t;
            Json& row = checkRows.mutArray()[i++];
            row["pass_mark"] = v2PassMark(row["v2"].isNumber() ? row["v2"].asDouble() : 0.0, row["complete"].asBool(), floor);
        }
    }
    out.report = JsonObject{{"schema", kProfileCalibrationSchema}, {"profile_version", kIndustrialV2Profile},
        {"seed", in.seed},
        {"counts", JsonObject{{"listed", static_cast<std::int64_t>(names.size())},
                              {"calibrate", static_cast<std::int64_t>(split.calibrate.size())},
                              {"check", static_cast<std::int64_t>(split.check.size())},
                              {"excluded", static_cast<std::int64_t>(split.excluded.size())}}},
        {"terms", termStats}, {"check", JsonObject{{"v1", distribution(v1s)}, {"v2", distribution(v2s)}, {"titles", checkRows}}},
        {"convention", "90 for industrial is a convention only; any pass mark is predeclared (research Q46 step 6)."},
        {"partial", JsonObject{{"check_titles", partial},
            {"rule", "MG-3683 amendment 002: a v2 composite with an unknown term (lead unknown) is partial: reported, kept out "
                     "of the v2 quantiles and never compared with a pass mark"}}},
        {"pass_mark_rule", "relative floor min(O v2, check.v2.q1) where q1 is over complete check titles of this report, "
                           "from a complete O only; an incomplete O has no pass mark (reported here per row; accept.py does not apply it)"},
        {"gate", "The gameability gate (R7 C1-C8) and the freeze signature are research's, on this profile's sha256."}};
    return out;
}

Result<V2Floor> v2FloorFromReport(std::string_view reportText) {
    auto doc = Json::parse(reportText);
    if (!doc.ok() || doc.value()["schema"].asString() != kProfileCalibrationSchema || !doc.value().contains("partial") ||
        !doc.value()["check"]["v2"]["q1"].isNumber())
        return Error{"profile_calibration.floor", "not an amendment-002 mg.profile_calibration/1 report with check.v2.q1"};
    return V2Floor{doc.value()["check"]["v2"]["q1"].asDouble(), sha256Hex(std::string(reportText))};
}

Json v2PassMark(double originalValue, bool originalComplete, const V2Floor& floor) {
    if (!originalComplete) return Json(kNoPassMark);
    Json mark = JsonObject{{"mark", std::min(originalValue, floor.q1)}, {"floor", floor.q1}};
    if (!floor.reportSha256.empty()) mark["report_sha256"] = floor.reportSha256;
    return mark;
}

}  // namespace mg::analysis
