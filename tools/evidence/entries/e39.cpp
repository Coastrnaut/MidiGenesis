// E39 specification curve over the final confirmatory primaries (MG-822, R6-128; migrated by MG-942, Round 7 M5): the
// analysis of scripts/experiments/e39/analysis.py up to the R7 rewrite, ported literally.
//
// A descriptive census with no studio call: the step list writes steps.json and calls `entry analyze --entry E39 --root
// <repository root>`. This file reads the two planted controls, the frozen multiplicity registry, every source's
// result.json, manifest.json and raw.json (sha256 checked against the manifest's raw_tables), validated_methods.json
// and family-table.json, all read-only under --root, builds one mg.multiverse.declaration/1 per primary and runs the
// specification curve of the stats port (MG-904), writes curves/<name>.json and .svg and frozen-beside.json, and
// returns the result the old script returned. Every absent field keeps the old fixed reason text or default (R2).
#include "canonjson.h"
#include "entry.h"
#include "pyjson.h"

#include "midigenesis/analysis/experiment_stats.h"

#include <cmath>
#include <optional>
#include <regex>

namespace mgevidence::entries {

namespace {

namespace xs = mg::xstats;
using mg::Json;

const Json kNull;

// dict.get(key) of a parsed value: null when the value is not an object or has no such key (never inserts).
const Json& get(const Json& o, const std::string& key) { return o.isObject() && o.contains(key) ? o[key] : kNull; }
bool truthy(const Json& v) {
    if (v.isNull()) return false;
    if (v.isBool()) return v.asBool();
    if (v.isInt()) return v.asInt() != 0;
    if (v.isNumber()) return v.asDouble() != 0.0;
    if (v.isString()) return !v.asString().empty();
    if (v.isArray() || v.isObject()) return v.size() > 0;
    return true;
}
// `x or {}` / `x or []`
const Json& orEmpty(const Json& v, const Json& empty) { return truthy(v) ? v : empty; }

std::vector<std::string> levelNames() { return {"aggregation", "zeros", "exclusions", "unknown", "test", "interval"}; }

Json levels() {
    Json l = Json::object();
    auto s = [](std::initializer_list<const char*> v) {
        Json a = Json::array();
        for (const char* x : v) a.push(Json(x));
        return a;
    };
    l["aggregation"] = s({"seed_mean", "seed_median", "first_seed"});
    l["zeros"] = s({"drop", "pratt"});
    l["exclusions"] = s({"as_registered", "failures_as_failures"});
    l["unknown"] = s({"exclude", "pessimistic", "incomparable"});
    l["test"] = s({"wilcoxon", "sign", "permutation"});
    l["interval"] = s({"percentile", "cluster_percentile"});
    return l;
}

Json notRepresentablePending() {
    Json o = Json::object();
    o["E32"] = Json(
        "no runner on main yet; the registered primary (per-song recall against 0.8, one-sided cluster-level t test) "
        "is a level against a fixed value, not a signed paired difference");
    return o;
}

Json substituteTest() {
    Json o = Json::object();
    o["E50"] = Json(
        "permutation is a substitute test level: its estimate (mean of the code means) is the source's estimand; the "
        "source's p is the cluster-mean t test; the label depends on the sign only");
    return o;
}

const char* const kZerosNote =
    "the frozen estimate and raw p are the source's (result.json, copied read-only to frozen-beside.json); "
    "the sources keep zero differences in the Hodges-Lehmann estimate and drop them in the Wilcoxon test, "
    "while MG-714 uses one zeros choice for both, so the preregistered specification (zeros pratt) "
    "reproduces the estimate and its p may differ from the source's; zero_differences counts them per "
    "primary";
const char* const kM2Note = "not covered: no label, counted as mixed under M-2";

std::vector<std::string> deviations() {
    return {
        "E39 D1: stats.py's validated dimension table (MG-714) had aggregation {seed_mean, seed_median} and interval "
        "{percentile, bca}; the entry freezes aggregation {seed mean, seed median, first seed only} and interval "
        "{percentile, cluster percentile}. MG-822 added first_seed and cluster_percentile with validation cases "
        "(governance.r6_multiverse); bca is not used. A cluster interval with fewer clusters than the validated minimum "
        "(validated_methods.json) is not estimable; the estimate, test and sign of that specification are unchanged.",
        "E39 D2: each source must store its per-unit raw table as results/E-NN/raw.json (mg.multiverse.raw/1 with the "
        "source's frozen level per dimension in `preregistered` and the non-applicable dimensions in `skipped`) and list its "
        "sha256 in manifest.json `raw_tables`; a source without one is not_run in E39 with the reason `no raw table`, and "
        "the result lists every such source.",
        "E39 D3: the Holm-adjusted p of R6-090 is shown beside each label in frozen-beside.json (read-only copy of "
        "family-table.json), not in result.json, whose runner check refuses any adjusted value.",
        "E39 D4: the seed rule 'one random.Random per cell, seeded from the cell id' is met by the validated curve's fixed "
        "seeds: every specification's bootstrap uses seed 20261203 and the stratified sample its own random.Random(20261203).",
        "E39 D5: the primary estimate is the median same-sign share over the labelled primaries (a descriptive summary; the "
        "per-primary shares and labels are the result) and the MDE is not applicable (census).",
    };
}

std::vector<Constant> constants() {
    return {
        {"CONTROLS", Json("tests/r6/e39/controls"), false},
        {"RESULTS", Json("docs/lab/engineering/rounds/round6/results"), false},
        {"REGISTRY", Json("scripts/experiments/multiplicity_registry.json"), false},
        {"VALIDATED", Json("scripts/experiments/validated_methods.json"), false},
        {"FAMILY_TABLE", Json("docs/lab/engineering/rounds/round6/evidence-release/family-table.json"), false},
        {"RESAMPLES", Json(std::int64_t{1999}), true},
        {"LEVELS", levels(), false},
        {"FAMILY", Json("C\\d\\d-R\\d+"), false},
        {"ZERO_SIGN", Json(1e-12), false},
        {"NOT_REPRESENTABLE_PENDING", notRepresentablePending(), false},
        {"SUBSTITUTE_TEST", substituteTest(), false},
        {"ZEROS_NOTE", Json(kZerosNote), false},
        {"M2_NOTE", Json(kM2Note), false},
        {"SAMPLE_LIMIT", Json(std::int64_t{512}), false},       // MG-714's value, reported (set by the stats port)
        {"SAMPLE_SEED", Json(std::int64_t{20261203}), false},   // MG-714's value, reported (set by the stats port)
    };
}

// read_json: the parsed file, or nullopt on a read or parse failure (OSError, ValueError).
std::optional<Json> readJson(const fs::path& p) {
    const auto bytes = readBytes(p);
    if (!bytes) return std::nullopt;
    auto doc = parseJson(*bytes);
    if (doc && doc->isNull()) return std::nullopt;  // a JSON null reads as None, like a failed read
    return doc;
}

bool finiteNumber(const Json& v) { return v.isNumber() && std::isfinite(v.asDouble()); }
int sign(double x) { return (x > 0) - (x < 0); }

// json.dumps(..., allow_nan=False) raises ValueError on a non-finite float.
void requireFinite(const Json& v) {
    if (v.isNumber() && !v.isInt() && !std::isfinite(v.asDouble()))
        throw AnalysisError("ValueError", "Out of range float values are not JSON compliant");
    if (v.isArray())
        for (const auto& x : v.asArray()) requireFinite(x);
    if (v.isObject())
        for (const auto& [k, x] : v.asObject()) requireFinite(x);
}

bool inList(const Json& list, const Json& v) {
    if (!list.isArray()) return false;
    for (const auto& x : list.asArray())
        if (x == v) return true;
    return false;
}

struct E39 {
    const EntryInput& in;
    EntryOutput& out;

    fs::path root(const std::string& constant) const { return in.root / pathFromUtf8(in.c(constant).asString()); }

    void writeBytesListed(const std::string& rel, const std::string& data) {
        const fs::path p = in.runDir / pathFromUtf8(rel);
        std::error_code ec;
        fs::create_directories(p.parent_path(), ec);
        if (!writeBytes(p, data)) throw EvidenceError(kExitIo, "entry.io.write", "cannot write " + rel);
        out.written[rel] = Json(xs::sha256Text(data));
    }

    // declaration(): (declaration, skipped dimensions) or (null, reason).
    std::pair<Json, Json> declaration(const std::string& entry, const std::string& key, const Json& raw,
                                      const std::string& rawSha, const Json& minClusters, std::string& reason) const {
        const Json& pre = get(raw, "preregistered");
        const Json skipped = raw.isObject() && raw.contains("skipped") ? raw["skipped"] : Json::array();
        if (!pre.isObject() || !skipped.isArray()) {
            reason = "raw table declares no preregistered levels";
            return {Json(), Json()};
        }
        const Json& lv = in.c("LEVELS");
        Json dims = Json::array();
        for (const auto& name : levelNames()) {
            const Json& options = lv[name];
            const Json& level = get(pre, name);
            Json d = Json::object();
            d["name"] = Json(name);
            if (inList(skipped, Json(name))) {
                const Json chosen = truthy(level) ? level : options.asArray()[0];
                d["options"] = Json(mg::JsonArray{chosen});
                d["preregistered"] = chosen;
            } else if (!inList(options, level)) {
                reason = "frozen level " + xs::pyReprJson(level) + " of " + name + " is not one of E39's levels";
                return {Json(), Json()};
            } else {
                d["options"] = options;
                d["preregistered"] = level;
            }
            dims.push(d);
        }
        if (truthy(get(raw, "reference"))) {
            Json d = Json::object();
            d["name"] = Json("reference");
            d["options"] = Json(mg::JsonArray{raw["reference"]});
            d["preregistered"] = raw["reference"];
            dims.push(d);
        }
        std::string primary = key;
        for (char& ch : primary)
            if (ch == '.') ch = '_';
        Json decl = Json::object();
        decl["schema"] = Json("mg.multiverse.declaration/1");
        decl["entry"] = Json(entry);
        decl["primary"] = Json(primary);
        decl["dimensions"] = dims;
        decl["resamples"] = in.c("RESAMPLES");
        decl["raw_sha256"] = Json(rawSha);
        if (truthy(minClusters)) decl["min_clusters"] = minClusters;
        if (raw.contains("failure_value")) decl["failure_value"] = raw["failure_value"];
        Json skippedOut = Json::array();
        for (const auto& name : levelNames())
            if (inList(skipped, Json(name))) skippedOut.push(Json(name));
        return {decl, skippedOut};
    }

    static std::string specClass(const Json& row, int want) {
        if (row["estimate"].isNull() || !truthy(row["significant"])) return "null";
        return sign(row["estimate"].asDouble()) == want ? "support" : "contrary";
    }

    static Json summarise(const Json& curve, const Json& skipped) {
        const Json& s = curve["summary"];
        const int want = sign(curve["frozen_estimate"].asDouble());
        const Json* pre = nullptr;
        for (const auto& r : curve["specifications"].asArray())
            if (truthy(r["preregistered"])) {
                pre = &r;
                break;
            }
        const std::string base = pre ? specClass(*pre, want) : "";
        std::vector<std::string> classes;
        for (const auto& r : curve["specifications"].asArray()) classes.push_back(specClass(r, want));
        Json o = Json::object();
        o["share"] = s["same_sign_share"];
        o["label"] = s["label"];
        o["n"] = s["n"];
        o["n_full"] = curve["n_full"];
        o["sampled"] = curve["sampled"];
        o["not_estimable_specifications"] = s["not_estimable"];
        o["significant_share"] = s["significant_share"];
        o["median_effect"] = s["median_effect"];
        o["effect_range"] = s["effect_range"];
        o["most_influential_dimension"] = s["most_influential_dimension"];
        if (pre) {
            std::int64_t changes = 0;
            for (const auto& c : classes) changes += c != base;
            o["label_changes"] = Json(changes);
        } else {
            o["label_changes"] = Json();
        }
        Json counts = Json::object();
        for (const char* k : {"support", "null", "contrary"}) {
            std::int64_t n = 0;
            for (const auto& c : classes) n += c == k;
            counts[k] = Json(n);
        }
        o["classes"] = counts;
        o["skipped_dimensions"] = skipped;
        return o;
    }

    // zero_differences (chore C29): units kept with zeros kept minus units kept with zeros dropped, under the
    // preregistered specification.
    static Json zeroDifferences(const Json& decl, const Json& rows) {
        Json pre = xs::multiversePreregistered(decl, rows);
        std::int64_t kept[2];
        int i = 0;
        for (const char* z : {"pratt", "drop"}) {
            Json opt = pre;
            opt["zeros"] = Json(z);
            opt["test"] = Json("sign");
            opt["interval"] = Json("percentile");
            kept[i++] = xs::analyseSpecificationRow(rows, opt, decl, 1)["n_units"].asInt();
        }
        return Json(kept[0] - kept[1]);
    }

    // analyse(): (summary, "") or (null, reason) for one primary or control; writes curves/<name>.json and .svg.
    Json analyse(const std::string& entry, const std::string& key, const Json& raw, const std::string& rawSha,
                 const Json& frozen, const Json& minClusters, std::string& reason) {
        auto [decl, info] = declaration(entry, key, raw, rawSha, minClusters, reason);
        if (decl.isNull()) return Json();
        const Json& rows = get(raw, "rows");
        const auto problems = xs::validateMultiverse(decl, rows);
        if (!problems.empty()) {
            reason = "raw table invalid: ";
            for (std::size_t i = 0; i < problems.size(); ++i) reason += (i ? "; " : "") + problems[i];
            return Json();
        }
        const Json zeros = zeroDifferences(decl, rows);  // chore C20: counted before the sign-zero branch
        if (!frozen.isNumber()) throw AnalysisError("TypeError", "bad operand type for abs(): '" +
                                                                     std::string(frozen.isNull() ? "NoneType" : "str") + "'");
        const double zeroSign = in.c("ZERO_SIGN").asDouble();
        if (std::fabs(frozen.asDouble()) <= zeroSign) {
            Json s = Json::object();
            s["share"] = Json();
            s["label"] = Json("not_estimable");
            s["reason"] = Json("frozen estimate within " + xs::pyFormatG(zeroSign) + " of zero (sign zero)");
            s["skipped_dimensions"] = info;
            s["zero_differences"] = zeros;
            return s;
        }
        const Json curve = xs::specificationCurve(decl, rows, frozen, "result.json");
        requireFinite(curve);
        writeBytesListed("curves/" + entry + ".json", pyDumps(curve, 1) + "\n");
        writeBytesListed("curves/" + entry + ".svg", xs::curveSvg(curve));
        Json summ = summarise(curve, info);
        summ["zero_differences"] = zeros;
        const Json& sub = in.c("SUBSTITUTE_TEST");
        if (sub.contains(entry)) summ["substitute_test_level"] = sub[entry];
        return summ;
    }

    // primaries(): [(entry, key)] of every member of a claim-reason family, in family then member order.
    std::vector<std::pair<std::string, std::string>> primaries() const {
        const auto reg = readJson(root("REGISTRY"));
        std::vector<std::pair<std::string, std::string>> outList;
        const Json regDoc = reg ? *reg : Json::object();
        const Json& fams = get(regDoc, "families");
        if (!truthy(fams) || !fams.isObject()) return outList;
        const std::regex family(in.c("FAMILY").asString());
        for (const auto& [fam, row] : fams.asObject()) {  // sorted(items()): mg::Json objects are sorted maps
            if (!std::regex_match(fam, family)) continue;
            const Json& members = get(row, "members");
            if (!members.isArray()) continue;
            for (const auto& k : members.asArray()) {
                const std::string key = k.asString();
                bool seen = false;
                for (const auto& p : outList) seen = seen || p.second == key;
                if (!seen) outList.push_back({key.substr(0, key.find('.')), key});
            }
        }
        return outList;
    }

    struct Source {
        Json raw;
        std::string sha;
        Json est, outcome, pRaw;
    };

    // source(): the source's raw table and frozen values, or nullopt with the reason.
    std::optional<Source> source(const std::string& entry, std::string& why) const {
        const fs::path folder = root("RESULTS") / pathFromUtf8("E-" + entry.substr(1));
        const auto res = readJson(folder / "result.json");
        const auto man = readJson(folder / "manifest.json");
        const Json empty = Json::object();
        Json whyJ = get(orEmpty(get(man ? *man : empty, "raw_tables"), empty), "not_representable");
        if (whyJ.isNull() && (!res || !man)) {
            const Json& pending = in.c("NOT_REPRESENTABLE_PENDING");
            if (pending.contains(entry)) whyJ = pending[entry];
        }
        if (truthy(whyJ)) {
            why = "not representable: " + xs::pyStr(whyJ) + " (" + kM2Note + ")";
            return std::nullopt;
        }
        if (!res || !man) {
            why = "no recorded run (result.json and manifest.json)";
            return std::nullopt;
        }
        const Json& outcome = get(*res, "outcome");
        const Json& primary = orEmpty(get(*res, "primary"), empty);
        const Json& est = get(primary, "estimate");
        if (outcome.isNull() || (outcome.isString() && (outcome.asString() == "not_run" || outcome.asString() == "not_estimable"))) {
            why = "frozen outcome " + xs::pyStr(outcome) + " (no sign to agree with)";
            return std::nullopt;
        }
        if (!finiteNumber(est)) {
            why = "frozen result has no numeric primary estimate";
            return std::nullopt;
        }
        const fs::path rawPath = folder / "raw.json";
        const Json& want = get(orEmpty(get(*man, "raw_tables"), empty), "raw.json");
        std::error_code ec;
        if (!fs::is_regular_file(rawPath, ec)) {
            why = "no raw table";
            return std::nullopt;
        }
        if (!truthy(want)) {
            why = "raw table not listed in the source manifest (raw_tables)";
            return std::nullopt;
        }
        const auto data = readBytes(rawPath);
        if (!data) throw AnalysisError("OSError", "cannot read raw.json");
        const std::string got = xs::sha256Text(*data);
        if (!(want.isString() && want.asString() == got)) {
            why = "raw table sha256 " + got + " differs from the source manifest " + xs::pyStr(want);
            return std::nullopt;
        }
        const auto raw = parseJson(*data);
        if (!raw) {
            why = "raw table is not JSON";
            return std::nullopt;
        }
        const Json& schema = get(*raw, "schema");
        if (!raw->isObject() || !(schema.isString() && schema.asString() == "mg.multiverse.raw/1")) {
            why = "raw table schema is not mg.multiverse.raw/1";
            return std::nullopt;
        }
        return Source{*raw, got, est, outcome, get(primary, "p_raw")};
    }

    static Json obj(std::initializer_list<std::pair<const char*, Json>> kv) {
        Json o = Json::object();
        for (const auto& [k, v] : kv) o[k] = v;
        return o;
    }

    EntryOutput run() {
        const Json empty = Json::object();
        const auto validated = readJson(root("VALIDATED"));
        const Json& row = orEmpty(get(orEmpty(get(validated ? *validated : empty, "methods"), empty), "cluster_bootstrap_ci"), empty);
        const Json& status = get(row, "status");
        const Json minClusters = status.isString() && status.asString() == "validated" ? get(row, "min_clusters") : Json();
        Json coverage = Json::array(), controls = Json::object();
        for (const char* name : {"robust", "fragile"}) {  // 1. planted controls first
            const auto cf = readJson(root("CONTROLS") / pathFromUtf8(std::string(name) + ".json"));
            const Json c = cf && truthy(*cf) ? *cf : Json::object();
            const Json raw = truthy(get(c, "raw")) ? c["raw"] : Json::object();
            const std::string sha = xs::sha256Text(pyDumpsLine(raw));
            std::string why;
            const Json summ = analyse(std::string("control-") + name, std::string("control.") + name, raw, sha,
                                      get(c, "frozen_estimate"), minClusters, why);
            Json ctl = Json::object();
            ctl["expected"] = get(c, "expected_label");
            ctl["label"] = summ.isNull() ? Json("not analysed: " + why) : summ["label"];
            ctl["share"] = summ.isNull() ? Json() : summ["share"];
            ctl["most_influential_dimension"] = summ.isNull() ? Json() : get(summ, "most_influential_dimension");
            controls[name] = ctl;
            coverage.push(obj({{"unit", Json(std::string("control-") + name)},
                               {"status", Json(summ.isNull() ? "not_analysed" : "labelled")}}));
        }
        Json per = Json::array(), notRun = Json::array(), secondary = Json::object(), frozenP = Json::object();
        for (const auto& [entry, key] : primaries()) {  // 2-4. every registry primary
            std::string why;
            const auto src = source(entry, why);
            if (!src) {
                notRun.push(obj({{"entry", Json(entry)}, {"key", Json(key)}, {"reason", Json(why)}}));
                coverage.push(obj({{"unit", Json(key)}, {"status", Json("not_run")}}));
                continue;
            }
            frozenP[entry] = src->pRaw;
            const Json summ = analyse(entry, key, src->raw, src->sha, src->est, minClusters, why);
            if (summ.isNull()) {
                notRun.push(obj({{"entry", Json(entry)}, {"key", Json(key)}, {"reason", Json(why)}}));
                coverage.push(obj({{"unit", Json(key)}, {"status", Json("not_run")}}));
                continue;
            }
            per.push(obj({{"entry", Json(entry)}, {"key", Json(key)}, {"share", summ["share"]}, {"label", summ["label"]},
                          {"n", get(summ, "n")}, {"sampled", get(summ, "sampled")}, {"frozen_outcome", src->outcome},
                          {"frozen_estimate", src->est}}));
            secondary[entry] = summ;
            coverage.push(obj({{"unit", Json(key)}, {"status", Json("labelled")}}));
        }
        Json beside = Json::object();
        beside["schema"] = Json("mg.r6.e39.frozen_beside/1");
        beside["note"] = Json("read-only copy; E39 never changes these values");
        beside["family_table"] = in.c("FAMILY_TABLE");
        const auto ft = readJson(root("FAMILY_TABLE"));
        Json members = Json::object();
        const bool haveTable = ft && ft->isObject();
        if (haveTable) {
            beside["family_table_sha256"] = Json(*fileSha256(root("FAMILY_TABLE")));
            const Json& fams = ft->contains("families") ? (*ft)["families"] : Json::array();
            for (const auto& f : fams.asArray()) {
                const Json& ms = f.isObject() && f.contains("members") ? f["members"] : Json::array();
                for (const auto& m : ms.asArray()) members[m["id"].asString()] = m;
            }
        }
        Json rows = Json::array();
        for (const auto& r : per.asArray()) {
            const std::string e = r["entry"].asString();
            Json adj;
            if (haveTable) adj = get(orEmpty(get(members, e), empty), "adjusted_p");
            rows.push(obj({{"entry", r["entry"]}, {"frozen_outcome", r["frozen_outcome"]},
                           {"frozen_estimate", r["frozen_estimate"]}, {"frozen_p_raw", get(frozenP, e)},
                           {"holm_adjusted_p", adj}}));
        }
        beside["rows"] = rows;
        if (!haveTable) beside["missing"] = Json("family-table.json not written yet (R6-090 runs after the primaries)");
        writeBytesListed("frozen-beside.json", pyDumps(beside, 1) + "\n");
        Json notCovered = Json::array();
        for (const auto& r : notRun.asArray())
            if (r["reason"].asString().rfind("not representable: ", 0) == 0) {
                Json x = r;
                x["m2"] = Json("mixed");
                notCovered.push(x);
            }
        Json res = Json::object();
        res["coverage"] = coverage;
        res["controls"] = controls;
        res["not_run"] = notRun;
        res["family"] = Json();
        res["moves"] = Json::array();
        res["not_covered"] = notCovered;
        res["zeros_note"] = Json(kZerosNote);
        std::string wrong;
        for (const char* n : {"robust", "fragile"}) {  // dict order of `controls`
            const Json& c = controls[n];
            if (!(c["label"] == c["expected"]))
                wrong += (wrong.empty() ? "" : ", ") + std::string(n) + " labelled " + xs::pyStr(c["label"]) +
                         ", expected " + xs::pyStr(c["expected"]);
        }
        EntryOutput& o = out;
        if (!wrong.empty()) {
            res["outcome"] = Json("not_estimable");
            res["reason"] = Json("void: control mislabelled (" + wrong + ")");
            o.result = res;
            return o;
        }
        std::vector<double> shares;
        for (const auto& r : per.asArray())
            if (!r["share"].isNull()) shares.push_back(r["share"].asDouble());
        if (shares.empty()) {
            res["outcome"] = Json("not_estimable");
            res["reason"] = Json("no primary could be analysed (" + std::to_string(notRun.size()) + " not_run, " +
                                 std::to_string(per.size()) + " without a sign); the not_run list names each reason");
            o.result = res;
            return o;
        }
        std::sort(shares.begin(), shares.end());
        res["outcome"] = Json("support");
        res["primary"] = obj({{"metric", Json("same-sign share per primary (robust >= 0.9, fragile < 0.5)")},
                              {"estimate", Json(xs::median(shares))},
                              {"estimate_is", Json("median same-sign share over the labelled primaries (deviation D5)")},
                              {"mde", Json("not_applicable (descriptive census)")},
                              {"per", per}});
        res["secondary"] = secondary;
        o.result = res;
        return o;
    }
};

}  // namespace

EntryDef e39Entry() {
    EntryDef e;
    e.id = "E39";
    e.summary = "E39 specification curve over the final confirmatory primaries (MG-822; migrated by MG-942)";
    e.constants = constants();
    e.methods = {"percentile_bootstrap", "cluster_bootstrap_ci", "wilcoxon_signed_rank_exact", "sign_test",
                 "permutation_test"};
    e.deviations = deviations();
    e.needsRoot = true;
    e.analyze = [](const EntryInput& in) {
        EntryOutput out;
        E39 run{in, out};
        return run.run();
    };
    return e;
}

}  // namespace mgevidence::entries
