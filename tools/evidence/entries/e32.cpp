// E32 near-duplicate guard calibration and album duplicate rate (MG-792; migrated by MG-942, M5): the
// analysis of scripts/experiments/e32/analysis.py before its rewrite, ported literally over recorded studio results.
//
// The step list records the studio catalog (`--help`), calls `entry analyze --entry E32 --stage route` (the old ROUTE
// rule: every missing studio step or frozen fixture refuses the run before any other call; when it passes the stage
// returns the fixture pairs and album briefs to measure), then records the plantings, the album calls and the part-2
// `auto album` runs in the old order (MG-1111: each successful `auto album` may be followed by its album step, `album
// check`, which is consumed when recorded and otherwise skipped) and lists every call with its unit and step in steps.json. The full analysis
// replays the old call() rule over those recorded calls (exclusions in call order), rebuilds the pair records from the
// guard reports and computes `grade` exactly: folds, calibration, cross-fit, primary (cluster_mean_t against 0.8, limit
// p, sign-test fallback), t interval, Wilson rates, McNemar, AUC, Wilcoxon, Hodges-Lehmann, MDE, outcome and notes.
//
// MG-5009: a recorded run is checked with the version that recorded it and isn't counted again with a later one. This version
// takes the screen's words not_all_compared, not_compared and not_screened as "not found", and counts under
// secondary.pairs_not_compared what the guard or the screen could not compare. The registered rules allow no exclusion by a value,
// so such a pair stays in, with the score 0.0 when the guard has no value.
#include "canonjson.h"
#include "e32_guards.h"
#include "entry.h"
#include "pyjson.h"

#include "midigenesis/analysis/experiment_stats.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>
#include <set>

namespace mgevidence::entries {

namespace xs = mg::xstats;
using mg::Json;

namespace e32guards {

Json finiteOrNull(double x) { return std::isfinite(x) ? Json(x) : Json(); }

void writeThreshold(Json& o, double k, const std::string& fold, double reuseRate) {
    if (std::isfinite(k)) {
        o["k"] = Json(k);
        return;
    }
    o["k"] = Json();
    if (std::isnan(k)) {
        o["k_status"] = Json("not_a_number");
        o["k_reason"] = Json("the threshold of fold " + fold + " is not a number");
        return;
    }
    o["k_status"] = Json("infinite");
    o["k_reason"] = Json("no finite candidate keeps the intended-reuse false-flag rate of fold " + fold + " at or below " +
                         xs::pyRepr(reuseRate) + "; k = inf flags nothing");
}

Json rtAuc(const std::vector<double>& positive, const std::vector<double>& reuse, double limit) {
    const double auc = positive.empty() || reuse.empty() ? std::nan("") : xs::aucMannWhitney(positive, reuse);
    Json rt = Json::object();
    rt["auc_near_duplicate_vs_shared_bible"] = finiteOrNull(auc);
    rt["limit"] = Json(limit);
    rt["upheld"] = std::isfinite(auc) ? Json(auc <= limit) : Json();
    rt["method"] = Json("mann_whitney_auc on the pair score");
    if (!std::isfinite(auc)) {
        rt["status"] = Json("not_estimable");
        rt["reason"] = Json(positive.empty() ? "no measured positive pair"
                            : reuse.empty()  ? "no measured intended-reuse pair"
                                             : "the AUC is not a finite number");
    }
    return rt;
}

std::pair<Json, double> tInterval(const std::vector<double>& vals, double level) {
    const double n = static_cast<double>(vals.size());
    if (vals.size() < 2) return {Json(), std::nan("")};
    const double m = xs::pySum(vals) / n;
    std::vector<double> sq;
    for (double v : vals) sq.push_back((v - m) * (v - m));
    const double sd = std::sqrt(xs::pySum(sq) / (n - 1));
    double lo = 0.0, hi = 100.0;
    for (int i = 0; i < 200; ++i) {
        const double mid = (lo + hi) / 2;
        if (xs::tSf(mid, n - 1) > (1 - level) / 2) lo = mid;
        else hi = mid;
    }
    const double h = (lo + hi) / 2 * sd / std::sqrt(n);
    if (!std::isfinite(m - h) || !std::isfinite(m + h)) return {Json(), sd};
    return {Json(mg::JsonArray{Json(m - h), Json(m + h)}), sd};
}

ScreenWord screenWord(const Json& outcome) {
    const std::string word = outcome.isString() ? outcome.asString() : "";
    if (word == "hit" || word == "flagged") return ScreenWord::Found;  // "flagged": the planted records of research.r6_e32
    if (word == "clear") return ScreenWord::NotFound;
    if (word == "not_all_compared" || word == "not_compared" || word == "not_screened") return ScreenWord::NotCompared;
    return ScreenWord::Unknown;
}

void countNotCompared(Json& secondary, const std::array<std::int64_t, 4>& n) {
    if (n == std::array<std::int64_t, 4>{}) return;
    secondary["pairs_not_compared"] =
        mg::JsonObject{{"guard", mg::JsonObject{{"planted", Json(n[0])}, {"negative", Json(n[1])}}},
                       {"screen", mg::JsonObject{{"planted", Json(n[2])}, {"negative", Json(n[3])}}}};
}

}  // namespace e32guards

namespace {

const Json kNull;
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
const Json& orEmpty(const Json& v, const Json& empty) { return truthy(v) ? v : empty; }

const char* const kRawNotRepresentable =
    "the registered primary (mean per-song recall against 0.8, one-sided cluster-level t test) is a level against a "
    "fixed value, not a signed paired difference, and no single reference reproduces it";

Json strs(std::initializer_list<const char*> v) {
    Json a = Json::array();
    for (const char* s : v) a.push(Json(s));
    return a;
}

std::vector<Constant> constants() {
    Json songs = Json::array();
    for (int n = 1; n <= 24; ++n) {
        char buf[16];
        std::snprintf(buf, sizeof buf, "main-%02d", n);
        songs.push(Json(buf));
    }
    Json related = Json::array();
    related.push(strs({"main-02", "main-03"}));
    related.push(strs({"main-13", "main-15"}));
    auto ints = [](std::initializer_list<std::int64_t> v) {
        Json a = Json::array();
        for (auto x : v) a.push(Json(x));
        return a;
    };
    return {
        {"RAW_TABLE_NOT_REPRESENTABLE", Json(kRawNotRepresentable), false},
        {"SONG_DIR", Json("tests/fixtures/r6/main/songs"), false},
        {"SONGS", songs, false},
        {"TYPES", strs({"exact", "transpose", "re_rhythm", "inner_voice", "section_transplant"}), false},
        {"PLANT_SEEDS", ints({20261203, 20261204}), false},
        {"ALBUM_SEEDS", ints({20261203, 20261204, 20261205}), false},
        {"POSITIVE_ALBUM", Json("tests/r6/autonomy/album_duplicates/fixtures/album-dup.json"), false},
        {"REUSE_PAIRS", Json("tests/fixtures/r6/album-reuse/pairs.json"), false},
        {"ALBUM_BRIEFS", Json("tests/fixtures/r6/album-briefs"), false},
        {"RELATED", related, false},
        {"MU", Json(0.8), false},
        {"D_MDE", Json(0.52), false},
        {"FOLD_SEED", Json(std::int64_t{20261203}), false},
        {"REUSE_RATE", Json(0.05), false},
        {"FALSE_FLAG_UPPER", Json(0.1), false},
        {"AUC_LIMIT", Json(0.6), false},
        {"RESAMPLES", Json(std::int64_t{xs::kBootstrapResamples}), true},  // stats.BOOTSTRAP_RESAMPLES; a test may lower it
    };
}

std::vector<std::string> strings(const Json& a) {
    std::vector<std::string> v;
    for (const auto& x : a.asArray()) v.push_back(x.asString());
    return v;
}

// sum() of floats as CPython computes it.
double pysum(const std::vector<double>& v) { return xs::pySum(v); }

struct Pair {
    std::string id, kind, song, fold, type;
    std::int64_t seed = 0;
    bool excluded = false;
    std::string excludedWhy;
    double score = 0.0;
    std::optional<bool> reference, fingerprint;
    bool guardCompared = true, screenCompared = true;  // MG-5009
};

struct FixturePair {
    std::string id, kind, a, b, album, song, fold;
};

struct E32 {
    const EntryInput& in;
    EntryOutput& out;
    std::size_t next = 0;  // the next steps.json call
    std::string lastPath;

    std::map<std::string, std::string> folds;  // song -> fold
    Json foldsJson;

    explicit E32(const EntryInput& i, EntryOutput& o) : in(i), out(o) {
        // The E04 folds: random.Random(20261203).shuffle of main-01..main-24, first 12 = fold A.
        auto songs = strings(in.c("SONGS"));
        xs::PyRandom rng(static_cast<std::uint64_t>(in.c("FOLD_SEED").asInt()));
        for (std::size_t i2 = songs.size(); i2-- > 1;) std::swap(songs[i2], songs[rng.randbelow(i2 + 1)]);
        std::vector<std::string> a(songs.begin(), songs.begin() + std::min<std::size_t>(12, songs.size()));
        std::vector<std::string> b(songs.begin() + std::min<std::size_t>(12, songs.size()), songs.end());
        std::sort(a.begin(), a.end());
        std::sort(b.begin(), b.end());
        foldsJson = Json::object();
        Json ja = Json::array(), jb = Json::array();
        for (const auto& s : a) ja.push(Json(s)), folds[s] = "A";
        for (const auto& s : b) jb.push(Json(s)), folds[s] = "B";
        foldsJson["A"] = ja;
        foldsJson["B"] = jb;
    }

    fs::path rootFile(const std::string& rel) const { return in.root / pathFromUtf8(rel); }

    bool isRelated(const std::string& a, const std::string& b) const {
        const std::string x = std::min(a, b), y = std::max(a, b);
        for (const auto& r : in.c("RELATED").asArray())
            if (r.asArray()[0].asString() == x && r.asArray()[1].asString() == y) return true;
        return false;
    }

    static std::string songOf(std::string rel) {
        std::replace(rel.begin(), rel.end(), '\\', '/');
        const auto slash = rel.rfind('/');
        if (slash != std::string::npos) rel = rel.substr(slash + 1);
        return rel.substr(0, rel.find('.'));
    }

    void exclude(const std::string& unit, const std::string& reason) {
        Json e = Json::object();
        e["unit"] = Json(unit);
        e["reason"] = Json(reason);
        out.exclusions.push(e);
    }

    const Json& callsList() const {
        const Json& c = get(in.steps, "calls");
        if (!c.isArray()) throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json has no calls list");
        return c;
    }

    // The next recorded call of steps.json, which must be the call the old flow makes now (unit and step).
    const Json& pop(const std::string& unit, const std::string& step) {
        const Json& calls = callsList();
        if (next >= calls.size())
            throw EvidenceError(kExitValidation, "entry.validation.steps",
                                "steps.json lists no call for " + step + " of " + unit + " (missing call)");
        const Json& c = calls.asArray()[next++];
        if (get(c, "unit").asString() != unit || get(c, "step").asString() != step)
            throw EvidenceError(kExitValidation, "entry.validation.steps",
                                "steps.json call " + std::to_string(next) + " is " + get(c, "step").asString() + " of " +
                                    get(c, "unit").asString() + ", expected " + step + " of " + unit);
        return c;
    }

    // MG-1111: whether the next recorded call of steps.json is `step` of `unit` (an optional call).
    bool nextIs(const std::string& unit, const std::string& step) const {
        const Json& calls = callsList();
        if (next >= calls.size()) return false;
        const Json& c = calls.asArray()[next];
        return get(c, "unit").asString() == unit && get(c, "step").asString() == step;
    }

    // A recorded call read under MG-909. E32's call plan depends on every call (a failed plant drops its add-track), so
    // a refused read cannot be replayed as one excluded unit: it refuses the analysis (exit 7, the MG-909 reason, in
    // the MG-909 order), a fix-and-rerun like a missing required key (reversible lead decision 2026-12-07, MG-942).
    RecordedInputs::Envelope recordedCall(const Json& n, const std::string& unit) const {
        if (!n.isInt())
            throw EvidenceError(kExitRefused, "entry.refused.recorded.unlisted",
                                "steps.json names no recorded call for " + unit);
        auto e = in.recorded->envelopeOfCall(n.asInt());
        if (!e.refused.empty())
            throw EvidenceError(kExitRefused, "entry.refused." + e.refused,
                                "recorded input " + e.path + " of " + unit + ": " + e.refused);
        return e;
    }

    // The old call(): a timeout, crash or refusal is a technical exclusion of `unit` (FR-008); the result object of a
    // successful call otherwise. A refused recorded read is excluded and listed as a technical failure.
    std::optional<Json> call(const std::string& unit, const std::string& step) {
        const Json& c = pop(unit, step);
        const Json& n = get(c, "call");
        lastPath = "recorded/call-unknown.json";
        const auto e = recordedCall(n, unit);
        lastPath = e.path;
        if (!e.exit.isInt() || e.exit.asInt() < 0 || e.exit.asInt() > 10) {
            exclude(unit, e.exit.isInt() ? "crash exit " + std::to_string(e.exit.asInt()) : "timeout");
            return std::nullopt;
        }
        const Json empty = Json::object();
        const Json env = e.envelope ? *e.envelope : Json();
        if (e.exit.asInt() != 0) {
            const Json& code = get(orEmpty(get(orEmpty(env, empty), "error"), empty), "code");  // optional, old None
            exclude(unit, "refused exit " + std::to_string(e.exit.asInt()) + " " + xs::pyStr(code));
            return std::nullopt;
        }
        return orEmpty(get(orEmpty(env, empty), "result"), empty);
    }

    // album(): create, add each track, return the guard report (required) or nullopt.
    std::optional<Json> album(const std::string& unit, std::size_t tracks) {
        if (!call(unit, "album_create")) return std::nullopt;
        for (std::size_t i = 0; i < tracks; ++i)
            if (!call(unit, "add_track")) return std::nullopt;
        const auto r = call(unit, "duplicates");
        if (!r) return std::nullopt;
        return needObject(*r, "report", "result", lastPath);
    }

    // scored(): the pair record from the guard report, excluded when the guard did not measure it.
    void scored(const std::optional<Json>& report, const std::string& reportFile, const std::string& a,
                const std::string& b, Pair p, std::vector<Pair>& pairs) const {
        const Json* entry = nullptr;
        bool notMeasured = !report;
        if (report) {
            for (const auto& x : needArray(*report, "pairs", "result.report", reportFile).asArray()) {
                const std::string pa = needString(x, "a", "result.report.pairs[]", reportFile).asString();
                const std::string pb = needString(x, "b", "result.report.pairs[]", reportFile).asString();
                if ((pa == a && pb == b) || (pa == b && pb == a)) {
                    entry = &x;
                    break;
                }
            }
            const Json& nm = needArray(*report, "not_measured", "result.report", reportFile);
            for (const auto& x : nm.asArray())
                if (x.isString() && (x.asString() == a || x.asString() == b)) notMeasured = true;
        }
        if (!entry || notMeasured) {
            p.excluded = true;
            p.excludedWhy = "pair not measured by the guard";
            pairs.push_back(p);
            return;
        }
        // ratios(): value / provisional threshold per representation (whole resemblance and span_max; null skipped)
        std::map<std::string, Json> th;
        for (const auto& t : needArray(*report, "thresholds", "result.report", reportFile).asArray()) {
            need(t, "whole", "result.report.thresholds[]", reportFile);
            need(t, "span", "result.report.thresholds[]", reportFile);
            th[xs::pyStr(need(t, "representation", "result.report.thresholds[]", reportFile))] = t;
        }
        std::vector<double> rs;
        const Json& pair = *entry;
        need(pair, "verdict", "result.report.pairs[]", reportFile);
        for (const auto& w : needArray(pair, "whole", "result.report.pairs[]", reportFile).asArray()) {
            const std::string r = xs::pyStr(need(w, "representation", "result.report.pairs[].whole[]", reportFile));
            const Json& t = th.count(r) ? get(th[r], "whole") : kNull;
            const Json& res = get(w, "resemblance");  // optional: omitted when the comparison is not known
            if (truthy(t) && !res.isNull()) rs.push_back(res.asDouble() / t.asDouble());
        }
        const Json& spans = needObject(pair, "span_max", "result.report.pairs[]", reportFile);
        for (const auto& [r, v] : spans.asObject()) {
            const Json& t = th.count(r) ? get(th[r], "span") : kNull;
            if (truthy(t) && !v.isNull()) rs.push_back(v.asDouble() / t.asDouble());
        }
        const Json& ref = needObject(pair, "reference", "result.report.pairs[]", reportFile);
        const auto outcomeOf = [&](const char* k) -> const Json& {
            return need(needObject(ref, k, "result.report.pairs[].reference", reportFile), "outcome",
                        std::string("result.report.pairs[].reference.") + k, reportFile);
        };
        p.reference = false;
        for (const char* side : {"a_vs_b", "b_vs_a"}) {  // MG-5009: only a hit is a found pair
            const Json& word = outcomeOf(side);
            const auto w = e32guards::screenWord(word);
            if (w == e32guards::ScreenWord::Unknown)
                throw EvidenceError(kExitValidation, "entry.validation.unknown_outcome",
                                    "unknown result " + xs::pyStr(word) + " at result.report.pairs[].reference." + side + ".outcome in " + reportFile);
            if (w == e32guards::ScreenWord::Found) p.reference = true;
            if (w == e32guards::ScreenWord::NotCompared) p.screenCompared = false;
        }
        const Json& fp = get(pair, "fingerprint");  // optional: never emitted on this build (old None kept)
        if (fp.isObject() && fp.contains("flagged")) {
            if (fp["flagged"].isBool()) p.fingerprint = fp["flagged"].asBool();
            else if (!fp["flagged"].isNull()) p.fingerprint = truthy(fp["flagged"]);
        }
        p.guardCompared = !rs.empty();
        p.score = rs.empty() ? 0.0 : *std::max_element(rs.begin(), rs.end());
        p.excluded = false;
        pairs.push_back(p);
    }

    // ------------------------------------------------------------------------------------------ route (FR-002)
    std::vector<std::string> routeMissing(const std::optional<Json>& catalog) const {
        std::map<std::string, Json> cmds;
        if (catalog) {
            const std::string f = "recorded catalog";
            const Json& result = needObject(*catalog, "result", "", lastPath.empty() ? f : lastPath);
            for (const auto& c : needArray(result, "commands", "result", lastPath).asArray()) {
                const Json empty = Json::object();
                const Json& ps = need(c, "params_schema", "result.commands[]", lastPath);
                cmds[xs::pyStr(need(c, "id", "result.commands[]", lastPath))] = orEmpty(get(orEmpty(ps, empty), "properties"), empty);
            }
        }
        std::vector<std::string> missing;
        const Json empty = Json::object();
        const Json& lab = cmds.count("lab plant") ? cmds["lab plant"] : empty;
        const Json& en = get(orEmpty(get(orEmpty(lab, empty), "transform"), empty), "enum");
        if (!cmds.count("lab plant")) {
            missing.push_back("lab plant");
        } else {
            for (const auto& t : strings(in.c("TYPES"))) {
                bool found = false;
                if (en.isArray())
                    for (const auto& x : en.asArray()) found = found || (x.isString() && x.asString() == t);
                if (!found) missing.push_back("lab plant --transform " + t);
            }
        }
        const std::pair<const char*, const char*> needs[] = {
            {"album create", "file"}, {"album add-track", "song"}, {"album duplicates", nullptr}, {"auto album", "guard"}};
        for (const auto& [cid, param] : needs) {
            if (!cmds.count(cid)) missing.push_back(cid);
            else if (param && !cmds[cid].contains(param)) missing.push_back(std::string(cid) + " --" + param);
        }
        std::error_code ec;
        const std::string reuse = in.c("REUSE_PAIRS").asString();
        if (!fs::is_regular_file(rootFile(reuse), ec)) missing.push_back("fixture " + reuse);
        if (briefs().empty()) missing.push_back("fixture " + in.c("ALBUM_BRIEFS").asString() + "/*.json");
        return missing;
    }

    // sorted((root / ALBUM_BRIEFS).glob("*.json")): file names, in Windows path order (case-insensitive).
    std::vector<std::string> briefs() const {
        std::vector<std::string> names;
        std::error_code ec;
        const fs::path dir = rootFile(in.c("ALBUM_BRIEFS").asString());
        if (!fs::is_directory(dir, ec)) return names;
        for (const auto& d : fs::directory_iterator(dir, ec)) {
            const std::string name = pathToUtf8(d.path().filename());
            if (name.size() > 5 && name.compare(name.size() - 5, 5, ".json") == 0) names.push_back(name);
        }
        auto lower = [](std::string s) {
            for (char& ch : s) ch = static_cast<char>(ch >= 'A' && ch <= 'Z' ? ch - 'A' + 'a' : ch);
            return s;
        };
        std::sort(names.begin(), names.end(), [&](const std::string& a, const std::string& b) {
            const auto la = lower(a), lb = lower(b);
            return la != lb ? la < lb : a < b;
        });
        return names;
    }

    std::vector<FixturePair> fixturePairs() const {
        const auto bytes = readBytes(rootFile(in.c("REUSE_PAIRS").asString()));
        if (!bytes) throw AnalysisError("FileNotFoundError", "pair fixture missing");
        const auto doc = parseJson(*bytes);
        if (!doc) throw AnalysisError("JSONDecodeError", "pair fixture is not JSON");
        std::vector<FixturePair> outList;
        const Json& list = doc->isObject() && doc->contains("pairs") ? (*doc)["pairs"] : Json::array();
        for (const auto& g : list.asArray()) {
            FixturePair f;
            f.a = g["a"].asString();
            f.b = g["b"].asString();
            f.kind = g["kind"].asString();
            const std::string sa = songOf(f.a), sb = songOf(f.b);
            if (isRelated(sa, sb) || !folds.count(sa)) continue;  // never a negative; outside the 24 songs
            f.id = g["id"].asString();
            f.album = g["album"].asString();
            f.song = sa;
            f.fold = folds.at(sa);
            outList.push_back(f);
        }
        return outList;
    }

    std::optional<Json> catalog() {
        const auto r = callRaw("catalog", "catalog");
        return r;
    }

    // The catalog call: the envelope when exit 0, else nullopt (the old `catalog if code == 0 else None`).
    std::optional<Json> callRaw(const std::string& unit, const std::string& step) {
        const Json& c = pop(unit, step);
        const auto e = recordedCall(get(c, "call"), unit);
        lastPath = e.path;
        if (!e.exit.isInt() || e.exit.asInt() != 0) return std::nullopt;
        if (!e.envelope)
            throw EvidenceError(kExitValidation, "entry.validation.missing_key",
                                "required key result missing in " + e.path + " (catalog: exit 0 without an envelope)");
        return e.envelope;
    }

    EntryOutput route() {
        const auto cat = catalog();
        const auto missing = routeMissing(cat);
        Json& res = out.result;
        if (!missing.empty()) {
            std::string joined;
            for (const auto& m : missing) joined += (joined.empty() ? "" : "; ") + m;
            res["outcome"] = Json("not_run");
            res["reason"] = Json("route_missing: " + joined);
            return out;
        }
        res["route"] = Json("passed");
        Json pairs = Json::array();
        for (const auto& f : fixturePairs()) {
            Json p = Json::object();
            p["id"] = Json(f.id);
            p["a"] = Json(f.a);
            p["b"] = Json(f.b);
            p["album"] = Json(f.album);
            pairs.push(p);
        }
        res["pairs"] = pairs;
        Json bl = Json::array();
        for (const auto& b : briefs()) bl.push(Json(in.c("ALBUM_BRIEFS").asString() + "/" + b));
        res["briefs"] = bl;
        return out;
    }

    // ------------------------------------------------------------------------------------------ full analysis
    struct Row {
        std::string brief, guard;
        std::int64_t seed;
        std::optional<std::int64_t> flagged;
    };

    std::vector<Pair> buildPairs() {
        std::vector<Pair> pairs;
        for (const auto& song : strings(in.c("SONGS"))) {
            std::vector<std::tuple<std::string, std::string, std::int64_t>> copies;  // cid, type, seed
            for (const auto& t : strings(in.c("TYPES")))
                for (const auto& sj : in.c("PLANT_SEEDS").asArray()) {
                    const std::int64_t seed = sj.asInt();
                    std::string cid = t;
                    std::replace(cid.begin(), cid.end(), '_', '-');
                    cid += "-" + std::to_string(seed);
                    const std::string unit = song + "|" + t + "|" + std::to_string(seed);
                    if (call(unit, "plant")) {
                        copies.emplace_back(cid, t, seed);
                    } else {
                        Pair p{unit, "positive", song, folds[song], t, seed};
                        p.excluded = true;
                        p.excludedWhy = "plant failed";
                        pairs.push_back(p);
                    }
                }
            const auto report = album(song + "|album", 1 + copies.size());
            const std::string file = lastPath;
            for (const auto& [cid, t, seed] : copies)
                scored(report, file, "orig", cid, Pair{song + "|" + t + "|" + std::to_string(seed), "positive", song, folds[song], t, seed},
                       pairs);
        }
        for (const auto& f : fixturePairs()) {
            const auto report = album(f.id + "|album", 2);
            Pair p;
            p.id = f.id;
            p.kind = f.kind;
            p.song = f.song;
            p.fold = f.fold;
            scored(report, lastPath, "a", "b", p, pairs);
        }
        return pairs;
    }

    std::vector<Row> part2() {
        std::vector<Row> rows;
        for (const auto& b : briefs()) {
            const std::string stem = b.substr(0, b.size() - 5);
            for (const char* guard : {"off", "on"})
                for (const auto& sj : in.c("ALBUM_SEEDS").asArray()) {
                    const std::int64_t seed = sj.asInt();
                    const std::string unit = stem + "|" + guard + "|" + std::to_string(seed);
                    Row row{stem, guard, seed, std::nullopt};
                    if (call(unit, "auto_album")) {
                        // MG-1111: the album step (`album check` on the run's project, unit <unit>|album) when the
                        // step list recorded it; step lists recorded before it replay unchanged
                        if (nextIs(unit + "|album", "album")) (void)call(unit + "|album", "album");
                        if (const auto d = call(unit + "|duplicates", "duplicates")) {
                            const Json& rep = needObject(*d, "report", "result", lastPath);
                            std::int64_t n = 0;
                            for (const auto& p : needArray(rep, "pairs", "result.report", lastPath).asArray()) {
                                const Json& v = need(p, "verdict", "result.report.pairs[]", lastPath);
                                n += v.isString() && v.asString() == "flagged";
                            }
                            row.flagged = n;
                        }
                    }
                    rows.push_back(row);
                }
        }
        return rows;
    }

    static Json num(double x) { return Json(x); }
    static Json list2(double a, double b) { return Json(mg::JsonArray{Json(a), Json(b)}); }

    // The fold's threshold record and k (nullopt when the fold lacks positives or negatives; k may be inf, written null).
    std::pair<Json, std::optional<double>> calibrate(const std::vector<const Pair*>& live, const std::string& fold) const {
        std::vector<double> pos, neg;
        for (const auto* p : live)
            if (p->fold == fold) {
                if (p->kind == "positive") pos.push_back(p->score);
                if (p->kind == "reuse") neg.push_back(p->score);
            }
        Json o = Json::object();
        o["fold"] = Json(fold);
        if (pos.empty() || neg.empty()) {
            o["k"] = Json();
            o["reason"] = Json("fold " + fold + " lacks positives or intended-reuse negatives");
            return {o, std::nullopt};
        }
        std::set<double> distinct(pos.begin(), pos.end());
        distinct.insert(neg.begin(), neg.end());
        std::vector<double> cands(distinct.begin(), distinct.end());
        cands.push_back(std::numeric_limits<double>::infinity());
        for (double k : cands) {
            std::int64_t flags = 0;
            for (double s : neg) flags += s >= k;
            if (static_cast<double>(flags) / static_cast<double>(neg.size()) <= in.c("REUSE_RATE").asDouble()) {
                std::int64_t hits = 0;
                for (double s : pos) hits += s >= k;
                e32guards::writeThreshold(o, k, fold, in.c("REUSE_RATE").asDouble());
                o["reuse_flags"] = Json(flags);
                o["reuse_n"] = Json(static_cast<std::int64_t>(neg.size()));
                o["recall_calibration"] = Json(static_cast<double>(hits) / static_cast<double>(pos.size()));
                o["candidates"] = Json(static_cast<std::int64_t>(distinct.size() + 1));
                return {o, k};
            }
        }
        throw AnalysisError("AssertionError", "unreachable: k = inf flags nothing");
    }

    static Json rate(std::int64_t k, std::int64_t n) {
        Json o = Json::object();
        o["k"] = Json(k);
        o["n"] = Json(n);
        if (n) {
            const auto [lo, hi] = xs::wilson(k, n);
            o["rate"] = Json(static_cast<double>(k) / static_cast<double>(n));
            o["wilson"] = list2(lo, hi);
        } else {
            o["rate"] = Json();
            o["wilson"] = Json();
        }
        return o;
    }

    Json notEstimable(const std::string& reason, const std::vector<Pair>& pairs, const Json& secondary) const {
        Json cov = Json::array();
        for (const auto& p : pairs) {
            Json c = Json::object();
            c["unit"] = Json(p.id);
            c["status"] = Json(p.excluded ? "excluded" : "observed");
            cov.push(c);
        }
        if (pairs.empty()) {
            Json c = Json::object();
            c["unit"] = Json("all");
            c["status"] = Json("not_observed");
            cov.push(c);
        }
        Json r = Json::object();
        r["outcome"] = Json("not_estimable");
        r["reason"] = Json(reason);
        r["coverage"] = cov;
        r["secondary"] = secondary;
        return r;
    }

    std::pair<Json, Json> part2Summary(const std::vector<Row>& rows) const {
        std::set<std::string> briefNames;
        for (const auto& r : rows) briefNames.insert(r.brief);
        Json means = Json::object();
        std::map<std::string, std::map<std::string, std::optional<double>>> m;
        for (const char* g : {"off", "on"})
            for (const auto& b : briefNames) {
                std::vector<double> v;
                for (const auto& r : rows)
                    if (r.brief == b && r.guard == g && r.flagged) v.push_back(static_cast<double>(*r.flagged));
                std::optional<double> mean;
                if (!v.empty()) mean = pysum(v) / static_cast<double>(v.size());
                m[b][g] = mean;
                means[b][g] = mean ? Json(*mean) : Json();
            }
        std::vector<double> diffs;
        for (const auto& [b, mm] : m)  // sorted(paired)
            if (mm.at("off") && mm.at("on")) diffs.push_back(*mm.at("on") - *mm.at("off"));
        std::int64_t excludedRuns = 0;
        for (const auto& r : rows) excludedRuns += !r.flagged;
        Json o = Json::object();
        o["per_brief"] = means;
        o["paired_briefs"] = Json(static_cast<std::int64_t>(diffs.size()));
        o["excluded_runs"] = Json(excludedRuns);
        Json armC = Json::object();
        armC["status"] = Json("not_estimable");
        armC["reason"] = Json("arm C albums are E31's (no studio step builds them here)");
        o["arm_c"] = armC;
        if (diffs.size() < 2) return {o, Json()};
        const Json w = xs::wilcoxonSignedRank(diffs);
        const Json hl = xs::hodgesLehmann(diffs, static_cast<int>(in.c("RESAMPLES").asInt()));
        Json h = Json::object();
        h["estimate"] = hl["estimate"];
        h["interval"] = hl["interval"];
        h["zeros"] = hl["zeros"];
        o["hodges_lehmann_on_minus_off"] = h;
        Json s = Json::object();
        s["id"] = Json("E32.secondary.album_dup_guard_on_vs_off");
        s["metric"] = Json("flagged pairs per album, on minus off");
        s["method"] = Json("wilcoxon_signed_rank_exact two-sided; hodges_lehmann");
        s["n"] = Json(static_cast<std::int64_t>(diffs.size()));
        s["estimate"] = hl["estimate"];
        s["interval"] = hl["interval"];
        s["p_raw"] = w["p_two_sided"];
        return {o, s};
    }

    Json grade(const std::vector<Pair>& pairs, const std::vector<Row>& rows) const {
        std::vector<const Pair*> live;
        Json excluded = Json::array();
        for (const auto& p : pairs) {
            if (!p.excluded) live.push_back(&p);
            else {
                Json e = Json::object();
                e["unit"] = Json(p.id);
                e["reason"] = Json(p.excludedWhy);
                excluded.push(e);
            }
        }
        Json th = Json::object();
        const auto [thA, kA] = calibrate(live, "A");
        const auto [thB, kB] = calibrate(live, "B");
        th["A"] = thA;
        th["B"] = thB;
        Json secondary = Json::object();
        secondary["folds"] = foldsJson;
        secondary["thresholds"] = th;
        secondary["excluded"] = excluded;
        secondary["related_by_construction"] = in.c("RELATED");
        std::array<std::int64_t, 4> notCompared{};  // MG-5009: guard planted, guard negative, screen planted, screen negative
        for (const auto* p : live) {
            const std::size_t negative = p->kind == "positive" ? 0 : 1;
            if (!p->guardCompared) ++notCompared[negative];
            if (!p->screenCompared) ++notCompared[2 + negative];
        }
        e32guards::countNotCompared(secondary, notCompared);
        if (!kA || !kB) {
            const Json& bad = !kA ? th["A"] : th["B"];
            return notEstimable(bad["reason"].asString(), pairs, secondary);
        }
        const double kFoldA = *kA, kFoldB = *kB;  // k = inf flags nothing (written null, see e32guards)
        auto flag = [&](const Pair& p) { return p.score >= (p.fold == "A" ? kFoldB : kFoldA); };
        std::vector<const Pair*> pos, reuse, unrelated;
        for (const auto* p : live) {
            if (p->kind == "positive") pos.push_back(p);
            if (p->kind == "reuse") reuse.push_back(p);
            if (p->kind == "unrelated") unrelated.push_back(p);
        }
        std::map<std::string, std::vector<double>> bySong;
        for (const auto* p : pos) bySong[p->song].push_back(flag(*p) ? 1.0 : 0.0);
        Json perSong = Json::object();
        std::vector<double> vals;
        for (const auto& [s, v] : bySong) {
            const double r = pysum(v) / static_cast<double>(v.size());
            perSong[s] = Json(r);
            vals.push_back(r);
        }
        Json without = Json::array();
        for (const auto& s : strings(in.c("SONGS")))
            if (!bySong.count(s)) without.push(Json(s));
        secondary["songs_without_positives"] = without;
        if (vals.size() < 2)
            return notEstimable(std::to_string(vals.size()) + " song(s) with a measured recall", pairs, secondary);
        auto count = [&](const std::vector<const Pair*>& v) {
            std::int64_t k = 0;
            for (const auto* p : v) k += flag(*p);
            return k;
        };
        const Json ff = rate(count(reuse), static_cast<std::int64_t>(reuse.size()));
        secondary["false_flag_reuse"] = ff;
        secondary["false_flag_unrelated"] = rate(count(unrelated), static_cast<std::int64_t>(unrelated.size()));
        Json byType = Json::object();
        std::vector<std::string> missed;
        for (const auto& t : strings(in.c("TYPES"))) {
            std::int64_t k = 0, n = 0;
            for (const auto* p : pos)
                if (p->type == t) {
                    ++n;
                    k += flag(*p);
                }
            byType[t] = rate(k, n);
            if (n && k == 0) missed.push_back(t);
        }
        secondary["recall_by_type"] = byType;
        Json secs = Json::array();
        for (const char* det : {"reference", "fingerprint"}) {
            std::vector<std::pair<const Pair*, bool>> rowsD;
            for (const auto* p : pos) {
                const auto& v = std::string(det) == "reference" ? p->reference : p->fingerprint;
                if (v) rowsD.push_back({p, *v});
            }
            if (rowsD.empty()) {
                Json d = Json::object();
                d["status"] = Json("not_estimable");
                d["reason"] = Json(std::string("the guard report carries no ") + det + " verdict for the positives");
                secondary[std::string(det) + "_detector"] = d;
                continue;
            }
            std::int64_t b = 0, c = 0, hits = 0;
            for (const auto& [p, v] : rowsD) {
                b += flag(*p) && !v;
                c += v && !flag(*p);
                hits += v;
            }
            const auto n = static_cast<std::int64_t>(rowsD.size());
            Json d = Json::object();
            d["recall"] = rate(hits, n);
            d["guard_only"] = Json(b);
            d["detector_only"] = Json(c);
            secondary[std::string(det) + "_detector"] = d;
            Json s = Json::object();
            s["id"] = Json(std::string("E32.secondary.mcnemar_guard_vs_") + det);
            s["metric"] = Json(std::string("recall, guard vs ") + det + " detector");
            s["method"] = Json("exact_mcnemar two-sided");
            s["n"] = Json(n);
            s["estimate"] = Json(static_cast<double>(b - c) / static_cast<double>(n));
            s["p_raw"] = Json(xs::mcnemarExact(b, c));
            secs.push(s);
        }
        std::vector<double> posScores, reuseScores;
        for (const auto* p : pos) posScores.push_back(p->score);
        for (const auto* p : reuse) reuseScores.push_back(p->score);
        Json rt = e32guards::rtAuc(posScores, reuseScores, in.c("AUC_LIMIT").asDouble());
        rt["limit"] = in.c("AUC_LIMIT");  // the constant as given
        secondary["rt_c18_1"] = rt;
        const auto [alb, sec2] = part2Summary(rows);
        secondary["album_loop"] = alb;
        if (!sec2.isNull()) secs.push(sec2);
        const double mu = in.c("MU").asDouble();
        const double est = pysum(vals) / static_cast<double>(vals.size());
        // primary_p()
        double p;
        Json note;
        if (std::set<double>(vals.begin(), vals.end()).size() == 1) {
            p = vals[0] > mu ? 0.0 : 1.0;
            note = Json("all " + std::to_string(vals.size()) + " per-song recalls equal " + xs::pyRepr(vals[0]) + ": limit p used");
        } else {
            std::vector<std::vector<double>> clusters;
            for (double v : vals) clusters.push_back({v});
            const Json t = xs::clusterMeanT(clusters, mu);
            p = t.contains("p_greater") && t["p_greater"].isNumber() ? t["p_greater"].asDouble() : std::nan("");
            note = get(t, "reason");
        }
        std::vector<double> centred;
        for (double v : vals) centred.push_back(v - mu);
        const Json sign = xs::signTest(centred);
        Json st = Json::object();
        st["id"] = Json("E32.secondary.sign_test_recall_above_0_8");
        st["metric"] = Json("per-song recall above 0.8 (sign test)");
        st["method"] = Json("sign_test one-sided greater, zeros dropped");
        st["n"] = sign["n"];
        st["estimate"] = sign["positive"];
        st["p_raw"] = sign["p_greater"];
        secs.push(st);
        if (std::isnan(p)) {  // fallback (FR-005): the t test gave no p
            p = sign["p_greater"].asDouble();
            note = Json("sign-test fallback: " + xs::pyStr(note));
        }
        const auto [interval, sd] = e32guards::tInterval(vals);
        const Json ffUpper = ff["n"].asInt() ? ff["wilson"].asArray()[1] : Json();
        const double upper = in.c("FALSE_FLAG_UPPER").asDouble();
        const bool support = p < 0.05 && est > mu && !ffUpper.isNull() && ffUpper.asDouble() <= upper;
        const bool overRate = !ff["rate"].isNull() && ff["rate"].asDouble() > upper;
        const bool contrary = !missed.empty() || overRate;
        const std::string outcome = support ? "support" : contrary ? "contrary" : "null";
        std::string missedList;
        for (const auto& t : missed) missedList += (missedList.empty() ? "" : ", ") + t;
        Json thresholds = Json::object();
        thresholds["A"] = th["A"]["k"];
        thresholds["B"] = th["B"]["k"];
        Json missedJ = Json::array();
        for (const auto& t : missed) missedJ.push(Json(t));
        Json primary = Json::object();
        primary["metric"] = Json("mean per-song recall of the frozen guard on planted near-duplicates (cross-fit)");
        primary["estimate"] = Json(est);
        primary["interval"] = interval;
        primary["interval_method"] = Json("cluster_mean_t (t interval)");
        primary["n"] = Json(static_cast<std::int64_t>(vals.size()));
        primary["p_raw"] = e32guards::finiteOrNull(p);
        if (!std::isfinite(p)) note = Json("p not estimable (non-finite): " + xs::pyStr(note));
        primary["test"] = Json("cluster_mean_t one-sided (H1: mean per-song recall > 0.8)");
        primary["mu"] = in.c("MU");
        primary["support_raw"] = Json(support);
        primary["false_flag_upper"] = ffUpper;
        primary["mde"] = e32guards::finiteOrNull(in.c("D_MDE").asDouble() * sd);
        primary["mde_rule"] = Json("d 0.52 x per-song SD (recall units)");
        primary["per_song"] = perSong;
        primary["thresholds"] = thresholds;
        primary["missed_types"] = missedJ;
        if (truthy(note)) primary["note"] = note;
        Json res = Json::object();
        res["outcome"] = Json(outcome);
        res["primary"] = primary;
        res["secondary"] = secondary;
        res["secondaries"] = secs;
        if (outcome == "contrary") {
            std::string reason;
            if (!missed.empty()) reason = "no test copy found of type " + missedList;
            if (overRate)
                reason += (reason.empty() ? "" : "; ") + std::string("intended-reuse false-flag rate ") +
                          xs::pyFormatFixed(ff["rate"].asDouble(), 4) + " above 0.1";
            res["reason"] = Json(reason);
        } else if (support && !missed.empty()) {
            res["notes"] = Json("support predicate holds; types with recall 0: " + missedList);
        }
        return res;
    }

    EntryOutput full() {
        const auto cat = catalog();
        if (!routeMissing(cat).empty())
            throw EvidenceError(kExitValidation, "entry.validation.steps",
                                "the route stage refused this run; the full analysis has nothing to grade");
        const auto pairs = buildPairs();
        const auto rows = part2();
        if (next != callsList().size())
            throw EvidenceError(kExitValidation, "entry.validation.steps",
                                "steps.json lists " + std::to_string(callsList().size() - next) + " call(s) the old flow never makes (extra call)");
        out.result = grade(pairs, rows);
        return out;
    }
};

}  // namespace

EntryDef e32Entry() {
    EntryDef e;
    e.id = "E32";
    e.summary = "E32 near-duplicate guard calibration and album duplicate rate (MG-792; migrated by MG-942)";
    e.constants = constants();
    e.methods = {"cluster_mean_t", "wilson", "exact_mcnemar", "wilcoxon_signed_rank_exact", "hodges_lehmann",
                 "auc_mann_whitney", "sign_test"};
    e.needsRoot = true;
    e.stages = {"route"};
    e.analyze = [](const EntryInput& in) {
        EntryOutput out;
        E32 run(in, out);
        return in.stage == "route" ? run.route() : run.full();
    };
    return e;
}

}  // namespace mgevidence::entries
