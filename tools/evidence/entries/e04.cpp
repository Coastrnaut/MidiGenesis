// E04 detector calibration (MG-770, R6-020; migrated by MG-943, Round 7 M5): the analysis of
// scripts/experiments/e04/analysis.py up to the R7 rewrite (main 99dda71f1, chore C36 included), ported literally over
// recorded studio results.
//
// The step list makes the studio calls in the old order and asks two stages what to call:
//   --stage catalog   the old catalog check (missing commands -> the not_estimable result and the check line)
//   --stage plan      plan.json: per (song, transform) the cases (id, level, seed) and the negatives (source, id,
//                     against, file relative to the root, related); source c from the recorded `corpus read`
// and the full analysis replays every recorded call (exclusions in call order: the old call() rule, the "no planted
// occurrence" check, the adapter pairing check), reads each case's labels.json from the run folder, writes cases.json
// and returns the old result: per-song motif-finder recall (cluster_mean_t one-sided against 0.8 with the limit p rule,
// song-cluster bootstrap interval), recall by transform, false positives per source (primary and sensitivity views),
// AUC rows (index-valued cluster bootstrap, mid-rank AUC), Youden calibration on the folds, the C36 refused-plantings
// listing and its refusals-as-misses sensitivity. Cluster counts and stats.CALLS lines go to the runner.
#include "canonjson.h"
#include "entry.h"
#include "pyjson.h"

#include "midigenesis/analysis/experiment_stats.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <optional>
#include <set>

namespace mgevidence::entries {

namespace {

namespace xs = mg::xstats;
using mg::Json;

const char* const kRawNotRepresentable =
    "mean per-song recall tested against the fixed value 0.8 with a one-sided cluster-level t test; the "
    "estimate is a level (recall), not a signed paired difference, and the t test is not an E39 level";
const char* const kRelatedSource = "research/paper 2f4ad7b85, docs/lab/paper/v2/deviation-log.md";
const char* const kDetectors[3] = {"motif", "development", "screen"};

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
double num(const Json& v) { return v.isBool() ? (v.asBool() ? 1.0 : 0.0) : v.isNumber() ? v.asDouble() : xs::kNaN; }
bool pyEq(const Json& a, const Json& b) {
    if ((a.isNumber() || a.isBool()) && (b.isNumber() || b.isBool())) return num(a) == num(b);
    return a == b;
}
Json obj(std::initializer_list<std::pair<const char*, Json>> kv) {
    Json o = Json::object();
    for (const auto& [k, v] : kv) o[k] = v;
    return o;
}
Json strs(const std::vector<std::string>& v) {
    Json a = Json::array();
    for (const auto& s : v) a.push(Json(s));
    return a;
}
std::vector<std::string> strings(const Json& a) {
    std::vector<std::string> v;
    for (const auto& x : a.asArray()) v.push_back(x.asString());
    return v;
}
std::string join(const std::vector<std::string>& v) {
    std::string s;
    for (const auto& x : v) s += (s.empty() ? "" : ", ") + x;
    return s;
}
std::string lower(std::string s) {
    for (char& ch : s) ch = static_cast<char>(ch >= 'A' && ch <= 'Z' ? ch - 'A' + 'a' : ch);
    return s;
}

std::vector<Constant> constants() {
    std::vector<std::string> songs;
    for (int n = 1; n <= 24; ++n) songs.push_back(std::string("main-") + (n < 10 ? "0" : "") + std::to_string(n));
    const std::vector<std::string> transforms = {"transpose", "re_rhythm", "ornament", "inner_voice", "reharmonise",
                                                 "fragment", "augment"};
    Json related = Json::array();
    related.push(strs({"main-02", "main-03"}));
    related.push(strs({"main-13", "main-15"}));
    Json levels = Json::array();
    for (std::int64_t l = 1; l <= 4; ++l) levels.push(Json(l));
    return {
        {"RAW_TABLE_NOT_REPRESENTABLE", Json(kRawNotRepresentable), false},
        {"RELATED_SOURCE", Json(kRelatedSource), false},
        {"RELATED_BY_CONSTRUCTION", related, false},
        {"SONGS", Json("tests/fixtures/r6/main/songs"), false},
        {"SEEDS", Json("tests/fixtures/r6/main/planted-transform-seeds.json"), false},
        {"GENRES", Json("tests/fixtures/mgl/genres"), false},
        {"ALL_SONGS", strs(songs), false},
        {"TRANSFORMS", strs(transforms), false},
        {"DETECTORS", strs({"motif", "development", "screen"}), false},
        // A bounded development run narrows these three (never of record).
        {"BRIEFS", strs(songs), true},
        {"USE_TRANSFORMS", strs(transforms), true},
        {"LEVELS", levels, true},
        {"MU", Json(0.8), false},
        {"D_MDE", Json(0.52), false},
        {"FOLD_SEED", Json(std::int64_t{20261203}), false},
        {"RESAMPLES", Json(std::int64_t{xs::kBootstrapResamples}), true},  // stats.BOOTSTRAP_RESAMPLES; a test may lower it
    };
}

struct Case {
    std::string id, song, transform;
    std::int64_t level = 0;
    Json seed;
    Json targets;  // null or [{track, start_tick, end_tick}]
    Json det[3];   // motif, development, screen: null or {flag, score}
    Json refusal;  // null or {exit, code} (chore C36; never in cases.json)
};

struct Neg {
    std::string id, source, song, transform, against;
    bool related = false;
    Json det[3];
};

struct Group {
    std::string song, transform, songFile;
    std::vector<Case> cases;
    std::vector<Neg> negs;  // id, source, against, related (+ file in plan.json)
    Json negFiles = Json::array();
};

struct E04 {
    const EntryInput& in;
    EntryOutput& out;
    std::size_t next = 0;

    fs::path rootFile(const std::string& rel) const { return in.root / pathFromUtf8(rel); }

    void exclude(const std::string& unit, const std::string& reason) {
        out.exclusions.push(obj({{"unit", Json(unit)}, {"reason", Json(reason)}}));
    }
    void logged(const char* fn, const char* method) {
        out.statsCalls.push(obj({{"function", Json(fn)}, {"method", Json(method)}}));
    }

    const Json& callsList() const {
        const Json& c = get(in.steps, "calls");
        if (!c.isArray()) throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json has no calls list");
        return c;
    }

    struct Rec {
        Json exit;  // int, or null for a timeout
        std::optional<Json> env;
        std::string path;
    };
    Rec read(const Json& c, const std::string& what) const {
        const Json& n = get(c, "call");
        if (!n.isInt())
            throw EvidenceError(kExitRefused, "entry.refused.recorded.unlisted", "steps.json names no recorded call for " + what);
        auto e = in.recorded->envelopeOfCall(n.asInt());
        if (!e.refused.empty())
            throw EvidenceError(kExitRefused, "entry.refused." + e.refused, "recorded input " + e.path + " of " + what + ": " + e.refused);
        return {e.exit.isInt() ? e.exit : Json(), e.envelope, e.path};
    }
    // The next steps.json call, which must be `step` of `unit` in the old flow.
    Rec pop(const std::string& step, const std::string& unit) {
        const Json& calls = callsList();
        if (next >= calls.size())
            throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json lists no " + step + " call for " + unit + " (missing call)");
        const Json& c = calls.asArray()[next++];
        if (get(c, "step").asString() != step || get(c, "unit").asString() != unit)
            throw EvidenceError(kExitValidation, "entry.validation.steps",
                                "steps.json call " + std::to_string(next) + " is " + get(c, "step").asString() + " " +
                                    get(c, "unit").asString() + ", expected " + step + " " + unit);
        return read(c, step + " " + unit);
    }
    Rec last(const std::string& step) const {
        const auto& calls = callsList().asArray();
        for (auto it = calls.rbegin(); it != calls.rend(); ++it)
            if (get(*it, "step").asString() == step) return read(*it, step);
        throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json lists no " + step + " call");
    }

    // ------------------------------------------------------------------------------------- catalog and plan
    std::vector<std::string> catalogMissing(const Rec& r) const {
        std::set<std::string> have;
        if (r.env)  // S7: result.commands[].id required; no envelope keeps the old default (every command missing)
            for (const auto& c : needArray(needObject(*r.env, "result", "", r.path), "commands", "result", r.path).asArray())
                have.insert(xs::pyStr(need(c, "id", "result.commands[]", r.path)));
        std::vector<std::string> missing;
        for (const char* c : {"lab plant", "lab detect", "screen"})
            if (!have.count(c)) missing.push_back(c);
        return missing;
    }
    Json catalogStop(const std::vector<std::string>& missing) const {
        std::string first = missing[0];
        std::replace(first.begin(), first.end(), ' ', '_');
        Json cov = Json::array();
        cov.push(obj({{"unit", Json("672 cases")}, {"status", Json("no_" + first)}}));
        return obj({{"outcome", Json("not_estimable")}, {"reason", Json("no studio " + join(missing) + " in this build")},
                    {"coverage", cov}});
    }

    // sorted((root / GENRES).glob("*.mgl")) as relative paths in Windows path order.
    std::vector<std::string> genres() const {
        const std::string rel = in.c("GENRES").asString();
        std::vector<std::string> names;
        std::error_code ec;
        const fs::path dir = rootFile(rel);
        if (fs::is_directory(dir, ec))
            for (const auto& d : fs::directory_iterator(dir, ec)) {
                const std::string n = pathToUtf8(d.path().filename());
                if (n.size() > 4 && n.substr(n.size() - 4) == ".mgl" && d.is_regular_file(ec)) names.push_back(n);
            }
        std::sort(names.begin(), names.end(), [](const std::string& a, const std::string& b) {
            const auto la = lower(a), lb = lower(b);
            return la != lb ? la < lb : a < b;
        });
        for (auto& n : names) n = rel + "/" + n;
        return names;
    }

    // mg286_plans(): the reason string, or (id, plan_file) of the accepted MG-286 plans sorted by id.
    struct Mg286 {
        std::string reason;
        std::vector<std::pair<std::string, std::string>> plans;
    };
    Mg286 mg286() const {
        const Json& missing = needArray(in.steps, "mg286_missing", "steps", "steps.json");
        if (missing.size() > 0) {
            std::vector<std::string> m;
            for (const auto& x : missing.asArray()) m.push_back(xs::pyStr(x));
            return {"MG-286 evidence absent from this checkout: " + join(m), {}};
        }
        const Rec r = last("corpus");
        if (!r.exit.isInt() || r.exit.asInt() != 0 || !r.env)
            throw AnalysisError("RuntimeError", "studio corpus read: exit " + (r.exit.isInt() ? std::to_string(r.exit.asInt()) : std::string("timeout")));
        const Json& result = needObject(*r.env, "result", "", r.path);
        std::vector<std::pair<std::string, std::string>> plans;
        for (const auto& rec : needArray(result, "records", "result", r.path).asArray()) {
            const Json& src = get(rec, "source");
            const std::string s = src.isNull() ? "" : xs::pyStr(src);
            if (s.rfind("mg286", 0) == 0 && truthy(get(rec, "plan_file")) && truthy(get(rec, "plan_sha256_ok")))
                plans.push_back({xs::pyStr(need(rec, "id", "result.records[]", r.path)), xs::pyStr(rec["plan_file"])});
        }
        std::stable_sort(plans.begin(), plans.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
        if (plans.empty()) return {"no accepted MG-286 plan", {}};
        return {"", plans};
    }

    bool related(const std::string& a, const std::string& b) const {
        const std::string lo = std::min(a, b), hi = std::max(a, b);
        for (const auto& p : in.c("RELATED_BY_CONSTRUCTION").asArray())
            if (p.asArray()[0].asString() == lo && p.asArray()[1].asString() == hi) return true;
        return false;
    }

    std::vector<Group> plan(const Mg286& m) const {
        const auto bytes = readBytes(rootFile(in.c("SEEDS").asString()));
        if (!bytes) throw AnalysisError("FileNotFoundError", "cannot read " + in.c("SEEDS").asString());
        const auto doc = parseJson(*bytes);
        if (!doc) throw AnalysisError("JSONDecodeError", in.c("SEEDS").asString() + " is not JSON");
        std::map<std::pair<std::string, std::string>, Json> seeds;
        for (const auto& e : needArray(*doc, "entries", "", in.c("SEEDS").asString()).asArray())
            seeds[{xs::pyStr(e["song"]), xs::pyStr(e["transform"])}] = e["seed"];
        const auto all = strings(in.c("ALL_SONGS")), transforms = strings(in.c("TRANSFORMS"));
        const auto g = genres();
        const std::string songs = in.c("SONGS").asString();
        std::vector<Group> groups;
        for (const auto& song : strings(in.c("BRIEFS"))) {
            const auto si = std::find(all.begin(), all.end(), song);
            if (si == all.end()) throw AnalysisError("ValueError", "'" + song + "' is not in list");
            const std::int64_t s = (si - all.begin()) + 1;
            for (const auto& t : strings(in.c("USE_TRANSFORMS"))) {
                const auto ti0 = std::find(transforms.begin(), transforms.end(), t);
                if (ti0 == transforms.end()) throw AnalysisError("ValueError", "'" + t + "' is not in list");
                const std::int64_t ti = ti0 - transforms.begin();
                Group gr{song, t, songs + "/" + song + ".mgl", {}, {}, Json::array()};
                for (const auto& lv : in.c("LEVELS").asArray()) {
                    const auto f = seeds.find({song, t});
                    if (f == seeds.end()) throw AnalysisError("KeyError", "('" + song + "', '" + t + "')");
                    Case c;
                    c.level = lv.asInt();
                    c.id = song + "-" + t + "-L" + std::to_string(c.level);
                    c.song = song, c.transform = t, c.seed = f->second;
                    gr.cases.push_back(c);
                }
                auto addNeg = [&](const std::string& source, const std::string& against, const std::string& file) {
                    Neg n;
                    n.id = source + "-" + song + "-" + t;
                    n.source = source, n.song = song, n.transform = t, n.against = against;
                    n.related = related(song, against);
                    gr.negs.push_back(n);
                    gr.negFiles.push(Json(file));
                };
                const std::string other = all[static_cast<std::size_t>((s + ti) % 24)];
                addNeg("a", other, songs + "/" + other + ".mgl");
                const auto gi = static_cast<std::size_t>((7 * s + ti) % 5);
                if (gi >= g.size()) throw AnalysisError("IndexError", "list index out of range");
                const std::string gname = g[gi].substr(g[gi].rfind('/') + 1);
                addNeg("b", gname.substr(0, gname.size() - 4), g[gi]);
                if (m.reason.empty()) {
                    const auto& [rid, path] = m.plans[static_cast<std::size_t>((7 * s + ti) % static_cast<std::int64_t>(m.plans.size()))];
                    addNeg("c", rid, path);
                }
                groups.push_back(std::move(gr));
            }
        }
        return groups;
    }

    // ------------------------------------------------------------------------------------- recorded calls
    // call(): the result object, or nullopt (excluded); a refusal (exit 1..10) is returned in `refusal`.
    std::optional<Json> call(const Rec& r, const std::string& unit, Json* refusal = nullptr) {
        if (!r.exit.isInt() || r.exit.asInt() < 0 || r.exit.asInt() > 10) {
            exclude(unit, r.exit.isInt() ? "crash exit " + std::to_string(r.exit.asInt()) : "timeout");
            return std::nullopt;
        }
        if (r.exit.asInt() != 0) {
            const Json empty = Json::object();
            const Json& err = get(get(r.env ? *r.env : empty, "error"), "code");
            exclude(unit, "refused exit " + std::to_string(r.exit.asInt()) + " " + (err.isNull() ? "None" : xs::pyStr(err)));
            if (refusal) *refusal = obj({{"exit", r.exit}, {"code", err}});
            return std::nullopt;
        }
        const Json& res = r.env ? get(*r.env, "result") : kNull;
        return truthy(res) ? res : Json::object();
    }

    // detect(): the paired occurrences with their scores, or nullopt (excluded).
    std::optional<std::vector<Json>> detect(const std::string& unit) {
        const Rec r = pop("detect", unit);
        const auto res = call(r, unit);
        if (!res) return std::nullopt;
        const Json& matches = needArray(*res, "matches", "result", r.path);
        const Json& occ = needArray(needObject(*res, "report", "result", r.path), "occurrences", "result.report", r.path);
        for (const auto& mm : matches.asArray()) need(mm, "bar", "result.matches[]", r.path), need(mm, "source", "result.matches[]", r.path);
        for (const auto& o : occ.asArray())
            for (const char* k : {"bar", "source", "track", "start_tick", "end_tick"}) need(o, k, "result.report.occurrences[]", r.path);
        bool paired = matches.size() == occ.size();
        for (std::size_t i = 0; paired && i < matches.size(); ++i) {
            const Json &mm = matches.asArray()[i], &o = occ.asArray()[i];
            if (!pyEq(mm["bar"], o["bar"]) || truthy(mm["source"]) != truthy(o["source"])) paired = false;
        }
        if (!paired) {
            exclude(unit, "adapter: matches and report.occurrences do not pair");
            return std::nullopt;
        }
        std::vector<Json> found;
        for (std::size_t i = 0; i < matches.size(); ++i) {
            Json f = occ.asArray()[i];
            const Json& sc = get(matches.asArray()[i], "score");
            f["score"] = matches.asArray()[i].contains("score") ? sc : Json(0.0);
            found.push_back(f);
        }
        return found;
    }

    Json screen(const std::string& unit) {
        const Rec r = pop("screen", unit);
        const auto res = call(r, unit);
        if (!res) return Json();
        const Json& outcome = need(*res, "outcome", "result", r.path);
        const Json& mo = get(*res, "max_overlap");
        return obj({{"flag", Json(outcome.isString() && outcome.asString() == "hit")},
                    {"score", Json(truthy(mo) ? num(mo) : 0.0)}});
    }

    static Json positiveResult(const std::vector<Json>& found, const Json& targets) {
        std::vector<Json> best;
        for (const auto& t : targets.asArray()) {
            std::optional<Json> top;
            for (const auto& m : found) {
                if (truthy(get(m, "source")) || !pyEq(get(m, "track"), t["track"])) continue;
                if (!(num(m["start_tick"]) < num(t["end_tick"]) && num(t["start_tick"]) < num(m["end_tick"]))) continue;
                if (!top || num(m["score"]) > num(*top)) top = m["score"];
            }
            best.push_back(top ? *top : Json(0.0));
        }
        bool flag = true;
        std::optional<Json> low;
        for (const auto& b : best) {
            flag = flag && num(b) > 0;
            if (!low || num(b) < num(*low)) low = b;
        }
        return obj({{"flag", Json(flag)}, {"score", low ? *low : Json(0.0)}});
    }

    // ------------------------------------------------------------------------------------- statistics
    struct RecallRow {
        Json row;
        std::map<std::string, double> perSong;
    };
    // recall_row(); `motifMiss` marks cases counted as misses (the C36 sensitivity).
    RecallRow recallRow(const std::vector<const Case*>& cases, int det, bool refusalsAsMisses = false) {
        std::vector<std::string> order;
        std::map<std::string, std::vector<double>> bySong;
        for (const auto* c : cases) {
            const bool miss = refusalsAsMisses && !c->refusal.isNull();
            const Json& d = miss ? Json() : c->det[det];
            if (!miss && d.isNull()) continue;
            if (!bySong.count(c->song)) order.push_back(c->song);
            bySong[c->song].push_back(!miss && d["flag"].asBool() ? 1.0 : 0.0);
        }
        RecallRow rr;
        std::vector<std::vector<double>> clusters;
        Json ps = Json::object();
        std::vector<double> vals;
        for (const auto& [s, v] : bySong) {
            rr.perSong[s] = xs::pySum(v) / static_cast<double>(v.size());
            ps[s] = Json(rr.perSong[s]);
            vals.push_back(rr.perSong[s]);
        }
        for (const auto& s : order) clusters.push_back(bySong[s]);
        logged("cluster_bootstrap_ci", "cluster_bootstrap_ci");
        Json row = xs::clusterBootstrapCi(clusters, [](const std::vector<double>& v) { return xs::mean(v); },
                                          static_cast<int>(in.c("RESAMPLES").asInt()), xs::kBootstrapSeed, 0.95,
                                          std::string(kDetectors[det]) + " recall");
        if (!clusters.empty()) out.clusterBootstraps.push(Json(static_cast<std::int64_t>(clusters.size())));
        row["estimate"] = Json(vals.empty() ? xs::kNaN : xs::pySum(vals) / static_cast<double>(vals.size()));
        row["per_song"] = ps;
        row["n_songs"] = Json(static_cast<std::int64_t>(vals.size()));
        rr.row = row;
        return rr;
    }

    Json rate(std::int64_t k, std::int64_t n) {
        Json w;
        if (n) {
            logged("wilson", "wilson_ci");
            const auto [lo, hi] = xs::wilson(k, n);
            w = Json::array();
            w.push(Json(lo));
            w.push(Json(hi));
        }
        return obj({{"k", Json(k)}, {"n", Json(n)},
                    {"rate", n ? Json(static_cast<double>(k) / static_cast<double>(n)) : Json()}, {"wilson", w}});
    }

    // Mann-Whitney AUC from mid-ranks over (label, score) units.
    static double auc(std::vector<std::pair<int, double>> units) {
        double n1 = 0;
        for (const auto& u : units) n1 += u.first;
        const double n0 = static_cast<double>(units.size()) - n1;
        if (n1 == 0 || n0 == 0) return xs::kNaN;
        std::stable_sort(units.begin(), units.end(), [](const auto& a, const auto& b) { return a.second < b.second; });
        double rankSum = 0.0;
        std::size_t i = 0;
        while (i < units.size()) {
            std::size_t j = i;
            while (j < units.size() && units[j].second == units[i].second) ++j;
            std::int64_t pos = 0;
            for (std::size_t k = i; k < j; ++k) pos += units[k].first;
            rankSum += static_cast<double>(pos) * (static_cast<double>(i + j + 1) / 2.0);
            i = j;
        }
        return (rankSum - n1 * (n1 + 1) / 2.0) / (n1 * n0);
    }

    Json aucRow(const std::vector<const Case*>& cases, const std::vector<const Neg*>& negs, int det) {
        std::vector<std::string> order;
        std::map<std::string, std::vector<std::pair<int, double>>> cl;
        auto add = [&](const std::string& song, int label, const Json& d) {
            if (!cl.count(song)) order.push_back(song);
            cl[song].push_back({label, num(d["score"])});
        };
        for (const auto* c : cases)
            if (!c->det[det].isNull()) add(c->song, 1, c->det[det]);
        for (const auto* g : negs)
            if (!g->det[det].isNull()) add(g->song, 0, g->det[det]);
        std::vector<std::pair<int, double>> units;
        std::vector<std::vector<double>> clusters;  // global unit indices: the draws depend on the sizes only
        for (const auto& s : order) {
            std::vector<double> idx;
            for (const auto& u : cl[s]) {
                idx.push_back(static_cast<double>(units.size()));
                units.push_back(u);
            }
            clusters.push_back(idx);
        }
        const auto stat = [&units](const std::vector<double>& idx) {
            std::vector<std::pair<int, double>> u;
            u.reserve(idx.size());
            for (double x : idx) u.push_back(units[static_cast<std::size_t>(x)]);
            return auc(u);
        };
        logged("cluster_bootstrap_ci", "cluster_bootstrap_ci");
        Json row = xs::clusterBootstrapCi(clusters, stat, static_cast<int>(in.c("RESAMPLES").asInt()), xs::kBootstrapSeed,
                                          0.95, std::string(kDetectors[det]) + " roc auc");
        if (!clusters.empty()) out.clusterBootstraps.push(Json(static_cast<std::int64_t>(clusters.size())));
        row["estimate"] = Json(auc(units));
        return row;
    }

    Json calibrate(const std::vector<const Case*>& cases, const std::vector<const Neg*>& negs, int det,
                   const std::set<std::string>& cal, const std::set<std::string>& test) {
        auto pts = [&](const std::set<std::string>& songs, std::vector<Json>& pos, std::vector<Json>& neg) {
            for (const auto* c : cases)
                if (songs.count(c->song) && !c->det[det].isNull()) pos.push_back(c->det[det]["score"]);
            for (const auto* g : negs)
                if (songs.count(g->song) && !g->det[det].isNull()) neg.push_back(g->det[det]["score"]);
        };
        std::vector<Json> pos, neg;
        pts(cal, pos, neg);
        if (pos.empty() || neg.empty())
            return obj({{"status", Json("not_estimable")}, {"reason", Json("calibration fold lacks positives or negatives")}});
        std::vector<Json> thresholds;  // sorted(set(pos + neg)): the first of equal values is kept
        for (const auto* list : {&pos, &neg})
            for (const auto& s : *list)
                if (std::none_of(thresholds.begin(), thresholds.end(), [&](const Json& t) { return num(t) == num(s); }))
                    thresholds.push_back(s);
        std::stable_sort(thresholds.begin(), thresholds.end(), [](const Json& a, const Json& b) { return num(a) < num(b); });
        auto count = [](const std::vector<Json>& v, double thr) {
            std::int64_t k = 0;
            for (const auto& s : v) k += num(s) >= thr;
            return k;
        };
        std::optional<std::pair<double, Json>> best;
        for (const auto& thr : thresholds) {
            const double j = static_cast<double>(count(pos, num(thr))) / static_cast<double>(pos.size()) -
                             static_cast<double>(count(neg, num(thr))) / static_cast<double>(neg.size());
            if (!best || j >= best->first) best = std::make_pair(j, thr);
        }
        std::vector<Json> tp, tn;
        pts(test, tp, tn);
        const double thr = num(best->second);
        Json o = obj({{"threshold", best->second}, {"calibration_youden", Json(best->first)}});
        o["test_recall"] = rate(count(tp, thr), static_cast<std::int64_t>(tp.size()));
        o["test_false_positive"] = rate(count(tn, thr), static_cast<std::int64_t>(tn.size()));
        return o;
    }

    Json folds(std::set<std::string>& cal, std::set<std::string>& test) const {
        auto songs = strings(in.c("ALL_SONGS"));
        xs::PyRandom rng(static_cast<std::uint64_t>(in.c("FOLD_SEED").asInt()));
        for (std::size_t i = songs.size(); i-- > 1;) std::swap(songs[i], songs[rng.randbelow(i + 1)]);
        const std::size_t h = std::min<std::size_t>(12, songs.size());
        std::vector<std::string> a(songs.begin(), songs.begin() + h), b(songs.begin() + h, songs.end());
        std::sort(a.begin(), a.end());
        std::sort(b.begin(), b.end());
        cal = {a.begin(), a.end()};
        test = {b.begin(), b.end()};
        return obj({{"calibration", strs(a)}, {"test", strs(b)}, {"rule", Json("random.Random(20261203).shuffle")}});
    }

    static Json caseJson(const Case& c) {
        Json o = obj({{"id", Json(c.id)}, {"song", Json(c.song)}, {"transform", Json(c.transform)},
                      {"level", Json(c.level)}, {"seed", c.seed}, {"targets", c.targets}});
        for (int d = 0; d < 3; ++d) o[kDetectors[d]] = c.det[d];
        return o;
    }
    static Json negJson(const Neg& g) {
        Json o = obj({{"id", Json(g.id)}, {"source", Json(g.source)}, {"motif_song", Json(g.song)},
                      {"transform", Json(g.transform)}, {"against", Json(g.against)}, {"related", Json(g.related)}});
        for (int d = 0; d < 3; ++d) o[kDetectors[d]] = g.det[d];
        return o;
    }

    // ------------------------------------------------------------------------------------- stages
    EntryOutput stage() {
        Json& r = out.result;
        r = Json::object();
        if (in.stage == "catalog") {
            const auto missing = catalogMissing(last("catalog"));
            r["stop"] = missing.empty() ? Json() : catalogStop(missing);
            r["check"] = strs({"catalog", "missing", join(missing)});
            return out;
        }
        const Mg286 m = mg286();
        Json groups = Json::array();
        for (const auto& g : plan(m)) {
            Json cases = Json::array(), negs = Json::array();
            for (const auto& c : g.cases)
                cases.push(obj({{"id", Json(c.id)}, {"level", Json(c.level)}, {"seed", c.seed}}));
            for (std::size_t i = 0; i < g.negs.size(); ++i)
                negs.push(obj({{"id", Json(g.negs[i].id)}, {"source", Json(g.negs[i].source)},
                               {"against", Json(g.negs[i].against)}, {"file", g.negFiles.asArray()[i]},
                               {"related", Json(g.negs[i].related)}}));
            groups.push(obj({{"song", Json(g.song)}, {"transform", Json(g.transform)}, {"song_file", Json(g.songFile)},
                             {"cases", cases}, {"negatives", negs}}));
        }
        r["groups"] = groups;
        r["mg286"] = m.reason.empty() ? Json(static_cast<std::int64_t>(m.plans.size())) : Json(m.reason);
        writeRunJson(in, out, "plan.json", r);
        return out;
    }

    // ------------------------------------------------------------------------------------- full analysis
    EntryOutput full() {
        pop("catalog", "catalog");
        const auto missingCmds = catalogMissing(last("catalog"));
        if (!missingCmds.empty()) {
            out.result = catalogStop(missingCmds);
            return out;
        }
        const Mg286 m = mg286();
        if (needArray(in.steps, "mg286_missing", "steps", "steps.json").size() == 0) pop("corpus", "corpus");
        std::vector<Group> groups = plan(m);
        const fs::path work = in.runDir / "cases";
        for (auto& g : groups) {
            for (auto& c : g.cases) {
                Json refusal;
                const auto plant = call(pop("plant", c.id + "|plant"), c.id + "|plant", &refusal);
                if (!plant) {
                    c.refusal = refusal;
                    continue;
                }
                const std::string lp = "cases/" + c.id + "/labels.json";
                const auto bytes = readRunInput(in, out, lp);  // MG-943 T003: listed in inputs_read
                if (!bytes) throw AnalysisError("FileNotFoundError", "[Errno 2] No such file or directory: '" + lp + "'");
                const auto doc = parseJson(*bytes);
                if (!doc) throw AnalysisError("JSONDecodeError", lp + " is not JSON");
                const Json& occ = get(*doc, "occurrences");
                if (!truthy(occ)) {
                    exclude(c.id + "|plant", "no planted occurrence in the labels");
                    continue;
                }
                if (!occ.isArray()) throw EvidenceError(kExitValidation, "entry.validation.key_type", lp + ": occurrences is not a list");
                c.targets = Json::array();
                for (const auto& o : occ.asArray()) {
                    Json t = Json::object();
                    for (const char* k : {"track", "start_tick", "end_tick"}) t[k] = need(o, k, "occurrences[]", lp);
                    c.targets.push(t);
                }
                for (int d = 0; d < 2; ++d) {
                    const auto found = detect(c.id + "|" + kDetectors[d]);
                    c.det[d] = found ? positiveResult(*found, c.targets) : Json();
                }
                c.det[2] = screen(c.id + "|screen");
            }
            std::error_code ec;
            if (!fs::is_regular_file(work / pathFromUtf8(g.song + "-" + g.transform + "-L1") / "labels.json", ec)) {
                g.negs.clear();  // the old loop never reached them
                continue;
            }
            for (auto& n : g.negs) {
                for (int d = 0; d < 2; ++d) {
                    const auto found = detect(n.id + "|" + kDetectors[d]);
                    if (!found) continue;
                    std::optional<Json> top;
                    for (const auto& f : *found)
                        if (!top || num(f["score"]) > num(*top)) top = f["score"];
                    n.det[d] = obj({{"flag", Json(!found->empty())}, {"score", top ? *top : Json(0.0)}});
                }
                n.det[2] = screen(n.id + "|screen");
            }
        }
        if (next != callsList().size())
            throw EvidenceError(kExitValidation, "entry.validation.steps",
                                "steps.json lists " + std::to_string(callsList().size() - next) + " call(s) the old flow never makes (extra call)");
        std::vector<const Case*> cases;
        std::vector<const Neg*> negs, unrelated;
        Json casesJ = Json::array(), negsJ = Json::array();
        for (const auto& g : groups) {
            for (const auto& c : g.cases) cases.push_back(&c), casesJ.push(caseJson(c));
            for (const auto& n : g.negs) {
                negs.push_back(&n), negsJ.push(negJson(n));
                if (!n.related) unrelated.push_back(&n);
            }
        }
        // the old lists: every case first, then every negative (cluster insertion order follows them)
        writeRunJson(in, out, "cases.json",
                     obj({{"related_by_construction", in.c("RELATED_BY_CONSTRUCTION")}, {"related_source", Json(kRelatedSource)},
                          {"cases", casesJ}, {"negatives", negsJ}}));
        std::set<std::string> cal, test;
        Json secondary = obj({{"folds", folds(cal, test)},
                              {"related_by_construction", obj({{"pairs", in.c("RELATED_BY_CONSTRUCTION")}, {"source", Json(kRelatedSource)}})}});
        Json recall = Json::object(), byTransform = Json::object(), fpAll = Json::object(), aucAll = Json::object(),
             calibrated = Json::object(), flags = Json::array();
        for (const auto* g : negs) {
            if (!g->related) continue;
            std::vector<std::string> ds;
            for (int d = 0; d < 3; ++d)
                if (!g->det[d].isNull() && g->det[d]["flag"].asBool()) ds.push_back(kDetectors[d]);
            if (!ds.empty()) flags.push(obj({{"id", Json(g->id)}, {"detectors", strs(ds)}}));
        }
        RecallRow motif;
        for (int d = 0; d < 3; ++d) {
            RecallRow rr = recallRow(cases, d);
            recall[kDetectors[d]] = rr.row;
            if (d == 0) motif = rr;
            Json bt = Json::object();
            for (const auto& t : strings(in.c("USE_TRANSFORMS"))) {
                std::int64_t k = 0, n = 0;
                for (const auto* c : cases)
                    if (c->transform == t && !c->det[d].isNull()) ++n, k += c->det[d]["flag"].asBool();
                bt[t] = rate(k, n);
            }
            byTransform[kDetectors[d]] = bt;
            Json fp = Json::object();
            for (const char* source : {"a", "b", "c"}) {
                if (std::string(source) == "c" && !m.reason.empty()) {
                    fp[source] = obj({{"status", Json("not_estimable")}, {"reason", Json(m.reason)}});
                    continue;
                }
                std::int64_t kp = 0, np = 0, ks = 0, ns = 0;
                for (const auto* g : negs) {
                    if (g->source != source || g->det[d].isNull()) continue;
                    const bool f = g->det[d]["flag"].asBool();
                    ++ns, ks += f;
                    if (!g->related) ++np, kp += f;
                }
                Json pv = rate(kp, np);
                fp[source] = obj({{"primary_view", pv}, {"sensitivity_view", rate(ks, ns)}});
            }
            fpAll[kDetectors[d]] = fp;
            Json a = Json::object();
            a["primary_view"] = aucRow(cases, unrelated, d);
            a["sensitivity_view"] = aucRow(cases, negs, d);
            aucAll[kDetectors[d]] = a;
            calibrated[kDetectors[d]] = calibrate(cases, unrelated, d, cal, test);
        }
        secondary["recall"] = recall;
        secondary["recall_by_transform"] = byTransform;
        secondary["false_positive"] = fpAll;
        secondary["auc"] = aucAll;
        secondary["calibrated"] = calibrated;
        secondary["related_flags"] = flags;
        const double mu = in.c("MU").asDouble();
        const auto& perSong = motif.perSong;
        const double est = motif.row["estimate"].asDouble();
        // chore C36: refused plantings listed by song and counted as misses in the sensitivity
        Json listing = Json::object();
        std::int64_t refused = 0;
        for (const auto* c : cases) {
            if (c->refusal.isNull()) continue;
            ++refused;
            if (!listing.contains(c->song)) listing[c->song] = Json::array();
            listing[c->song].push(obj({{"case", Json(c->id)}, {"transform", Json(c->transform)}, {"size", Json(c->level)},
                                       {"refusal_code", c->refusal["code"]}, {"exit", c->refusal["exit"]}}));
        }
        secondary["refused_plantings"] = listing;
        {
            RecallRow s = recallRow(cases, 0, true);
            std::int64_t n = 0;
            for (const auto* c : cases) n += !c->refusal.isNull() || !c->det[0].isNull();
            const double se = s.row["estimate"].asDouble();
            Json sens = obj({{"metric", Json("mean per-song recall of the motif finder, refused plantings counted as misses")},
                             {"denominator", Json(n)}, {"planned", Json(static_cast<std::int64_t>(cases.size()))},
                             {"refused", Json(refused)}, {"estimate", s.row["estimate"]}, {"interval", s.row["interval"]},
                             {"interval_method", Json("cluster_bootstrap_ci")}, {"per_song", s.row["per_song"]},
                             {"n_songs", s.row["n_songs"]}, {"disagreement", Json()}});
            if (!perSong.empty() && s.row["n_songs"].asInt() && (se > mu) != (est > mu))
                sens["disagreement"] = Json("primary estimate " + xs::pyFormatG(est, 6) + " and sensitivity estimate " +
                                            xs::pyFormatG(se, 6) + " fall on different sides of " + xs::pyRepr(mu));
            secondary["recall_refusals_as_misses"] = sens;
        }
        if (perSong.size() < 2) {
            Json cov = Json::array();
            for (const auto* c : cases)
                cov.push(obj({{"unit", Json(c->id)}, {"status", Json(c->det[0].isNull() ? "excluded" : "observed")}}));
            out.result = obj({{"outcome", Json("not_estimable")},
                              {"reason", Json(std::to_string(perSong.size()) + " song(s) with an observed motif-finder recall")},
                              {"coverage", cov}, {"secondary", secondary}});
            return out;
        }
        // primary_test(): cluster_mean_t of the per-song recalls, limit p when they are all equal
        std::vector<double> vals;
        std::vector<std::vector<double>> single;
        for (const auto& [s, v] : perSong) vals.push_back(v), single.push_back({v});
        logged("cluster_mean_t", "cluster_mean_t");
        const Json t = xs::clusterMeanT(single, mu);
        Json p = get(t, "p_greater"), note = get(t, "reason");
        if (std::all_of(vals.begin(), vals.end(), [&](double v) { return v == vals[0]; })) {
            p = Json(vals[0] > mu ? 0.0 : 1.0);
            note = Json("all " + std::to_string(vals.size()) + " per-song recalls equal " + xs::pyRepr(vals[0]) + ": limit p used");
        }
        std::vector<double> sq;
        for (double v : vals) sq.push_back((v - est) * (v - est));
        const double sd = std::sqrt(xs::pySum(sq) / static_cast<double>(vals.size() - 1));
        std::vector<std::string> failing;
        for (const auto& t2 : strings(in.c("USE_TRANSFORMS"))) {
            const Json& rw = byTransform["motif"][t2];
            if (rw["n"].asInt() && rw["rate"].asDouble() < 0.5) failing.push_back(t2);
        }
        const bool support = !p.isNull() && num(p) < 0.05 && est > mu;
        const std::string outcome = support ? "support" : !failing.empty() ? "contrary" : "null";
        std::int64_t observed = 0;
        for (const auto* c : cases) observed += !c->det[0].isNull();
        Json prim = obj({{"metric", Json("mean per-song recall of the R6-019 motif finder at the shipped threshold")},
                         {"estimate", motif.row["estimate"]}, {"interval", motif.row["interval"]},
                         {"interval_method", Json("cluster_bootstrap_ci")}, {"n", Json(static_cast<std::int64_t>(perSong.size()))},
                         {"cases", Json(observed)}, {"p_raw", p},
                         {"test", Json("cluster_mean_t one-sided (H1: mean per-song recall > 0.8)")}, {"mu", in.c("MU")},
                         {"support_raw", Json(support)}, {"mde", Json(in.c("D_MDE").asDouble() * sd)},
                         {"mde_rule", Json("d 0.52 x per-song SD (recall units)")}, {"per_song", motif.row["per_song"]},
                         {"falsifier_types", strs(failing)}});
        if (truthy(note)) prim["note"] = note;
        Json res = obj({{"outcome", Json(outcome)}, {"primary", prim}, {"secondary", secondary}});
        if (outcome == "contrary") res["reason"] = Json("motif-finder recall below 0.5 for " + join(failing));
        else if (!failing.empty()) res["notes"] = Json("support predicate holds; falsifier types also below 0.5: " + join(failing));
        out.result = res;
        return out;
    }
};

}  // namespace

EntryDef e04Entry() {
    EntryDef e;
    e.id = "E04";
    e.summary = "E04 detector calibration (MG-770; migrated by MG-943)";
    e.constants = constants();
    e.methods = {"cluster_mean_t", "wilson", "cluster_bootstrap_ci", "auc_mann_whitney", "holm (R6-090)"};
    e.deviations = {};
    e.needsRoot = true;
    e.stages = {"catalog", "plan"};
    e.analyze = [](const EntryInput& in) {
        EntryOutput out;
        E04 run{in, out};
        return in.stage == "full" ? run.full() : run.stage();
    };
    return e;
}

}  // namespace mgevidence::entries
