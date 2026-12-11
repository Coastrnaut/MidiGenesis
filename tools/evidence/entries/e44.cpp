// E44 effective number of metrics on untouched realisations (MG-801, R6-149; migrated by MG-939, Round 7 M3): the
// analysis of scripts/experiments/e44/analysis.py up to the R7 rewrite (chore C19 census, chore C29 strict keys and
// "kept declared" status included), ported literally over recorded studio results.
//
// The step list checks the release binaries and the catalog, realises every song x seed x engine family with
// `studio validity matrix` (timeout 300 s), asks `entry step --entry E44 --step gate` whether the analysis goes on to
// the recorded-plan stratum (the old script returned before it when fewer than 2 songs or metrics remained or the
// duplicated-metric control did not cluster), and then realises the accepted recorded plans chosen by the R6-220
// loader (research K5). This file reads those recorded results and writes realisations.json, matrix.json and the
// result: the MG-718 Spearman matrix, eigenvalues and participation ratio, the two-stage song-cluster bootstrap with
// the fast ratio, the column-shuffle null, seed stability with the Rand index, the recorded-plan stratum, the MG-897
// family report, the C19 census and the exploratory duplicate-free sensitivity.
#include "entry.h"
#include "m3common.h"
#include "pyjson.h"

#include "midigenesis/analysis/experiment_stats.h"
#include "midigenesis/core/random.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <optional>
#include <set>

namespace mgevidence::entries {

namespace {

using mg::Json;
using m3::Call;
using m3::Reader;
namespace xs = mg::xstats;

const char* const kFamilies[] = {"declared", "primary", "alternate", "contrast"};
const char* const kCounts[] = {"engine_cells", "substituted", "kept_declared", "fallback", "authored_cells", "own_engine"};
constexpr const char* kCollapsed = "collapsed to fallback";
constexpr const char* kKept = "kept declared (no own-engine pick)";
constexpr const char* kDedupLabel = "exploratory sensitivity (duplicate realisations removed); never replaces the primary";
constexpr const char* kControl = "control.duplicate";
constexpr const char* kPlanLabel = "recorded LLM plans, each re-realised once (plans X8 already analysed)";
constexpr std::int64_t kSeed = 20261203;
constexpr std::int64_t kPlanSeed = 20261203;

std::vector<std::string> deviations() {
    return {
        "E44 method note: the four engine families are the rules of MG-897 (docs/lab/engineering/rounds/round6/contracts/"
        "engine-families.md, fixed before any E44 run): declared, primary, alternate and contrast; 24 songs x 5 seeds x 4 "
        "families = 480 realisations in 24 song clusters (MG-801's earlier 120-realisation mismatch no longer applies).",
        "E44 method note: `studio validity matrix` tabulates the registered metrics that are one number per realisation; "
        "the result reports its column count beside the registry size.",
        "E44 method note: the column-shuffle null uses 1,000 shuffles (seed 20261203) and the duplicated-metric control "
        "copies the first kept metric by name; the entry fixes neither.",
        "E44 method note: the recorded-plan stratum is a point estimate (no interval): plans cluster by prompt and the "
        "entry asks only for its effective number beside the primary.",
        "E44 method note: the bootstrap computes the participation ratio as k^2 over the sum of squared matrix entries, "
        "equal to the eigenvalue form (unit diagonal); research.r6_e44 keeps it equal to the toolkit.",
    };
}

std::vector<Constant> constants() {
    Json seeds = Json::array();
    for (std::int64_t s = 20261203; s <= 20261207; ++s) seeds.push(Json(s));
    Json devs = Json::array();
    for (const auto& d : deviations()) devs.push(Json(d));
    std::vector<std::string> fam(std::begin(kFamilies), std::end(kFamilies));
    std::vector<std::string> counts(std::begin(kCounts), std::end(kCounts));
    return {
        {"SONGS", Json("tests/fixtures/r6/main/songs"), false},
        {"SEEDS", seeds, true},
        {"FAMILIES", m3::strArray(fam), false},
        {"FAMILY_COUNTS", m3::strArray(counts), false},
        {"COLLAPSED", Json(kCollapsed), false},
        {"KEPT", Json(kKept), false},
        {"DEDUP_LABEL", Json(kDedupLabel), false},
        {"SEED", Json(kSeed), false},
        {"RESAMPLES", Json(std::int64_t{xs::kBootstrapResamples}), true},
        {"NULL_SHUFFLES", Json(std::int64_t{1000}), true},
        {"PLAN_SEED", Json(kPlanSeed), false},
        {"CONTROL", Json(kControl), false},
        {"TIMEOUT", Json(std::int64_t{300}), false},
        {"DEVIATIONS", devs, false},
    };
}

std::string seedText(const Json& s) { return m3::gfmt(s); }  // an int seed prints as str(int)

// One realisation row as the old `realise` returned it.
struct Row {
    std::string unit;
    Json seed;
    Json family;  // string or null (recorded plans)
    std::string status;
    Json pieceSha, notes, counts, fallbacks, values;  // null unless observed
    std::vector<std::string> skipped;
    Json manifest = Json::object();
    bool observed() const { return status == "observed"; }
    std::string notesText() const { return notes.isString() ? notes.asString() : std::string(); }  // "" = no hash
};

using Cols = std::vector<std::vector<double>>;  // column-major values over `columns` (NaN = unknown)

// stats.py `_finite`-style read of one value: None/missing -> NaN; a number -> float(x); anything else would have raised
// in the old `math.isfinite` (condition 5: the same runner failure, exit 5 here).
double valueOf(const Json& values, const std::string& m, const std::string& where) {
    if (!values.isObject() || !values.contains(m)) return xs::kNaN;
    const Json& v = values[m];
    if (v.isNull()) return xs::kNaN;
    if (!xs::isPyNumber(v))
        throw EvidenceError(kExitValidation, "entry.validation.key_type", where + ": metric " + m + " is not a number");
    return xs::pyNumber(v);
}

std::string key8(std::size_t i) {
    char buf[24];
    std::snprintf(buf, sizeof buf, "%010zu", i);
    return buf;
}

// `correlation_matrix(table_of(rows, metrics))`: row index keys (zero-padded so the sorted order is the numeric one).
Json matrixOf(const std::vector<const Json*>& rows, const std::vector<std::string>& metrics) {
    xs::MetricTable t;
    for (const auto& m : metrics) {
        auto& col = t[m];
        for (std::size_t i = 0; i < rows.size(); ++i) col[key8(i)] = valueOf(*rows[i], m, "values");
    }
    return xs::correlationMatrix(t);
}

std::vector<std::string> namesOf(const Json& mat) { return m3::strList(mat["metrics"]); }

std::vector<std::vector<double>> rhoOf(const Json& mat) {
    std::vector<std::vector<double>> rho;
    for (const auto& row : mat["rho"].asArray()) {
        std::vector<double> r;
        for (const auto& v : row.asArray()) r.push_back(v.isNumber() ? v.asDouble() : xs::kNaN);
        rho.push_back(r);
    }
    return rho;
}

Json clean(double x) { return std::isnan(x) ? Json() : Json(x); }

Json cleanRho(const Json& rho) {
    Json out = Json::array();
    for (const auto& row : rho.asArray()) {
        Json r = Json::array();
        for (const auto& v : row.asArray()) r.push(v.isNumber() && std::isnan(v.asDouble()) ? Json() : v);
        out.push(r);
    }
    return out;
}

// `fast_ratio`: k^2 / sum(rho^2) with the toolkit's exclusions and pairwise deletion (sums as CPython's sum()).
double fastRatio(const Cols& cols, std::size_t n) {
    if (n == 0) return xs::kNaN;
    std::vector<std::vector<double>> full;
    std::vector<std::map<std::size_t, double>> raw, part;
    std::vector<double> buf;
    for (const auto& col : cols) {
        std::map<std::size_t, double> have;
        std::set<double> distinct;
        for (std::size_t i = 0; i < n; ++i)
            if (std::isfinite(col[i])) {
                have[i] = col[i];
                distinct.insert(col[i]);
            }
        if (1.0 - static_cast<double>(have.size()) / static_cast<double>(n) > xs::kMaxUnknownShare || distinct.size() < 2)
            continue;
        if (have.size() == n) {
            std::vector<double> vals(col.begin(), col.begin() + static_cast<std::ptrdiff_t>(n));
            const std::vector<double> rk = xs::ranks(vals);
            const double mu = xs::pySum(rk) / static_cast<double>(n);
            std::vector<double> z(n);
            buf.assign(n, 0.0);
            for (std::size_t i = 0; i < n; ++i) {
                z[i] = rk[i] - mu;
                buf[i] = z[i] * z[i];
            }
            const double norm = std::sqrt(xs::pySum(buf));
            for (auto& x : z) x = x / norm;
            full.push_back(std::move(z));
            raw.push_back(std::move(have));
        } else {
            part.push_back(std::move(have));
        }
    }
    const std::size_t k = full.size() + part.size();
    if (k == 0) return xs::kNaN;
    double ss = static_cast<double>(k);
    buf.assign(n, 0.0);
    for (std::size_t i = 0; i < full.size(); ++i)
        for (std::size_t j = i + 1; j < full.size(); ++j) {
            for (std::size_t t = 0; t < n; ++t) buf[t] = full[i][t] * full[j][t];
            const double r = xs::pySum(buf);
            ss += 2.0 * r * r;
        }
    auto pair = [&](const std::map<std::size_t, double>& a, const std::map<std::size_t, double>& b) {
        std::vector<double> x, y;
        for (const auto& [s, v] : a) {
            auto it = b.find(s);
            if (it != b.end()) {
                x.push_back(v);
                y.push_back(it->second);
            }
        }
        const double r = x.size() >= 2 ? xs::spearman(x, y) : xs::kNaN;
        if (!std::isnan(r)) ss += 2.0 * r * r;
    };
    for (std::size_t i = 0; i < part.size(); ++i) {
        for (const auto& b : raw) pair(part[i], b);
        for (std::size_t j = i + 1; j < part.size(); ++j) pair(part[i], part[j]);
    }
    return static_cast<double>(k * k) / ss;
}

// `block`: eigenvalue profile, components at 80% and 90%, Kaiser count, clusters, partners.
Json block(const std::vector<std::string>& names, const std::vector<std::vector<double>>& rho, const Json& eff) {
    std::vector<double> eig = m3::numList(eff["eigenvalues"]);
    const double total = xs::pySum(eig);
    double run = 0.0;
    std::optional<std::int64_t> c80, c90;
    for (std::size_t i = 0; i < eig.size(); ++i) {
        run += eig[i];
        if (!c80 && total > 0 && run / total >= 0.8 - 1e-12) c80 = static_cast<std::int64_t>(i + 1);
        if (!c90 && total > 0 && run / total >= 0.9 - 1e-12) c90 = static_cast<std::int64_t>(i + 1);
    }
    Json partners = Json::object();
    for (std::size_t i = 0; i < names.size(); ++i) {
        Json p = Json::array();
        for (std::size_t j = 0; j < names.size(); ++j)
            if (j != i && !std::isnan(rho[i][j]) && std::fabs(rho[i][j]) >= xs::kRedundantRho) p.push(Json(names[j]));
        if (!p.asArray().empty()) partners[names[i]] = p;
    }
    Json clusters = Json::array();
    const Json groups = xs::clustersAt(names, rho);  // kept alive for the loop
    for (const auto& c : groups.asArray())
        if (c.asArray().size() > 1) clusters.push(c);
    Json b = Json::object();
    b["eigenvalues"] = eff["eigenvalues"];
    b["participation_ratio"] = eff["participation_ratio"];
    b["kaiser"] = eff["kaiser"];
    b["components_80"] = c80 ? Json(*c80) : Json();
    b["components_90"] = c90 ? Json(*c90) : Json();
    b["clusters"] = clusters;
    b["n_clusters"] = eff["clusters_08"];
    b["partners"] = partners;
    return b;
}

Json randIndex(const std::vector<std::string>& names, const Json& a, const Json& b) {
    std::map<std::string, std::size_t> la, lb;
    std::size_t i = 0;
    for (const auto& c : a.asArray()) {
        for (const auto& m : c.asArray()) la[m.asString()] = i;
        ++i;
    }
    i = 0;
    for (const auto& c : b.asArray()) {
        for (const auto& m : c.asArray()) lb[m.asString()] = i;
        ++i;
    }
    std::vector<std::string> ms;
    for (const auto& m : names)
        if (la.count(m) && lb.count(m)) ms.push_back(m);
    std::int64_t agree = 0, pairs = 0;
    for (std::size_t x = 0; x < ms.size(); ++x)
        for (std::size_t y = x + 1; y < ms.size(); ++y) {
            ++pairs;
            agree += (la[ms[x]] == la[ms[y]]) == (lb[ms[x]] == lb[ms[y]]) ? 1 : 0;
        }
    if (pairs == 0) return Json();
    return Json(static_cast<double>(agree) / static_cast<double>(pairs));
}

struct E44 {
    const EntryInput& in;
    EntryOutput& out;
    Reader rd{in, out};
    std::vector<std::string> columns;

    // `realise`: one recorded `validity matrix` call.
    Row realise(const Json& call, const std::string& unit, const Json& seed, const Json& family) {
        Row r;
        r.unit = unit;
        r.seed = seed;
        r.family = family;
        const std::string key = unit + "|" + seedText(seed) + (family.isString() ? "|" + family.asString() : "");
        const Call c = rd.call(call, key);
        if (!c.refused.empty()) {  // MG-909: a technical-failure record, the realisation excluded
            rd.exclude(key, "recorded input " + c.refused);
            out.technicalFailures.push(technicalFailure(c.path, c.refused));
            r.status = "excluded";
            return r;
        }
        const Json* res = nullptr;
        if (!c.timeout() && c.code() == 0 && c.env && c.env->isObject() && c.env->contains("result") &&
            !(*c.env)["result"].isNull())
            res = &(*c.env)["result"];
        const bool pieces = res && res->isObject() && res->contains("pieces") && (*res)["pieces"].isArray() &&
                            !(*res)["pieces"].asArray().empty();
        if (!pieces) {
            if (c.timeout() || c.code() == 1 || !c.env) {
                rd.exclude(key, c.timeout() ? "timeout" : "crash exit " + std::to_string(c.code()));
                r.status = "excluded";
            } else {
                r.status = "refused exit " + std::to_string(c.code());
            }
            return r;
        }
        const std::string where = "studio validity matrix " + key;
        const Json& piece = (*res)["pieces"].asArray()[0];
        r.status = "observed";
        r.pieceSha = need(piece, "piece_sha256", "result.pieces[0]", c.path);
        const Json& cols = needArray(*res, "columns", "result", c.path);
        const Json& vals = needArray(piece, "values", "result.pieces[0]", c.path);
        r.values = Json::object();
        const std::size_t nz = std::min(cols.asArray().size(), vals.asArray().size());
        for (std::size_t i = 0; i < nz; ++i) {
            if (!cols.asArray()[i].isString())
                throw EvidenceError(kExitValidation, "entry.validation.key_type", where + ": a column name is not a string");
            r.values[cols.asArray()[i].asString()] = vals.asArray()[i];
        }
        for (const auto& s : needArray(*res, "skipped", "result", c.path).asArray()) {
            if (!s.isString())
                throw EvidenceError(kExitValidation, "entry.validation.key_type", where + ": a skipped item is not a string");
            r.skipped.push_back(s.asString());
        }
        r.manifest = needObject(*res, "manifest", "result", c.path);
        if (family.isString()) {  // chore C29: required with --engine-family (src/cli/studio/studio_validity.cpp familyJson)
            const Json& fam = needObject(*res, "engine_family", "result", c.path);
            r.counts = Json::object();
            for (const char* k : kCounts) r.counts[k] = need(fam, k, "result.engine_family", c.path);
            r.fallbacks = needArray(fam, "fallbacks", "result.engine_family", c.path);
            r.notes = need(fam, "notes_sha256", "result.engine_family", c.path);
        } else {
            r.counts = Json::object();
            for (const char* k : kCounts) r.counts[k] = Json();
            r.fallbacks = Json::array();
            r.notes = Json();
        }
        return r;
    }

    Cols colsOf(const std::vector<const Json*>& rows) const {
        Cols cols(columns.size(), std::vector<double>(rows.size()));
        for (std::size_t m = 0; m < columns.size(); ++m)
            for (std::size_t i = 0; i < rows.size(); ++i) cols[m][i] = valueOf(*rows[i], columns[m], "values");
        return cols;
    }

    // `cluster_bootstrap_ci(clusters, fast_ratio, RESAMPLES, SEED, 0.95)`: (estimate, interval, undefined).
    Json boot(const std::vector<std::vector<const Json*>>& clusters) {
        out.clusterBootstraps.push(Json(static_cast<std::int64_t>(clusters.size())));  // MG-721
        std::vector<std::size_t> sizes;
        std::vector<const Json*> units;
        for (const auto& c : clusters) {
            sizes.push_back(c.size());
            units.insert(units.end(), c.begin(), c.end());
        }
        const int resamples = static_cast<int>(in.c("RESAMPLES").asInt());
        const Cols allCols = colsOf(units);
        std::vector<std::size_t> offset(clusters.size(), 0);
        for (std::size_t i = 1; i < clusters.size(); ++i) offset[i] = offset[i - 1] + sizes[i - 1];
        Cols draw(columns.size());
        const xs::BootValues b = xs::bootClusterIndexed(
            [&](const std::vector<std::pair<std::size_t, std::size_t>>& idx) {
                for (std::size_t m = 0; m < columns.size(); ++m) {
                    draw[m].resize(idx.size());
                    for (std::size_t t = 0; t < idx.size(); ++t) draw[m][t] = allCols[m][offset[idx[t].first] + idx[t].second];
                }
                return fastRatio(draw, idx.size());
            },
            resamples, static_cast<std::uint64_t>(kSeed), sizes);
        const auto [lo, hi] = xs::limits(b.values, 0.95);
        Json r = Json::object();
        r["estimate"] = Json(fastRatio(allCols, units.size()));
        Json iv = Json::array();
        iv.push(Json(lo));
        iv.push(Json(hi));
        r["interval"] = iv;
        r["undefined"] = Json(b.undefined);
        return r;
    }

    Json shuffleNull(const std::vector<const Json*>& rows) const {
        mg::RandomStream rng(static_cast<std::uint64_t>(kSeed));
        const std::int64_t shuffles = in.c("NULL_SHUFFLES").asInt();
        const Cols cols = colsOf(rows);
        std::vector<double> vals;
        Cols perm(cols.size());
        for (std::int64_t s = 0; s < shuffles; ++s) {
            for (std::size_t m = 0; m < cols.size(); ++m) {
                perm[m] = cols[m];
                auto& c = perm[m];
                for (std::size_t i = c.size() - (c.empty() ? 0 : 1); i > 0; --i) {  // Fisher-Yates
                    const auto j = static_cast<std::size_t>(rng.below(i + 1));
                    std::swap(c[i], c[j]);
                }
            }
            const double v = fastRatio(perm, rows.size());
            if (!std::isnan(v)) vals.push_back(v);
        }
        auto q = [&](double p) { return vals.empty() ? Json() : Json(xs::quantile7(vals, p)); };
        Json r = Json::object();
        r["shuffles"] = Json(shuffles);
        r["defined"] = Json(static_cast<std::int64_t>(vals.size()));
        r["median"] = q(0.5);
        r["p2_5"] = q(0.025);
        r["p97_5"] = q(0.975);
        r["seed"] = Json(kSeed);
        return r;
    }

    Json recordedPlans() {
        const Json& rec = need(in.steps, "recorded", "steps", "steps.json");
        if (!rec.isObject())
            throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json: recorded is not an object after the gate");
        if (!rec.contains("plans")) {  // the loader's not_estimable record (sources absent or corpus not readable)
            Json r = rec;
            r["label"] = Json(kPlanLabel);
            return r;
        }
        Json plans = Json::array();
        std::vector<Row> rows;
        for (const auto& p : needArray(rec, "plans", "steps.recorded", "steps.json").asArray()) {
            const std::string id = needString(p, "id", "steps.recorded.plans[]", "steps.json").asString();
            Row row = realise(need(p, "call", "steps.recorded.plans[]", "steps.json"), "plan:" + id, Json(kPlanSeed), Json());
            Json e = Json::object();
            e["id"] = Json(id);
            for (const char* k : {"arm", "provider", "label"}) e[k] = need(p, k, "steps.recorded.plans[]", "steps.json");
            e["status"] = Json(row.status);
            plans.push(e);
            if (row.observed()) rows.push_back(std::move(row));
        }
        std::vector<const Json*> vals;
        for (const auto& r : rows) vals.push_back(&r.values);
        const Json mat = vals.empty() ? Json() : matrixOf(vals, columns);
        const std::size_t nm = vals.empty() ? 0 : mat["metrics"].asArray().size();
        if (rows.size() < 2 || nm < 2) {
            Json r = Json::object();
            r["status"] = Json("not_estimable");
            r["label"] = Json(kPlanLabel);
            r["plans"] = plans;
            r["reason"] = Json(std::to_string(rows.size()) + " plan(s) realised, " + std::to_string(nm) + " metric(s) kept");
            return r;
        }
        const auto names = namesOf(mat);
        const auto rho = rhoOf(mat);
        Json r = block(names, rho, xs::effectiveNumber(names, rho));
        r["status"] = Json("observed");
        r["label"] = Json(kPlanLabel);
        r["plans"] = plans;
        r["n_plans"] = Json(static_cast<std::int64_t>(rows.size()));
        r["excluded"] = mat["excluded"];
        return r;
    }
};

// ------------------------------------------------------------------------------------------- census and families
using DupMap = std::map<std::tuple<std::string, std::int64_t, std::string>, std::set<std::string>>;

DupMap dupKeys(const std::vector<const Row*>& obs) {
    DupMap seen;
    for (const Row* r : obs)
        if (!r->notesText().empty()) seen[{r->unit, r->seed.asInt(), r->notesText()}].insert(r->family.asString());
    DupMap out;
    for (auto& [k, v] : seen)
        if (v.size() > 1) out[k] = v;
    return out;
}

std::int64_t countOf(const Row& r, const char* k) {
    if (!r.counts.isObject() || !r.counts.contains(k) || r.counts[k].isNull()) return 0;
    const Json& v = r.counts[k];
    if (!v.isInt())
        throw EvidenceError(kExitValidation, "entry.validation.key_type", std::string("engine_family.") + k + " is not an integer");
    return v.asInt();
}

Json census(const std::vector<const Row*>& obs) {
    const DupMap dups = dupKeys(obs);
    Json fams = Json::object();
    Json collapsed = Json::array(), kept = Json::array();
    for (const char* f : kFamilies) {
        std::vector<const Row*> rows;
        for (const Row* r : obs)
            if (r->family.asString() == f) rows.push_back(r);
        Json songs = Json::object();
        std::int64_t own = 0, fbRows = 0, dupTotal = 0, picks = 0;
        std::map<std::string, std::int64_t> songOwn;
        for (const Row* r : rows) {
            if (!songs.contains(r->unit)) {
                Json s = Json::object();
                s["own_engine"] = Json(std::int64_t{0});
                s["fallback_cells"] = Json(std::int64_t{0});
                s["refusals"] = Json::object();
                s["duplicates"] = Json(std::int64_t{0});
                songs[r->unit] = s;
            }
            Json& s = songs[r->unit];
            s["own_engine"] = Json(s["own_engine"].asInt() + countOf(*r, "own_engine"));
            s["fallback_cells"] = Json(s["fallback_cells"].asInt() + static_cast<std::int64_t>(r->fallbacks.asArray().size()));
            for (const auto& fb : r->fallbacks.asArray()) {
                const std::string key = xs::pyStr(need(fb, "refusing_engine", "engine_family.fallbacks[]", "recorded")) + " [" +
                                        xs::pyStr(need(fb, "diagnostic", "engine_family.fallbacks[]", "recorded")) + "]";
                Json& ref = s["refusals"];
                ref[key] = Json((ref.contains(key) ? ref[key].asInt() : 0) + 1);
            }
            const bool dup = dups.count({r->unit, r->seed.asInt(), r->notesText()}) > 0 && !r->notesText().empty();
            s["duplicates"] = Json(s["duplicates"].asInt() + (dup ? 1 : 0));
            picks += countOf(*r, "engine_cells") - countOf(*r, "kept_declared");
        }
        Json noContrast = Json::array();
        for (const auto& [u, s] : songs.asObject()) {
            own += s["own_engine"].asInt();
            fbRows += s["fallback_cells"].asInt();
            dupTotal += s["duplicates"].asInt();
            if (s["own_engine"].asInt() == 0) noContrast.push(Json(u));
        }
        const std::string status = rows.empty() || own ? "own engine" : (fbRows && fbRows == picks) ? kCollapsed : kKept;
        Json e = Json::object();
        e["own_engine"] = Json(own);
        e["fallback_cells"] = Json(fbRows);
        e["duplicate_realisations"] = Json(dupTotal);
        e["no_contrast_songs"] = noContrast;
        e["status"] = Json(status);
        e["per_song"] = songs;
        fams[f] = e;
        if (status == kCollapsed) collapsed.push(Json(f));
        if (status == kKept) kept.push(Json(f));
    }
    std::int64_t hashed = 0;
    std::set<std::tuple<std::string, std::int64_t, std::string>> distinct;
    for (const Row* r : obs)
        if (!r->notesText().empty()) {
            ++hashed;
            distinct.insert({r->unit, r->seed.asInt(), r->notesText()});
        }
    Json groups = Json::array();
    for (const auto& [k, v] : dups) {
        Json g = Json::object();
        g["unit"] = Json(std::get<0>(k));
        g["seed"] = Json(std::get<1>(k));
        g["families"] = m3::strArray(std::vector<std::string>(v.begin(), v.end()));
        groups.push(g);
    }
    Json c = Json::object();
    c["per_family"] = fams;
    c["collapsed"] = collapsed;
    c["kept_declared"] = kept;
    c["realisations"] = Json(static_cast<std::int64_t>(obs.size()));
    c["hashed"] = Json(hashed);
    c["distinct"] = Json(static_cast<std::int64_t>(distinct.size()));
    c["duplicate_groups"] = groups;
    c["note"] = Json("fallback cells stay in the registered primary; duplicates are equal realised-note hashes "
                     "(notes_sha256) of two families on the same song and seed");
    return c;
}

Json familyReport(const EntryInput& in, const std::vector<Row>& reals, const std::vector<const Row*>& obs, std::size_t nSongs) {
    Json per = Json::object();
    for (const char* f : kFamilies) {
        std::vector<const Row*> rows;
        for (const Row* r : obs)
            if (r->family.asString() == f) rows.push_back(r);
        Json e = Json::object();
        for (const char* k : kCounts) {
            std::int64_t s = 0;
            for (const Row* r : rows) s += countOf(*r, k);
            e[k] = Json(s);
        }
        e["observed"] = Json(static_cast<std::int64_t>(rows.size()));
        std::int64_t planned = 0;
        for (const auto& r : reals) planned += r.family.isString() && r.family.asString() == f ? 1 : 0;
        e["planned"] = Json(planned);
        std::set<std::string> shas;
        for (const Row* r : rows) shas.insert(xs::pyStr(r->pieceSha));
        e["distinct_realisations"] = Json(static_cast<std::int64_t>(shas.size()));
        Json perSong = Json::object();
        std::set<std::string> units;
        for (const Row* r : rows) units.insert(r->unit);
        for (const auto& u : units) {
            Json s = Json::object();
            for (const char* k : {"kept_declared", "fallback", "authored_cells"}) {
                std::int64_t v = 0;
                for (const Row* r : rows)
                    if (r->unit == u) v += countOf(*r, k);
                s[k] = Json(v);
            }
            perSong[u] = s;
        }
        e["per_song"] = perSong;
        per[f] = e;
    }
    std::set<std::string> clusters;
    for (const Row* r : obs) clusters.insert(r->unit);
    const auto nSeeds = in.c("SEEDS").asArray().size();
    Json rep = Json::object();
    rep["families"] = m3::strArray(std::vector<std::string>(std::begin(kFamilies), std::end(kFamilies)));
    rep["seeds"] = in.c("SEEDS");
    rep["songs"] = Json(static_cast<std::int64_t>(nSongs));
    rep["planned_rows"] = Json(static_cast<std::int64_t>(reals.size()));
    rep["expected_rows"] = Json(static_cast<std::int64_t>(nSongs * nSeeds * 4));
    rep["observed_rows"] = Json(static_cast<std::int64_t>(obs.size()));
    rep["clusters"] = Json(static_cast<std::int64_t>(clusters.size()));
    rep["per_family"] = per;
    rep["census"] = census(obs);
    return rep;
}

// ------------------------------------------------------------------------------------------------- the analysis
struct State {
    std::vector<Row> reals;
    std::vector<const Row*> obs;
    std::map<std::string, std::vector<const Row*>> bySong;  // sorted by song, rows in observation order
    Json mat, control, coverage = Json::array();
    std::vector<std::string> names;
    std::vector<std::vector<double>> rho;
    std::optional<Json> early;  // a not_estimable result that ends the analysis
    int stage = 0;              // 0 no release, 1 no command, 2 too few songs or metrics, 3 control void, 4 go on
};

Json oneCoverage(const std::string& arm, const std::string& status) {
    Json c = Json::object();
    c["arm"] = Json(arm);
    c["status"] = Json(status);
    return c;
}

Json notEstimable(const std::string& reason, Json coverage) {
    Json r = Json::object();
    r["outcome"] = Json("not_estimable");
    r["reason"] = Json(reason);
    r["coverage"] = std::move(coverage);
    return r;
}

// Everything up to the control check (shared by `analyze` and the `gate` step); writes nothing.
State prefix(E44& x) {
    const EntryInput& in = x.in;
    State st;
    const Json& steps = in.steps;
    if (!need(steps, "release", "steps", "steps.json").asBool()) {
        st.early = notEstimable("no binaries for configuration release", Json(mg::JsonArray{oneCoverage("release", "no_binaries")}));
        st.stage = 0;
        return st;
    }
    {
        const Call c = x.rd.call(need(steps, "catalog_call", "steps", "steps.json"), "catalog");
        if (!c.refused.empty())
            throw EvidenceError(kExitRefused, "entry.refused." + c.refused, "studio --help: " + c.refused + " " + c.path);
        bool found = false;
        if (c.env && c.env->isObject() && c.env->contains("result") && (*c.env)["result"].isObject())
            for (const auto& cmd : needArray((*c.env)["result"], "commands", "result", c.path).asArray())
                found = found || (needString(cmd, "id", "result.commands[]", c.path).asString() == "validity matrix");
        if (!found) {
            st.early = notEstimable("midigenesis_ws (release) has no studio validity matrix",
                                    Json(mg::JsonArray{oneCoverage("catalog", "missing validity matrix")}));
            st.stage = 1;
            return st;
        }
    }
    for (const auto& r : needArray(steps, "reals", "steps", "steps.json").asArray())
        st.reals.push_back(x.realise(need(r, "call", "steps.reals[]", "steps.json"),
                                     needString(r, "unit", "steps.reals[]", "steps.json").asString(),
                                     need(r, "seed", "steps.reals[]", "steps.json"), need(r, "family", "steps.reals[]", "steps.json")));
    for (const auto& r : st.reals) {
        st.coverage.push(oneCoverage(r.unit + "|" + seedText(r.seed) + "|" + r.family.asString(), r.status));
        if (r.observed()) {
            st.obs.push_back(&r);
            st.bySong[r.unit].push_back(&r);
        }
    }
    std::set<std::string> cols;
    for (const Row* r : st.obs)
        for (const auto& [m, _] : r->values.asObject()) cols.insert(m);
    x.columns.assign(cols.begin(), cols.end());
    std::vector<const Json*> vals;
    for (const Row* r : st.obs) vals.push_back(&r->values);
    st.mat = vals.empty() ? Json() : matrixOf(vals, x.columns);
    st.names = vals.empty() ? std::vector<std::string>{} : namesOf(st.mat);
    if (st.bySong.size() < 2 || st.names.size() < 2) {
        st.early = notEstimable(std::to_string(st.bySong.size()) + " song(s) and " + std::to_string(st.names.size()) +
                                    " metric(s) remain (2 of each needed)", st.coverage);
        st.stage = 2;
        return st;
    }
    st.rho = rhoOf(st.mat);
    // the duplicated-metric control: the first kept metric entered again under CONTROL
    const std::string src = st.names[0];
    std::vector<Json> rowsC;
    for (const Row* r : st.obs) {
        Json v = r->values;
        v[kControl] = r->values.contains(src) ? r->values[src] : Json();
        rowsC.push_back(std::move(v));
    }
    std::vector<const Json*> pc;
    for (const auto& v : rowsC) pc.push_back(&v);
    std::vector<std::string> colsC = x.columns;
    colsC.push_back(kControl);
    const Json matC = matrixOf(pc, colsC);
    const auto namesC = namesOf(matC);
    const auto rhoC = rhoOf(matC);
    std::optional<std::size_t> is, ic;
    for (std::size_t i = 0; i < namesC.size(); ++i) {
        if (namesC[i] == src) is = i;
        if (namesC[i] == kControl) ic = i;
    }
    const double rc = is && ic ? rhoC[*is][*ic] : xs::kNaN;
    bool together = false;
    const Json groupsC = xs::clustersAt(namesC, rhoC);  // kept alive for the loop
    for (const auto& c : groupsC.asArray()) {
        const auto ms = m3::strList(c);
        together = together || (std::count(ms.begin(), ms.end(), src) && std::count(ms.begin(), ms.end(), kControl));
    }
    st.control = Json::object();
    st.control["metric"] = Json(src);
    st.control["rho"] = clean(rc);
    st.control["clustered"] = Json(together);
    const bool holds = together && !std::isnan(rc) && std::fabs(std::fabs(rc) - 1.0) <= 1e-12;
    st.control["holds"] = Json(holds);
    if (!holds) {
        Json r = notEstimable("duplicated-metric control did not cluster (" + src + ": rho " +
                                  (std::isnan(rc) ? std::string("None") : xs::pyRepr(rc)) + "); the analysis is void",
                              st.coverage);
        Json sec = Json::object();
        sec["control"] = st.control;
        r["secondary"] = sec;
        st.early = r;
        st.stage = 3;
        return st;
    }
    st.stage = 4;
    return st;
}

Json realisationsDoc(const std::vector<Row>& reals) {
    Json a = Json::array();
    for (const auto& r : reals) {
        Json o = Json::object();
        o["unit"] = Json(r.unit);
        o["seed"] = r.seed;
        o["family"] = r.family;
        o["status"] = Json(r.status);
        o["piece_sha256"] = r.pieceSha;
        o["notes_sha256"] = r.notes;
        o["counts"] = r.counts;
        o["fallbacks"] = r.fallbacks;
        o["values"] = r.values;
        a.push(o);
    }
    return a;
}

void writeLine(const EntryInput& in, EntryOutput& out, const std::string& name, const Json& doc) {
    const std::string text = pyDumpsLine(doc);
    if (!writeText(in.runDir / pathFromUtf8(name), text)) throw EvidenceError(kExitIo, "entry.io.write", "cannot write " + name);
    out.written[name] = Json(*fileSha256(in.runDir / pathFromUtf8(name)));
}

Json dedupSensitivity(E44& x, const std::vector<const Row*>& obs) {
    std::vector<const Row*> kept;
    std::set<std::string> seen;
    for (const Row* r : obs) {
        const std::string k = r->unit + "\x1f" + seedText(r->seed) + "\x1f" +
                              (r->notesText().empty() ? "f:" + r->family.asString() : "n:" + r->notesText());
        if (seen.insert(k).second) kept.push_back(r);
    }
    std::map<std::string, std::vector<const Json*>> bySong;
    std::vector<const Json*> vals;
    for (const Row* r : kept) {
        bySong[r->unit].push_back(&r->values);
        vals.push_back(&r->values);
    }
    const Json mat = matrixOf(vals, x.columns);
    const auto names = namesOf(mat);
    Json r = Json::object();
    r["label"] = Json(kDedupLabel);
    if (bySong.size() < 2 || names.size() < 2) {
        r["status"] = Json("not_estimable");
        r["n_realisations"] = Json(static_cast<std::int64_t>(kept.size()));
        return r;
    }
    const auto rho = rhoOf(mat);
    const Json eff = xs::effectiveNumber(names, rho);
    std::vector<std::vector<const Json*>> clusters;
    for (const auto& [_, v] : bySong) clusters.push_back(v);
    const Json b = x.boot(clusters);
    r["status"] = Json("observed");
    r["estimate"] = eff["participation_ratio"];
    r["interval"] = b["interval"];
    r["resamples"] = x.in.c("RESAMPLES");
    r["seed"] = Json(kSeed);
    r["n_realisations"] = Json(static_cast<std::int64_t>(kept.size()));
    r["removed"] = Json(static_cast<std::int64_t>(obs.size() - kept.size()));
    r["n_metrics"] = Json(static_cast<std::int64_t>(names.size()));
    return r;
}

void checkConstants(const EntryInput& in) {
    for (const auto& s : in.c("SEEDS").asArray())
        if (!s.isInt()) throw EvidenceError(kExitValidation, "entry.validation.override_value", "SEEDS: integers only");
    for (const char* k : {"RESAMPLES", "NULL_SHUFFLES"})
        if (!in.c(k).isInt() || in.c(k).asInt() < 1)
            throw EvidenceError(kExitValidation, "entry.validation.override_value", std::string(k) + ": a positive integer");
}

EntryOutput analyze(const EntryInput& in) {
    checkConstants(in);
    EntryOutput out;
    E44 x{in, out};
    State st = prefix(x);
    if (st.stage >= 2) writeRunJson(in, out, "realisations.json", realisationsDoc(st.reals));
    if (st.stage >= 3) {
        Json m = Json::object();
        m["metrics"] = st.mat["metrics"];
        m["rho"] = cleanRho(st.mat["rho"]);
        m["n"] = st.mat["n"];
        writeLine(in, out, "matrix.json", m);
    }
    if (st.early) {
        out.result = *st.early;
        return out;
    }
    const Json eff = xs::effectiveNumber(st.names, st.rho);
    Json mainBlock = block(st.names, st.rho, eff);
    const Json clusters = xs::clustersAt(st.names, st.rho);
    std::vector<std::vector<const Json*>> cl;
    for (const auto& [_, rows] : st.bySong) {
        std::vector<const Json*> v;
        for (const Row* r : rows) v.push_back(&r->values);
        cl.push_back(v);
    }
    const Json b = x.boot(cl);
    Json stability = Json::array();
    for (const auto& s : in.c("SEEDS").asArray()) {
        std::vector<const Json*> rows;
        for (const Row* r : st.obs)
            if (r->seed.asInt() == s.asInt()) rows.push_back(&r->values);
        const Json ms = rows.size() >= 2 ? matrixOf(rows, x.columns) : Json();
        const auto nm = rows.size() >= 2 ? namesOf(ms) : std::vector<std::string>{};
        Json e = Json::object();
        e["seed"] = s;
        e["n"] = Json(static_cast<std::int64_t>(rows.size()));
        if (nm.size() < 2) {
            e["clusters"] = Json();
            e["rand_index"] = Json();
        } else {
            const Json c2 = xs::clustersAt(nm, rhoOf(ms));
            std::int64_t multi = 0;
            for (const auto& c : c2.asArray()) multi += c.asArray().size() > 1 ? 1 : 0;
            e["clusters"] = Json(multi);
            e["rand_index"] = randIndex(st.names, clusters, c2);
        }
        stability.push(e);
    }
    Json man = Json::object();
    for (const Row* r : st.obs)
        if (r->manifest.isObject() && !r->manifest.asObject().empty()) {
            man = r->manifest;
            break;
        }
    std::set<std::string> skipped;
    for (const Row* r : st.obs) skipped.insert(r->skipped.begin(), r->skipped.end());
    std::vector<const Json*> obsVals;
    for (const Row* r : st.obs) obsVals.push_back(&r->values);
    Json sec = mainBlock;
    sec["excluded"] = st.mat["excluded"];
    sec["control"] = st.control;
    sec["null"] = x.shuffleNull(obsVals);
    sec["stability"] = stability;
    sec["stability_note"] = Json("cross-referenced to E09; never replaces it");
    sec["recorded_plans"] = x.recordedPlans();
    sec["product_skipped"] = m3::strArray(std::vector<std::string>(skipped.begin(), skipped.end()));
    sec["bootstrap_estimate_fast"] = b["estimate"];
    sec["fast_minus_toolkit"] = Json(b["estimate"].asDouble() - eff["participation_ratio"].asDouble());
    sec.mutObject().erase("participation_ratio");
    const std::size_t nSongs = needArray(in.steps, "songs", "steps", "steps.json").asArray().size();
    sec["families"] = familyReport(in, st.reals, st.obs, nSongs);
    sec["dedup_sensitivity"] = dedupSensitivity(x, st.obs);
    Json pr = Json::object();
    pr["metric"] = Json("participation ratio of the Spearman matrix over untouched realisations");
    pr["estimate"] = eff["participation_ratio"];
    pr["interval"] = b["interval"];
    pr["level"] = Json(0.95);
    pr["method"] = Json("cluster_bootstrap_ci (songs, then realisations)");
    pr["resamples"] = in.c("RESAMPLES");
    pr["seed"] = Json(kSeed);
    pr["undefined"] = b["undefined"];
    pr["n_metrics"] = Json(static_cast<std::int64_t>(st.names.size()));
    pr["n_columns"] = Json(static_cast<std::int64_t>(x.columns.size()));
    pr["n_registry"] = man.asObject().empty() ? Json() : need(man, "metric_registry_size", "result.manifest", "recorded");
    pr["n_realisations"] = Json(static_cast<std::int64_t>(st.obs.size()));
    pr["n_songs"] = Json(static_cast<std::int64_t>(st.bySong.size()));
    pr["n_distinct"] = sec["families"]["census"]["distinct"];
    pr["mde"] = Json("not_applicable: descriptive census (no test)");
    Json& res = out.result;
    res["outcome"] = Json("support");
    res["primary"] = pr;
    res["secondary"] = sec;
    res["coverage"] = st.coverage;
    return out;
}

}  // namespace

namespace m3 {

// `gate`: whether the old script reached the recorded-plan stratum (2 songs and 2 metrics, and the control holds).
// It reads steps.json as written so far (catalog and realisations) and writes nothing.
Json e44Step(const std::string& step, const EntryInput& in, const std::vector<std::int64_t>& calls) {
    if (step != "gate" || !calls.empty()) throw EvidenceError(kExitUsage, "entry.usage.step", "E44 steps: gate");
    checkConstants(in);
    EntryOutput scratch;
    E44 x{in, scratch};
    const State st = prefix(x);
    Json r = Json::object();
    r["continue"] = Json(!st.early.has_value());
    return r;
}

}  // namespace m3

EntryDef e44Entry() {
    EntryDef e;
    e.id = "E44";
    e.summary = "effective number of metrics on untouched realisations (MG-801, R6-149; migrated by MG-939)";
    e.constants = constants();
    e.methods = {"spearman", "effective_number", "cluster_bootstrap_ci"};
    e.deviations = deviations();
    e.analyze = analyze;
    return e;
}

}  // namespace mgevidence::entries
