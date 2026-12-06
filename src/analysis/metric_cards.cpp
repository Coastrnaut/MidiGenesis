// MG-733 (R6-147): full metric documentation cards (see include/midigenesis/analysis/metric_cards.h).
#include "midigenesis/analysis/metric_cards.h"

#include <algorithm>
#include <cctype>
#include <set>
#include <sstream>

#include "midigenesis/core/project.h"

namespace mg::analysis {

namespace {

constexpr const char* kCardSchema = "midigenesis.r6.metric_card.v1";
const std::set<std::string> kRelationWords = {"holds", "fails"};
const std::set<std::string> kSupportWords = {"supported", "not_supported", "undetermined"};

Result<CardResults> refuse(const std::string& file, const std::string& what) {
    return Result<CardResults>::fail("metric_cards.results", file + ": " + what);
}

bool isHex64(const std::string& s) {
    if (s.size() != 64) return false;
    for (char c : s)
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
    return true;
}

std::string unknownKey(const Json& obj, const std::set<std::string>& allowed) {
    for (const auto& [k, v] : obj.asObject())
        if (!allowed.count(k)) return k;
    return {};
}

// known_groups / monotonicity: {verdict, estimate?, interval?}. Empty string = valid.
std::string readSupport(const Json& j, const CardCitation& cite, CardVerdict& out) {
    if (!j.isObject()) return "is not an object";
    if (auto k = unknownKey(j, {"verdict", "estimate", "interval"}); !k.empty()) return "unknown key '" + k + "'";
    const std::string v = j["verdict"].asString();
    if (!kSupportWords.count(v)) return "verdict '" + v + "' is not supported, not_supported or undetermined";
    CardVerdict r;
    r.verdict = v;
    if (j.contains("estimate")) {
        if (!j["estimate"].isNumber()) return "estimate is not a number";
        r.estimate = j["estimate"].asDouble();
    }
    if (j.contains("interval")) {
        const Json& iv = j["interval"];
        if (!iv.isArray() || iv.size() != 2 || !iv.asArray()[0].isNumber() || !iv.asArray()[1].isNumber())
            return "interval is not two numbers";
        const double lo = iv.asArray()[0].asDouble(), hi = iv.asArray()[1].asDouble();
        if (lo > hi) return "interval bounds are reversed";
        r.interval = std::make_pair(lo, hi);
    }
    r.citation = cite;
    out = r;
    return {};
}

Json citationJson(const CardCitation& c) {
    Json j = Json::object();
    j["file"] = c.file;
    j["sha256"] = c.sha256;
    j["entry_hash"] = c.entryHash;
    return j;
}

Json verdictJson(const CardVerdict& v) {
    Json j = Json::object();
    j["verdict"] = v.verdict;
    if (v.estimate) j["estimate"] = *v.estimate;
    if (v.interval) {
        Json iv = Json::array();
        iv.push(v.interval->first);
        iv.push(v.interval->second);
        j["interval"] = iv;
    }
    if (v.citation) j["citation"] = citationJson(*v.citation);
    return j;
}

const MetricCardResults& resultsOf(const CardResults& r, const std::string& id) {
    static const MetricCardResults none;
    auto it = r.byMetric.find(id);
    return it == r.byMetric.end() ? none : it->second;
}

CardVerdict relationVerdict(const MetricCardResults& r, const std::string& key) {
    auto it = r.relations.find(key);
    return it == r.relations.end() ? CardVerdict{} : it->second;
}

// One Markdown table cell: no pipe or line break breaks the row.
std::string cell(const std::string& s) {
    std::string o;
    for (char c : s) {
        if (c == '|') o += "\\|";
        else if (c == '\n' || c == '\r') o += ' ';
        else o += c;
    }
    return o.empty() ? "-" : o;
}

std::string num(double d) { return Json(d).dump(); }

std::string citeText(const std::optional<CardCitation>& c) {
    if (!c) return "-";
    return "`" + c->file + "` (sha256 `" + c->sha256 + "`, entry `" + c->entryHash + "`)";
}

std::string verdictText(const CardVerdict& v) {
    std::string s = v.verdict;
    if (v.estimate) s += ", estimate " + num(*v.estimate);
    if (v.interval) s += ", interval [" + num(v.interval->first) + ", " + num(v.interval->second) + "]";
    return s;
}

std::string redundancyText(const CardRedundancy& r) {
    if (!r.reported) return kUntested;
    std::string s = "cluster " + r.cluster;
    if (!r.partners.empty()) {
        s += "; partners";
        for (std::size_t i = 0; i < r.partners.size(); ++i)
            s += (i ? ", " : " ") + r.partners[i].metric + " (rho " + num(r.partners[i].rho) + ")";
    }
    return s;
}

}  // namespace

Result<CardResults> parseCardResults(const std::vector<CardResultInput>& inputs) {
    CardResults out;
    std::set<std::string> sourced;  // "<metric>/<field>" already given by an earlier file
    for (const auto& in : inputs) {
        const std::string& f = in.path;
        auto parsed = Json::parse(in.bytes);
        if (!parsed.ok()) return refuse(f, "not JSON (" + parsed.error().message + ")");
        const Json& doc = parsed.value();
        if (!doc.isObject()) return refuse(f, "not a JSON object");
        if (auto k = unknownKey(doc, {"schema", "entry", "entry_hash", "metrics"}); !k.empty()) return refuse(f, "unknown key '" + k + "'");
        if (doc["schema"].asString() != kMetricCardResultsSchema)
            return refuse(f, std::string("schema is not ") + kMetricCardResultsSchema);
        if (!doc["entry"].isString() || doc["entry"].asString().empty()) return refuse(f, "missing entry");
        if (!doc["entry_hash"].isString()) return refuse(f, "missing entry_hash (every result must cite its entry hash)");
        const std::string entryHash = doc["entry_hash"].asString();
        if (!isHex64(entryHash)) return refuse(f, "entry_hash is not 64 lowercase hex digits");
        if (!doc["metrics"].isArray()) return refuse(f, "metrics is not an array");
        const CardCitation cite{f, sha256Hex(in.bytes), entryHash};
        std::set<std::string> seen;
        for (const Json& row : doc["metrics"].asArray()) {
            if (!row.isObject()) return refuse(f, "a metrics item is not an object");
            const std::string id = row["metric"].asString();
            if (!findMetricSpec(id)) return refuse(f, "metric '" + id + "' is not registered");
            if (!seen.insert(id).second) return refuse(f, "metric '" + id + "' is listed more than once");
            if (auto k = unknownKey(row, {"metric", "relations", "known_groups", "monotonicity", "redundancy"}); !k.empty())
                return refuse(f, id + ": unknown key '" + k + "'");
            MetricCardResults& r = out.byMetric[id];
            auto claim = [&](const std::string& field) { return sourced.insert(id + "/" + field).second; };
            if (row.contains("relations")) {
                const Json& rel = row["relations"];
                if (!rel.isObject()) return refuse(f, id + ": relations is not an object");
                const auto& keys = metricRelationKeys();
                for (const auto& [key, v] : rel.asObject()) {
                    if (std::find(keys.begin(), keys.end(), key) == keys.end()) return refuse(f, id + ": unknown relation '" + key + "'");
                    if (!v.isString() || !kRelationWords.count(v.asString()))
                        return refuse(f, id + "/" + key + ": verdict '" + v.asString() + "' is not holds or fails");
                    if (!claim("relations/" + key)) return refuse(f, id + "/" + key + ": a second source for one field");
                    CardVerdict cv;
                    cv.verdict = v.asString();
                    cv.citation = cite;
                    r.relations[key] = cv;
                }
            }
            for (const auto& [field, target] : {std::pair<const char*, CardVerdict*>{"known_groups", &r.knownGroups}, {"monotonicity", &r.monotonicity}}) {
                if (!row.contains(field)) continue;
                if (auto why = readSupport(row[field], cite, *target); !why.empty()) return refuse(f, id + "/" + field + ": " + why);
                if (!claim(field)) return refuse(f, id + "/" + field + ": a second source for one field");
            }
            if (row.contains("redundancy")) {
                const Json& red = row["redundancy"];
                if (!red.isObject()) return refuse(f, id + "/redundancy: is not an object");
                if (auto k = unknownKey(red, {"cluster", "partners"}); !k.empty()) return refuse(f, id + "/redundancy: unknown key '" + k + "'");
                if (!red["cluster"].isString() || red["cluster"].asString().empty()) return refuse(f, id + "/redundancy: missing cluster");
                if (!red["partners"].isArray()) return refuse(f, id + "/redundancy: partners is not an array");
                CardRedundancy cr;
                cr.reported = true;
                cr.cluster = red["cluster"].asString();
                for (const Json& p : red["partners"].asArray()) {
                    if (!p.isObject()) return refuse(f, id + "/redundancy: a partner is not an object");
                    const std::string pm = p["metric"].asString();
                    if (!findMetricSpec(pm) || pm == id)
                        return refuse(f, id + "/redundancy: partner '" + pm + "' is not another registered metric");
                    if (!p["rho"].isNumber() || p["rho"].asDouble() < -1.0 || p["rho"].asDouble() > 1.0)
                        return refuse(f, id + "/redundancy: partner '" + pm + "' rho is not a number in [-1, 1]");
                    cr.partners.push_back({pm, p["rho"].asDouble()});
                }
                cr.citation = cite;
                if (!claim("redundancy")) return refuse(f, id + "/redundancy: a second source for one field");
                r.redundancy = cr;
            }
        }
    }
    return out;
}

Json metricCardFullJson(const MetricSpec& m, const CardResults& results) {
    Json j = Json::object();
    j["schema"] = kCardSchema;
    j["id"] = m.id;
    j["family"] = m.family;
    j["kind"] = kindName(m.kind);
    j["card"] = metricCardJson(m.card);
    j["relations"] = metricRelationsJson(m.card);
    Json def = Json::object();
    def["formula"] = m.formula;
    def["units"] = m.units;
    def["scope"] = m.scope;
    def["direction"] = m.direction;
    def["unknown_when"] = m.unknownWhen;
    def["source"] = m.source;
    j["definition"] = def;
    const MetricCardResults& r = resultsOf(results, m.id);
    Json res = Json::object();
    Json rel = Json::object();
    for (const auto& key : metricRelationKeys()) rel[key] = verdictJson(relationVerdict(r, key));
    res["relations"] = rel;
    res["known_groups"] = verdictJson(r.knownGroups);
    res["monotonicity"] = verdictJson(r.monotonicity);
    Json red = Json::object();
    if (!r.redundancy.reported) {
        red["verdict"] = kUntested;
    } else {
        red["verdict"] = "reported";
        red["cluster"] = r.redundancy.cluster;
        Json ps = Json::array();
        for (const auto& p : r.redundancy.partners) {
            Json pj = Json::object();
            pj["metric"] = p.metric;
            pj["rho"] = p.rho;
            ps.push(pj);
        }
        red["partners"] = ps;
        red["citation"] = citationJson(*r.redundancy.citation);
    }
    res["redundancy"] = red;
    j["results"] = res;
    return j;
}

std::string metricCardPageName(const std::string& id) { return id + ".md"; }

std::string metricCardMarkdown(const MetricSpec& m, const CardResults& results) {
    const MetricCardResults& r = resultsOf(results, m.id);
    std::ostringstream o;
    o << "# Metric card: `" << m.id << "`\n\n"
      << "Generated (MG-733) by `midigenesis_ws studio metrics card --all --markdown <folder>` from the metric registry"
         " and the cited result files. Interpretation: " << m.card.interpretation << " (the value describes the music, it does not"
         " rate it)."
         " A result reads `untested` until a cited result file supports it.\n\n"
      << "## Definition\n\n| field | value |\n|---|---|\n"
      << "| family | " << cell(m.family) << " |\n"
      << "| kind | " << cell(kindName(m.kind)) << " |\n"
      << "| formula | " << cell(m.formula) << " |\n"
      << "| units | " << cell(m.units) << " |\n"
      << "| scope | " << cell(m.scope) << " |\n"
      << "| direction | " << cell(m.direction) << " |\n"
      << "| unknown when | " << cell(m.unknownWhen) << " |\n"
      << "| source | " << cell(m.source) << " |\n\n"
      << "## Validity record\n\n| field | value |\n|---|---|\n"
      << "| construct | " << cell(m.card.construct) << " |\n"
      << "| evidence status | " << cell(evidenceStatusName(m.card.status)) << " |\n"
      << "| reference | " << cell(m.card.reference) << " |\n"
      << "| known failure modes | " << cell(m.card.failureModes) << " |\n"
      << "| interpretation | " << cell(m.card.interpretation) << " |\n\n"
      << "## Relations (declared before testing; verdict from a cited result)\n\n"
      << "| relation | declared | map | tolerance | reason | verdict | citation |\n|---|---|---|---|---|---|---|\n";
    for (const auto& d : m.card.relations) {
        const CardVerdict v = relationVerdict(r, d.relation);
        o << "| " << d.relation << " | " << cell(d.kind) << " | " << cell(d.map) << " | " << num(d.tolerance) << " | " << cell(d.reason) << " | "
          << v.verdict << " | " << citeText(v.citation) << " |\n";
    }
    o << "\n## Results\n\n| field | result | citation |\n|---|---|---|\n"
      << "| known-groups sensitivity | " << verdictText(r.knownGroups) << " | " << citeText(r.knownGroups.citation) << " |\n"
      << "| monotonicity | " << verdictText(r.monotonicity) << " | " << citeText(r.monotonicity.citation) << " |\n"
      << "| redundancy | " << cell(redundancyText(r.redundancy)) << " | " << citeText(r.redundancy.citation) << " |\n";
    return o.str();
}

std::string metricCardsIndexMarkdown(const CardResults& results) {
    std::ostringstream o;
    const auto& reg = metricRegistry();
    o << "# Metric cards (MG-733, R6-147)\n\n"
      << "Generated by `midigenesis_ws studio metrics card --all --markdown <folder>` (or `mg_core_tests r6_metric_cards_check"
         " --write <repo root>`); `core.r6_metric_cards` fails when these pages differ from a fresh rendering without"
         " result files. One page per registered metric: definition, validity record, declared relations and results."
         " Metric values are diagnostic, not quality. A result reads `untested` until a cited result file (path, file"
         " sha256, entry hash) supports it.\n\n"
      << "Registered metrics: " << reg.size() << ".\n\n"
      << "| metric | family | evidence status | relations holds / fails / untested | known groups | monotonicity | redundancy |\n"
      << "|---|---|---|---|---|---|---|\n";
    for (const auto& m : reg) {
        const MetricCardResults& r = resultsOf(results, m.id);
        int holds = 0, fails = 0, untested = 0;
        for (const auto& key : metricRelationKeys()) {
            const std::string v = relationVerdict(r, key).verdict;
            (v == "holds" ? holds : v == "fails" ? fails : untested)++;
        }
        o << "| [`" << m.id << "`](" << metricCardPageName(m.id) << ") | " << cell(m.family) << " | " << evidenceStatusName(m.card.status) << " | "
          << holds << " / " << fails << " / " << untested << " | " << r.knownGroups.verdict << " | " << r.monotonicity.verdict << " | "
          << (r.redundancy.reported ? "cluster " + cell(r.redundancy.cluster) : std::string(kUntested)) << " |\n";
    }
    return o.str();
}

std::vector<std::string> qualityReadings(const std::string& text) {
    std::string t;
    t.reserve(text.size());
    for (char c : text) t += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    for (const char* neg : {"not a quality score", "not quality"}) {
        const std::string n(neg);
        for (std::size_t p = t.find(n); p != std::string::npos; p = t.find(n, p)) t.replace(p, n.size(), std::string(n.size(), ' '));
    }
    auto isWord = [](char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_'; };
    std::vector<std::string> found;
    for (const char* w : {"better", "worse", "good", "bad", "quality score", "higher quality", "lower quality"}) {
        const std::string s(w);
        for (std::size_t p = t.find(s); p != std::string::npos; p = t.find(s, p + 1)) {
            const bool left = p == 0 || !isWord(t[p - 1]);
            const bool right = p + s.size() >= t.size() || !isWord(t[p + s.size()]);
            if (left && right) {
                found.push_back(s);
                break;
            }
        }
    }
    return found;
}

}  // namespace mg::analysis
