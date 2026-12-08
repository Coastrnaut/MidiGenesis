// MG-929: see include/midigenesis/analysis/level_summary.h.
#include "midigenesis/analysis/level_summary.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <set>
#include <tuple>

#include "midigenesis/analysis/py_random.h"
#include "midigenesis/analysis/transform_suite.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/random.h"

namespace mg::analysis::levels {

namespace {

constexpr double kNan = std::numeric_limits<double>::quiet_NaN();
constexpr double kDeadZoneTol = 1e-12;
constexpr int kPermutationExactMax = 16;
constexpr int kPermutationFlips = 9999;
const char* const kControls[2] = {"control.constant", "control.random"};

// CONSTRUCT_MAP of E43 in declaration order (it fixes the summation order of the song value).
struct Pair {
    const char* construct;
    const char* metric;
    int direction;
};
const std::vector<Pair>& constructMap() {
    static const std::vector<Pair> m = {
        {"repetition", "form.self_similarity_mean", 1},
        {"repetition", "form.repeated_block_coverage", 1},
        {"repetition", "development.novelty_ratio", -1},
        {"repetition", "interval.longest_repeat", 1},
        {"loop_form", "form.section_contrast", -1},
        {"loop_form", "song.section_contrast", -1},
        {"loop_form", "form.self_similarity_mean", 1},
        {"motif_recurrence", "melody.motif_recurrence", 1},
        {"motif_recurrence", "form.motif_recurrence", 1},
        {"motif_recurrence", "song.hook_recurrence", 1},
        {"pitch_order", "melody.stepwise_ratio", -1},
        {"pitch_order", "interval.mean_abs", 1},
        {"pitch_order", "interval.leap_ratio", 1},
        {"pitch_order", "harmony.voice_leading_smoothness", -1},
        {"onset_regularity", "rhythm.meter_coherence", -1},
        {"onset_regularity", "rhythm.metric_accent_alignment", -1},
        {"onset_regularity", "rhythm.groove_consistency", -1},
        {"onset_regularity", "expression.microtiming", 1},
        {"chord_fit", "harmony.chord_tone_ratio", -1},
        {"chord_fit", "harmony.chord_tone_duration", -1},
        {"chord_fit", "song.melody_chord_tone_time", -1},
        {"register_separation", "arrangement.register_collisions", 1},
        {"register_separation", "arrangement.role_separation", -1},
        {"register_separation", "voice.crossing_rate", 1},
        {"dynamics", "expression.velocity_range", -1},
        {"dynamics", "expressive.dynamic_range", -1},
        {"density", "rhythm.onset_entropy", 1},
        {"density", "pitch.repeated_ratio", 1},
        {"density", "rhythm.ioi_median", -1}};
    return m;
}

Json num(double x) { return std::isfinite(x) ? Json(x) : Json(); }
Json num(const std::optional<double>& x) { return x ? num(*x) : Json(); }
Json interval(double lo, double hi) {
    Json a = Json::array();
    a.push(num(lo));
    a.push(num(hi));
    return a;
}
bool contains(const std::vector<std::string>& v, const std::string& s) { return std::find(v.begin(), v.end(), s) != v.end(); }

// Python truthiness of a JSON value used with `or`.
bool truthy(const Json& v) {
    switch (v.type()) {
        case Json::Type::Null: return false;
        case Json::Type::Bool: return v.asBool();
        case Json::Type::Int: return v.asInt() != 0;
        case Json::Type::Double: return v.asDouble() != 0.0;
        case Json::Type::String: return !v.asString().empty();
        case Json::Type::Array: return !v.asArray().empty();
        case Json::Type::Object: return !v.asObject().empty();
    }
    return false;
}
Json get(const Json& o, const char* k) { return o.isObject() && o.contains(k) ? o[k] : Json(); }
int toInt(const Json& v) {
    if (v.type() == Json::Type::Int) return static_cast<int>(v.asInt());
    if (v.type() == Json::Type::Double) return static_cast<int>(v.asDouble());
    return 0;
}

}  // namespace

// ------------------------------------------------------------------------------------------------ stats.py port
namespace stats {

double pysum(const std::vector<double>& v) {
    double f = 0.0, c = 0.0;
    for (double x : v) {
        const double t = f + x;
        if (std::fabs(f) >= std::fabs(x)) c += (f - t) + x;
        else c += (x - t) + f;
        f = t;
    }
    if (c != 0.0 && std::isfinite(c)) f += c;
    return f;
}

double mean(const std::vector<double>& v) {
    if (v.empty()) return kNan;
    double total = 0.0;
    for (double x : v) total += x;  // left to right, as stats.mean
    return total / static_cast<double>(v.size());
}

namespace {

double quantile7(std::vector<double> v, double p) {
    if (v.empty()) return kNan;
    std::sort(v.begin(), v.end());
    const double h = (static_cast<double>(v.size()) - 1.0) * std::min(1.0, std::max(0.0, p));
    const auto lo = static_cast<std::size_t>(std::floor(h));
    const std::size_t hi = std::min(lo + 1, v.size() - 1);
    return v[lo] + (h - static_cast<double>(lo)) * (v[hi] - v[lo]);
}

std::vector<double> ranks(const std::vector<double>& xs) {
    std::vector<std::size_t> order(xs.size());
    for (std::size_t i = 0; i < order.size(); ++i) order[i] = i;
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return xs[a] < xs[b]; });
    std::vector<double> r(xs.size(), 0.0);
    std::size_t i = 0;
    while (i < xs.size()) {
        std::size_t j = i;
        while (j + 1 < xs.size() && xs[order[j + 1]] == xs[order[i]]) ++j;
        for (std::size_t k = i; k <= j; ++k) r[order[k]] = static_cast<double>(i + j) / 2 + 1;
        i = j + 1;
    }
    return r;
}

std::size_t distinct(std::vector<double> v) {
    std::sort(v.begin(), v.end());
    return static_cast<std::size_t>(std::unique(v.begin(), v.end()) - v.begin());
}

}  // namespace

double median(std::vector<double> v) { return quantile7(std::move(v), 0.5); }

double spearman(const std::vector<double>& x, const std::vector<double>& y) {
    if (x.size() != y.size() || distinct(x) < 2 || distinct(y) < 2) return kNan;
    const auto rx = ranks(x), ry = ranks(y);
    const double n = static_cast<double>(rx.size());
    const double mx = pysum(rx) / n, my = pysum(ry) / n;
    std::vector<double> prod, sx, sy;
    for (std::size_t i = 0; i < rx.size(); ++i) {
        prod.push_back((rx[i] - mx) * (ry[i] - my));
        sx.push_back((rx[i] - mx) * (rx[i] - mx));
        sy.push_back((ry[i] - my) * (ry[i] - my));
    }
    return pysum(prod) / std::sqrt(pysum(sx) * pysum(sy));
}

namespace {

// _draw: n draws with replacement; a one-item list takes no random number.
template <class T>
std::vector<T> draw(RandomStream& rng, const std::vector<T>& items) {
    const std::size_t n = items.size();
    if (n == 1) return {items[0]};
    std::vector<T> out;
    out.reserve(n);
    for (std::size_t i = 0; i < n; ++i) out.push_back(items[static_cast<std::size_t>(rng.range(0, static_cast<int>(n) - 1))]);
    return out;
}

const double kTail = (1.0 - 0.95) / 2.0;

std::pair<double, double> limits(const std::vector<double>& vals) {
    if (vals.empty()) return {kNan, kNan};
    return {quantile7(vals, kTail), quantile7(vals, 1.0 - kTail)};
}

}  // namespace

struct Row {
    double estimate = kNan;
    double lo = kNan, hi = kNan;
};

// cluster_bootstrap_ci: clusters with replacement, then units inside each drawn cluster.
template <class T>
Row clusterBootstrap(const std::vector<std::vector<T>>& clusters, const std::function<double(const std::vector<T>&)>& stat,
                     int resamples, std::uint64_t seed, std::vector<std::int64_t>* counts = nullptr) {
    std::vector<std::vector<T>> cl;
    std::vector<T> units;
    for (const auto& c : clusters)
        if (!c.empty()) {
            cl.push_back(c);
            units.insert(units.end(), c.begin(), c.end());
        }
    Row row;
    if (units.empty()) return row;
    if (counts) counts->push_back(static_cast<std::int64_t>(cl.size()));  // stats.CLUSTER_BOOTSTRAPS (MG-721)
    RandomStream rng(seed);
    std::vector<double> vals;
    for (int r = 0; r < resamples; ++r) {
        std::vector<T> u;
        const auto drawn = draw(rng, cl);
        for (const auto& c : drawn) {
            const auto d = draw(rng, c);
            u.insert(u.end(), d.begin(), d.end());
        }
        const double v = stat(u);
        if (!std::isnan(v)) vals.push_back(v);
    }
    row.estimate = stat(units);
    std::tie(row.lo, row.hi) = limits(vals);
    return row;
}

std::pair<double, double> percentileBootstrapMedian(const std::vector<double>& units, int resamples, std::uint64_t seed) {
    if (units.empty()) return {kNan, kNan};
    RandomStream rng(seed);
    std::vector<double> vals;
    for (int r = 0; r < resamples; ++r) {
        const double v = median(draw(rng, units));
        if (!std::isnan(v)) vals.push_back(v);
    }
    return limits(vals);
}

std::vector<double> finite(const std::vector<double>& v) {
    std::vector<double> out;
    for (double x : v)
        if (std::isfinite(x)) out.push_back(x);
    return out;
}

double permutationP(const std::vector<double>& diffs) {
    const auto d = finite(diffs);
    std::vector<double> nz;
    for (double x : d)
        if (x != 0) nz.push_back(std::fabs(x));
    if (nz.empty()) return 1.0;
    const double target = std::fabs(pysum(d)), tol = 1e-9 * (1.0 + pysum(nz));
    std::vector<double> s(nz.size());
    if (static_cast<int>(nz.size()) <= kPermutationExactMax) {
        const std::uint64_t total = std::uint64_t{1} << nz.size();
        std::uint64_t hits = 0;
        for (std::uint64_t mask = 0; mask < total; ++mask) {
            for (std::size_t i = 0; i < nz.size(); ++i) s[i] = ((mask >> i) & 1U) ? -nz[i] : nz[i];
            hits += std::fabs(pysum(s)) >= target - tol ? 1U : 0U;
        }
        return static_cast<double>(hits) / static_cast<double>(total);
    }
    pyrandom::PyRandom rng(std::uint64_t{20261203});
    int hits = 0;
    for (int f = 0; f < kPermutationFlips; ++f) {
        for (std::size_t i = 0; i < nz.size(); ++i) s[i] = rng.random() < 0.5 ? nz[i] : -nz[i];
        hits += std::fabs(pysum(s)) >= target - tol ? 1 : 0;
    }
    return (1.0 + hits) / (kPermutationFlips + 1.0);
}

Json bh(const std::vector<std::pair<int, std::optional<double>>>& cells, double q) {
    struct C {
        int id;
        double p;
        bool run;
        double adjusted;
        bool rejected;
    };
    std::vector<C> out;
    for (const auto& [id, p] : cells) out.push_back({id, p ? std::min(1.0, std::max(0.0, *p)) : 1.0, p.has_value(), 1.0, false});
    const std::size_t m = out.size();
    std::vector<std::size_t> order(m);
    for (std::size_t i = 0; i < m; ++i) order[i] = i;
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return out[a].p < out[b].p; });
    double running = 1.0;
    std::size_t cut = 0;
    for (std::size_t rank = m; rank >= 1; --rank) {
        const std::size_t i = order[rank - 1];
        running = std::min(running, static_cast<double>(m) * out[i].p / static_cast<double>(rank));
        out[i].adjusted = running;
        if (!cut && out[i].p <= static_cast<double>(rank) * q / static_cast<double>(m)) cut = rank;
    }
    for (std::size_t rank = 1; rank <= cut; ++rank) out[order[rank - 1]].rejected = out[order[rank - 1]].run;
    Json a = Json::array();
    for (const auto& c : out) {
        Json r = Json::object();
        r["id"] = c.id;
        r["p"] = c.p;
        r["run"] = c.run;
        r["adjusted_p"] = c.adjusted;
        r["rejected"] = c.rejected;
        a.push(r);
    }
    return a;
}

double auc(const std::vector<double>& high, const std::vector<double>& low) {
    const auto h = finite(high), lo = finite(low);
    if (h.empty() || lo.empty()) return kNan;
    std::vector<double> w;
    w.reserve(h.size() * lo.size());
    for (double a : h)
        for (double b : lo) w.push_back((a > b ? 1.0 : 0.0) + 0.5 * (a == b ? 1.0 : 0.0));
    return pysum(w) / static_cast<double>(h.size() * lo.size());
}

double cliffsDelta(const std::vector<double>& high, const std::vector<double>& low) { return 2.0 * auc(high, low) - 1.0; }

}  // namespace stats

// ------------------------------------------------------------------------------------------------ records
void LevelSeries::add(int level, double v) {
    auto it = values.find(level);
    if (it == values.end()) {
        order.push_back(level);
        values[level].push_back(v);
    } else {
        it->second.push_back(v);
    }
}

double controlValue(std::string_view name, const std::string& song, const std::string& construct, std::uint64_t seed, int level) {
    if (name == "control.constant") return 0.0;
    return pyrandom::PyRandom("E43-control-" + song + "-" + construct + "-" + std::to_string(seed) + "-" + std::to_string(level)).random();
}

void addResult(SongRecord& rec, const std::string& song, std::uint64_t seed, const std::string& status, const Json& res) {
    if (rec.status != "ok") return;
    if (status != "ok") {
        rec.status = status;
        return;
    }
    std::vector<int> levels;
    const Json lv = get(res, "levels");
    if (truthy(lv) && lv.isArray())
        for (const auto& l : lv.asArray()) levels.push_back(toInt(l));
    else
        for (int l = 0; l < kLevels; ++l) levels.push_back(l);
    const Json pieces = get(res, "pieces");
    if (pieces.isArray())
        for (const auto& piece : pieces.asArray()) {
            const Json cj = get(piece, "construct");
            const std::string c = cj.isString() ? cj.asString() : cj.dump();
            const int lvl = toInt(get(piece, "level"));
            const Json labJ = get(piece, "label");
            const Json lab = truthy(labJ) ? labJ : Json::object();
            const Json st = get(piece, "status");
            if (!(st.isString() && st.asString() == "ok") && !contains(rec.dropped, c)) rec.dropped.push_back(c);
            Json h = get(lab, "output_sha256");
            if (!truthy(h)) h = get(piece, "piece_sha256");
            if (h.type() == Json::Type::Null) rec.hashes[c][seed][lvl] = std::nullopt;
            else rec.hashes[c][seed][lvl] = h.isString() ? h.asString() : h.dump();
            rec.eligible[c] = get(lab, "eligible");
            rec.planted[c][lvl][seed] = get(lab, "planted");
        }
    const Json table = get(res, "song");
    if (table.isObject())
        for (const auto& [c, metrics] : table.asObject()) {
            auto& byMetric = rec.raw[c];
            if (metrics.isObject())
                for (const auto& [m, series] : metrics.asObject()) {
                    if (!series.isArray()) continue;
                    const auto& a = series.asArray();
                    for (std::size_t i = 0; i < std::min(levels.size(), a.size()); ++i) {
                        const Json& v = a[i];
                        if (!v.isNumber()) continue;  // bools and nulls are skipped
                        const double x = v.type() == Json::Type::Int ? static_cast<double>(v.asInt()) : v.asDouble();
                        if (std::isfinite(x)) byMetric[m].add(levels[i], x);
                    }
                }
            for (const char* cm : kControls)
                for (int l : levels) byMetric[cm].add(l, controlValue(cm, song, c, seed, l));
        }
}

Result<Records> plantLevelSet(const std::vector<std::pair<std::string, Composition>>& songs) {
    Records recs;
    for (const auto& [name, comp] : songs) {
        SongRecord& rec = recs[name];
        for (std::uint64_t seed : kSeeds)
            for (const auto& c : constructNames())
                for (int level = 0; level < kConstructLevels; ++level) {
                    auto r = plantConstruct(comp, {name, c, level, seed});
                    if (!r.ok()) return Result<Records>(r.error());
                    const Json& lab = r.value().label;
                    rec.hashes[c][seed][level] = lab["output_sha256"].asString();
                    rec.eligible[c] = lab["eligible"];
                    rec.planted[c][level][seed] = lab["planted"];
                }
    }
    return recs;
}

Json levelManifest(const Records& recs, const Options& opt) {
    Json entries = Json::array();
    for (const auto& [name, rec] : recs) {
        if (rec.status != "ok") continue;
        for (const auto& [c, hs] : rec.hashes) {
            std::string outs;
            for (int lvl = 0; lvl < kLevels; ++lvl)
                for (std::uint64_t s : opt.seeds) {
                    std::optional<std::string> h;
                    auto si = hs.find(s);
                    if (si != hs.end()) {
                        auto li = si->second.find(lvl);
                        if (li != si->second.end()) h = li->second;
                    }
                    outs += (h ? *h : std::string("None")) + "\n";
                }
            Json planted = Json::array();
            const auto pc = rec.planted.find(c);
            for (int lvl = 0; lvl < kLevels; ++lvl) {
                Json row = Json::array();
                for (std::uint64_t s : opt.seeds) {
                    Json v;
                    if (pc != rec.planted.end()) {
                        auto li = pc->second.find(lvl);
                        if (li != pc->second.end()) {
                            auto si = li->second.find(s);
                            if (si != li->second.end()) v = si->second;
                        }
                    }
                    row.push(v);
                }
                planted.push(row);
            }
            Json e = Json::object();
            e["song_id"] = name;
            e["construct"] = c;
            auto el = rec.eligible.find(c);
            e["eligible"] = el == rec.eligible.end() ? Json() : el->second;
            e["planted"] = planted;
            e["outputs_sha256"] = sha256Hex(outs);
            entries.push(e);
        }
    }
    Json seeds = Json::array();
    for (auto s : opt.seeds) seeds.push(std::to_string(s));
    Json m = Json::object();
    m["schema"] = "midigenesis.r6.construct_levels.v1";
    m["seeds"] = seeds;
    m["levels"] = kLevels;
    m["entries"] = entries;
    return m;
}

Result<FreezeCheck> freezeCheck(std::string_view manifestBytes, std::string_view frozenBytes, const Json& regenerated) {
    FreezeCheck r;
    auto frozen = Json::parse(std::string(frozenBytes));
    if (!frozen.ok() || !frozen.value().isObject() || !frozen.value().contains("manifest_sha256") ||
        !frozen.value()["manifest_sha256"].isString())
        return Result<FreezeCheck>::fail("levels.manifest", "frozen record has no manifest_sha256");
    r.expectedSha256 = frozen.value()["manifest_sha256"].asString();
    r.actualSha256 = sha256Hex(std::string(manifestBytes));
    if (r.actualSha256 != r.expectedSha256) {
        r.outcome = "manifest_not_frozen";
        r.reason = "manifest.json differs from frozen.json manifest_sha256";
        return r;
    }
    auto man = Json::parse(std::string(manifestBytes));
    if (!man.ok() || !man.value().isObject() || !man.value().contains("entries") || !man.value()["entries"].isArray())
        return Result<FreezeCheck>::fail("levels.manifest", "level manifest has no entries list");
    auto str = [](const Json& e, const char* k) {
        const Json v = get(e, k);
        return v.isString() ? v.asString() : std::string();
    };
    std::map<std::pair<std::string, std::string>, std::string> want;
    for (const auto& e : man.value()["entries"].asArray()) want[{str(e, "song_id"), str(e, "construct")}] = str(e, "outputs_sha256");
    const Json entries = get(regenerated, "entries");
    std::size_t n = 0;
    if (entries.isArray())
        for (const auto& e : entries.asArray()) {
            ++n;
            const std::string s = str(e, "song_id"), c = str(e, "construct");
            auto it = want.find({s, c});
            if (it == want.end() || it->second != str(e, "outputs_sha256")) r.entries.push_back(s + "/" + c);
        }
    r.compared = n;
    r.differing = r.entries.size();
    r.outcome = r.entries.empty() && n > 0 ? "matches" : "level_set_mismatch";
    if (n == 0) r.reason = "no regenerated entries";
    return r;
}

// ------------------------------------------------------------------------------------------------ summaries
namespace {

const LevelSeries* seriesOf(const SongRecord& rec, const std::string& c, const std::string& m) {
    auto ci = rec.raw.find(c);
    if (ci == rec.raw.end()) return nullptr;
    auto mi = ci->second.find(m);
    return mi == ci->second.end() ? nullptr : &mi->second;
}

// signed_rho: direction x Spearman of (level, seed-mean value); 0 when undefined, empty when unknown.
std::optional<double> signedRho(const SongRecord& rec, const std::string& c, const std::string& m, int direction) {
    const LevelSeries* s = seriesOf(rec, c, m);
    std::vector<double> lv, means;
    if (s)
        for (const auto& [lvl, vals] : s->values)
            if (!vals.empty()) {
                lv.push_back(lvl);
                means.push_back(stats::mean(vals));
            }
    if (contains(rec.dropped, c) || lv.size() < 2) return std::nullopt;
    const double rho = stats::spearman(lv, means);
    return std::isnan(rho) ? 0.0 : direction * rho;
}

struct Verdict {
    std::string verdict;
    std::optional<double> median;
    double lo = kNan, hi = kNan;
};

Verdict verdictOf(const std::vector<double>& perSong, int resamples) {
    if (perSong.size() < 2)
        return {"not_estimable", perSong.empty() ? std::nullopt : std::optional<double>(stats::median(perSong)), kNan, kNan};
    const auto [lo, hi] = stats::percentileBootstrapMedian(perSong, resamples, kBootstrapSeed);
    const double med = stats::median(perSong);
    if (med >= kThreshold && lo > 0) return {"holds", med, lo, hi};
    if (lo <= kThreshold && kThreshold <= hi) return {"undetermined", med, lo, hi};
    return {"fails", med, lo, hi};
}

struct ClusterRows {
    stats::Row rho, auc, delta;
    int violations = 0;
    Json deadZones;
};

using LvPair = std::pair<double, double>;
using Tagged = std::pair<bool, double>;  // high?, value

double pairsRho(const std::vector<LvPair>& u) {
    std::vector<double> a, b;
    for (const auto& [x, y] : u) {
        a.push_back(x);
        b.push_back(y);
    }
    return stats::spearman(a, b);
}

double groupedAuc(const std::vector<Tagged>& u, bool delta) {
    std::vector<double> h, l;
    for (const auto& [high, v] : u) (high ? h : l).push_back(v);
    return delta ? stats::cliffsDelta(h, l) : stats::auc(h, l);
}

std::vector<double> valuesAt(const LevelSeries* s, int lvl) {
    auto it = s->values.find(lvl);
    return it == s->values.end() ? std::vector<double>() : it->second;
}

// cluster_rows: monotonicity and known-groups rows of one metric (intervals only from minClusters songs on).
ClusterRows clusterRows(const std::map<std::string, const SongRecord*>& ok, const std::string& c, const std::string& m, int d, int minClusters, const Options& opt) {
    const int resamples = opt.resamples;
    std::vector<std::pair<std::string, const LevelSeries*>> series;
    for (const auto& [n, r] : ok) {
        if (contains(r->dropped, c)) continue;
        const LevelSeries* s = seriesOf(*r, c, m);
        if (s && !s->empty()) series.push_back({n, s});
    }
    struct Unit {
        std::string song;
        int level;
        double value;
    };
    std::vector<Unit> rows;  // songs in order, levels in first-appearance order (Python dict order)
    for (const auto& [n, s] : series)
        for (int lvl : s->order) {
            const auto& vals = s->values.at(lvl);
            if (!vals.empty()) rows.push_back({n, lvl, stats::mean(vals)});
        }
    std::vector<std::pair<std::vector<double>, std::vector<double>>> groups;  // high, low
    for (const auto& [n, s] : series) {
        auto h = valuesAt(s, kLevels - 1), lo = valuesAt(s, 0);
        if (d > 0) groups.push_back({h, lo});
        else groups.push_back({lo, h});
    }
    ClusterRows out;
    if (static_cast<int>(series.size()) >= minClusters) {
        // stats.monotonicity: songs sorted, levels sorted inside a song.
        std::map<std::string, std::map<int, std::vector<double>>> bySong;
        for (const auto& u : rows)
            if (std::isfinite(u.value)) bySong[u.song][u.level].push_back(u.value);
        std::vector<std::vector<LvPair>> clusters;
        for (const auto& [song, s] : bySong) {
            std::vector<LvPair> cl;
            for (const auto& [lvl, xs] : s)
                for (double x : xs) cl.push_back({static_cast<double>(lvl), x});
            clusters.push_back(cl);
        }
        out.rho = stats::clusterBootstrap<LvPair>(clusters, pairsRho, resamples, kBootstrapSeed, opt.clusterCounts);
        if (!std::isnan(out.rho.estimate) && clusters.size() < 2) out.rho.lo = out.rho.hi = kNan;
        for (const auto& [song, s] : bySong) {
            std::vector<int> lv;
            for (const auto& [l, xs] : s) lv.push_back(l);
            for (std::size_t i = 0; i + 1 < lv.size(); ++i)
                if (d * (stats::mean(s.at(lv[i + 1])) - stats::mean(s.at(lv[i]))) < 0) ++out.violations;
        }
        std::set<int> levelSet;
        for (const auto& [song, s] : bySong)
            for (const auto& [l, xs] : s) levelSet.insert(l);
        const std::vector<int> levels(levelSet.begin(), levelSet.end());
        std::map<int, double> means;
        for (int l : levels) {
            std::vector<double> per;
            for (const auto& [song, s] : bySong)
                if (s.count(l)) per.push_back(stats::mean(s.at(l)));
            means[l] = stats::mean(per);
        }
        out.deadZones = Json::array();
        for (std::size_t i = 0; i + 1 < levels.size(); ++i)
            if (std::fabs(means[levels[i + 1]] - means[levels[i]]) <= kDeadZoneTol) {
                Json p = Json::array();
                p.push(levels[i]);
                p.push(levels[i + 1]);
                out.deadZones.push(p);
            }
        // stats.known_groups: per song the high values, then the low values.
        std::vector<std::vector<Tagged>> kg;
        for (const auto& [h, lo] : groups) {
            std::vector<Tagged> cl;
            for (double v : stats::finite(h)) cl.push_back({true, v});
            for (double v : stats::finite(lo)) cl.push_back({false, v});
            if (!cl.empty()) kg.push_back(cl);
        }
        out.auc = stats::clusterBootstrap<Tagged>(kg, [](const std::vector<Tagged>& u) { return groupedAuc(u, false); }, resamples, kBootstrapSeed, opt.clusterCounts);
        out.delta = stats::clusterBootstrap<Tagged>(kg, [](const std::vector<Tagged>& u) { return groupedAuc(u, true); }, resamples, kBootstrapSeed, opt.clusterCounts);
        if (kg.size() < 2) out.auc.lo = out.auc.hi = out.delta.lo = out.delta.hi = kNan;
        return out;
    }
    // Below the validated cluster count: point values only.
    std::vector<double> lv, vals;
    for (const auto& u : rows) {
        lv.push_back(u.level);
        vals.push_back(u.value);
    }
    out.rho.estimate = rows.empty() ? kNan : stats::spearman(lv, vals);
    for (const auto& [n, s] : series) {
        std::vector<int> sorted;
        for (const auto& [l, xs] : s->values) sorted.push_back(l);
        for (std::size_t i = 0; i + 1 < sorted.size(); ++i)
            if (d * (stats::mean(s->values.at(sorted[i + 1])) - stats::mean(s->values.at(sorted[i]))) < 0) ++out.violations;
    }
    std::vector<double> hi, lo;
    for (const auto& [h, l] : groups) {
        hi.insert(hi.end(), h.begin(), h.end());
        lo.insert(lo.end(), l.begin(), l.end());
    }
    out.auc.estimate = stats::auc(hi, lo);
    out.delta.estimate = stats::cliffsDelta(hi, lo);
    out.deadZones = Json();
    return out;
}

std::map<std::string, const SongRecord*> okRecords(const Records& recs) {
    std::map<std::string, const SongRecord*> ok;
    for (const auto& [n, r] : recs)
        if (r.status == "ok") ok[n] = &r;
    return ok;
}

Json estimateRow(const stats::Row& r) {
    Json o = Json::object();
    o["estimate"] = num(r.estimate);
    o["interval"] = interval(r.lo, r.hi);
    return o;
}

}  // namespace

Json songRows(const std::string& stratum, const Records& recs) {
    Json rows = Json::array();
    for (const auto& [name, rec] : recs) {
        Json pairs = Json::object();
        std::vector<double> values;  // pair values in map declaration order
        if (rec.status == "ok")
            for (const auto& p : constructMap()) {
                auto r = signedRho(rec, p.construct, p.metric, p.direction);
                if (!r) continue;
                const std::string key = std::string(p.construct) + "/" + p.metric;
                if (!pairs.contains(key)) values.push_back(*r);
                pairs[key] = *r;
            }
        Json row = Json::object();
        row["stratum"] = stratum;
        row["song"] = name;
        row["status"] = !values.empty() || rec.status != "ok" ? rec.status : std::string("inapplicable");
        row["pairs"] = pairs;
        row["value"] = values.empty() ? Json() : num(stats::mean(values) - kThreshold);
        rows.push(row);
    }
    return rows;
}

Json metricRows(const std::string& stratum, const Records& recs, int minClusters, const Options& opt) {
    const auto ok = okRecords(recs);
    struct P {
        std::string c, m;
        int d;
        bool control;
    };
    std::vector<P> pairs;
    for (const auto& p : constructMap()) pairs.push_back({p.construct, p.metric, p.direction, false});
    std::set<std::string> constructs;
    for (const auto& [n, r] : ok)
        for (const auto& [c, x] : r->raw) constructs.insert(c);
    for (const auto& c : constructs)
        for (const char* cm : kControls) pairs.push_back({c, cm, 1, true});
    std::vector<Json> rows;
    std::vector<std::pair<int, std::optional<double>>> cells;
    for (const auto& p : pairs) {
        std::vector<double> perSong;
        for (const auto& [n, r] : ok)
            if (auto x = signedRho(*r, p.c, p.m, p.d)) perSong.push_back(*x);
        const Verdict v = verdictOf(perSong, opt.resamples);
        const ClusterRows cr = clusterRows(ok, p.c, p.m, p.d, minClusters, opt);
        Json leak = Json::object();
        std::optional<double> leakMax;
        for (const auto& other : constructs) {
            if (other == p.c) continue;
            std::vector<double> xs;
            for (const auto& [n, r] : ok)
                if (auto x = signedRho(*r, other, p.m, p.d)) xs.push_back(*x);
            if (xs.empty()) continue;
            const double mv = stats::mean(xs);
            leak[other] = num(mv);
            leakMax = leakMax ? std::max(*leakMax, std::fabs(mv)) : std::fabs(mv);
        }
        std::optional<double> perm;
        if (!perSong.empty()) perm = stats::permutationP(perSong);
        Json row = Json::object();
        row["stratum"] = stratum;
        row["construct"] = p.c;
        row["metric"] = p.m;
        row["direction"] = p.d;
        row["control"] = p.control;
        row["verdict"] = v.verdict;
        row["median_song_rho"] = num(v.median);
        row["median_interval"] = interval(v.lo, v.hi);
        row["n_songs"] = static_cast<std::int64_t>(perSong.size());
        row["rho"] = estimateRow(cr.rho);
        row["violations"] = cr.violations;
        row["dead_zones"] = cr.deadZones;
        row["auc"] = estimateRow(cr.auc);
        row["cliffs_delta"] = estimateRow(cr.delta);
        row["known_groups"] = p.c == "loop_form" ? "loop vs form (level 5 vs 0)" : "level 5 vs level 0";
        row["permutation_p"] = num(perm);
        row["leakage"] = leak;
        row["leakage_max_abs"] = num(leakMax);
        if (!p.control) cells.push_back({static_cast<int>(rows.size()), perm});
        rows.push_back(row);
    }
    const Json adj = stats::bh(cells);
    for (const auto& a : adj.asArray()) {
        Json& r = rows[static_cast<std::size_t>(a["id"].asInt())];
        r["bh_p"] = a["adjusted_p"];
        r["bh_rejected"] = a["rejected"];
    }
    Json out = Json::array();
    for (auto& r : rows) out.push(r);
    return out;
}

Json summary(const std::string& stratum, const Records& recs, int minClusters, const Options& opt) {
    const Json metrics = metricRows(stratum, recs, minClusters, opt);
    Json controls = Json::array(), held = Json::array();
    std::map<std::string, std::int64_t> counts = {{"holds", 0}, {"fails", 0}, {"undetermined", 0}, {"not_estimable", 0}};
    for (const auto& r : metrics.asArray()) {
        if (r["control"].asBool()) {
            Json c = Json::object();
            for (const char* k : {"stratum", "construct", "metric", "verdict", "median_song_rho"}) c[k] = r[k];
            controls.push(c);
            if (r["verdict"].asString() == "holds")
                held.push(r["stratum"].asString() + " " + r["construct"].asString() + "/" + r["metric"].asString());
        } else {
            ++counts[r["verdict"].asString()];
        }
    }
    Json verdicts = Json::object();
    for (const auto& [k, n] : counts) verdicts[k] = n;
    Json out = Json::object();
    out["stratum"] = stratum;
    out["threshold"] = kThreshold;
    out["min_clusters"] = minClusters;
    out["songs"] = songRows(stratum, recs);
    out["metrics"] = metrics;
    out["controls"] = controls;
    out["verdicts"] = verdicts;
    out["void"] = held;
    out["outcome"] = held.asArray().empty() ? "summarised" : "void";
    return out;
}

}  // namespace mg::analysis::levels
