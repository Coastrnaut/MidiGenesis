// E52 key-estimation accuracy, agreement and chord-map circularity (MG-809, R6-180; migrated by MG-937, Round 7 M2):
// the analysis of scripts/experiments/e52/analysis.py up to the R7 rewrite, ported literally over recorded studio
// results.
//
// The step list (scripts/experiments/e52/analysis.py) checks the catalog (`studio --help`), builds the passages of the
// split with validity.py (test split: frozen group-hash check), selects LIMIT passages per (class, length), calls
// `studio theory key --input P <options>` per passage and product estimator in the old order (a refused estimator is
// probed once), runs the frozen reference key finder in process and lists everything in steps.json: per passage its
// label, notes document, source file, call numbers and reference estimate. This file rebuilds the rows from those
// recorded results and writes per-passage.jsonl and returns the result the old script returned: accuracy cells,
// partial credit, chord following, Cohen's kappa with the variant-cluster bootstrap, two exact McNemar secondaries and
// the primary (notes_only exact accuracy, class K1 at 8 bars: Wilson, cluster bootstrap by variant, one-sided exact
// binomial tail against 0.90 with CPython's lgamma, MDE by bisection). Every constant below is the one source (B1).
#include "canonjson.h"
#include "entry.h"
#include "pyjson.h"

#include "midigenesis/analysis/experiment_stats.h"
#include "midigenesis/core/python_math.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <optional>
#include <set>

namespace mgevidence::entries {

namespace {

namespace xs = mg::xstats;
using mg::Json;

const char* const kRawNotRepresentable =
    "binomial exact accuracy of the notes-only estimator on K1 at 8 bars against 0.90 (exact one-sided "
    "binomial test); no paired units";

Json strs(std::initializer_list<const char*> v) {
    Json a = Json::array();
    for (const char* s : v) a.push(Json(s));
    return a;
}

Json estimator(const char* name, std::initializer_list<const char*> opts) {
    Json p = Json::array();
    p.push(Json(name));
    p.push(strs(opts));
    return p;
}

std::vector<Constant> constants() {
    Json est = Json::array();  // ordered: the old dict's insertion order is the call order
    est.push(estimator("notes_only", {"--mode", "notes_only", "--profile", "kk", "--bass-weight", "2"}));
    est.push(estimator("notes_only_bass1", {"--mode", "notes_only", "--profile", "kk", "--bass-weight", "1"}));
    est.push(estimator("notes_only_temperley", {"--mode", "notes_only", "--profile", "temperley", "--bass-weight", "2"}));
    est.push(estimator("notes_only_as", {"--mode", "notes_only", "--profile", "as", "--bass-weight", "2"}));
    est.push(estimator("shipped", {"--mode", "shipped", "--profile", "kk", "--bass-weight", "2"}));
    Json credit = Json::object();
    credit["exact"] = Json(1.0);
    credit["fifth"] = Json(0.5);
    credit["relative"] = Json(0.3);
    credit["parallel"] = Json(0.2);
    return {
        {"ESTIMATORS", est, false},
        {"LOCAL", strs({"reference", "baseline"}), false},
        {"SPLIT", Json("test"), true},
        {"PRIMARY_CLASS", Json("K1"), false},
        {"PRIMARY_BARS", Json(std::int64_t{8}), true},
        {"BAR_P0", Json(0.90), true},  // test only (the old test lowers it to show the support path)
        {"ALPHA", Json(0.05), false},
        {"POWER", Json(0.80), false},
        {"FOLLOW_BAR", Json(0.10), true},
        {"CREDIT", credit, false},
        {"RESAMPLES", Json(std::int64_t{10000}), true},
        {"BOOT_SEED", Json(std::int64_t{20261203}), false},
        {"LIMIT", Json(), true},
        {"RAW_TABLE_NOT_REPRESENTABLE", Json(kRawNotRepresentable), false},
    };
}

// ------------------------------------------------------------------------------------------------------- keys
struct Key {
    bool has = false;
    std::int64_t tonic = 0;
    std::string mode;
    bool operator==(const Key& o) const { return has == o.has && (!has || (tonic == o.tonic && mode == o.mode)); }
    bool operator!=(const Key& o) const { return !(*this == o); }
    Json json() const {
        if (!has) return Json();
        Json a = Json::array();
        a.push(Json(tonic));
        a.push(Json(mode));
        return a;
    }
};

std::int64_t pyMod12(std::int64_t x) { return ((x % 12) + 12) % 12; }

// `as_key`: (tonic, mode) of a product {tonic, mode} or reference {tonic_pc, mode} object; null for anything else.
// `where`/`file` name a studio-output position (strict reader) or are empty for the step list's own data.
Key asKey(const Json& k, const std::string& where = "", const std::string& file = "") {
    Key out;
    if (!k.isObject()) return out;
    const Json& t = k.contains("tonic") ? k["tonic"] : (file.empty() ? k["tonic_pc"] : need(k, "tonic_pc", where, file));
    const Json& m = file.empty() ? k["mode"] : need(k, "mode", where, file);
    out.has = true;
    out.tonic = pyMod12(t.isInt() ? t.asInt() : static_cast<std::int64_t>(t.asDouble()));
    out.mode = m.asString();
    return out;
}

struct Est {
    Key key;
    std::vector<Key> tied;
};

struct Score {
    bool correct = false, tonic = false, follows = false;
    Json relation;
};

bool correct(const Key& key, const std::vector<Key>& tied, const Json& acceptable) {
    std::vector<Key> acc;
    for (const auto& a : acceptable.asArray()) acc.push_back(asKey(a));
    if (acc.empty()) return !key.has;
    std::vector<Key> cand = {key};
    cand.insert(cand.end(), tied.begin(), tied.end());
    for (const auto& k : cand)
        if (k.has && std::find(acc.begin(), acc.end(), k) != acc.end()) return true;
    return false;
}

std::string relation(const Key& key, const Key& target) {
    if (!key.has || !target.has) return "other";
    const auto t = key.tonic, u = target.tonic;
    const std::string &m = key.mode, &n = target.mode;
    if (key == target) return "exact";
    if (m == n && (pyMod12(t - u) == 5 || pyMod12(t - u) == 7)) return "fifth";
    if (m != n && t == u) return "parallel";
    if ((m == "minor" && n == "major" && t == pyMod12(u + 9)) || (m == "major" && n == "minor" && t == pyMod12(u + 3)))
        return "relative";
    return "other";
}

// ------------------------------------------------------------------------------------------ exact binomial tail
// `upper_tail`: P(X >= k), X ~ Binomial(n, p), with CPython's lgamma, log, log1p, exp and sum().
double upperTail(std::int64_t k, std::int64_t n, double p) {
    if (k <= 0) return 1.0;
    if (k > n) return 0.0;
    if (p >= 1.0) return 1.0;
    const double lp = mg::pymath::log(p), lq = mg::pymath::log1p(-p);
    std::vector<double> terms;
    for (std::int64_t i = k; i <= n; ++i)
        terms.push_back(mg::pymath::exp(mg::pymath::lgamma(static_cast<double>(n + 1)) -
                                        mg::pymath::lgamma(static_cast<double>(i + 1)) -
                                        mg::pymath::lgamma(static_cast<double>(n - i + 1)) + static_cast<double>(i) * lp +
                                        static_cast<double>(n - i) * lq));
    return std::min(1.0, xs::pySum(terms));
}

// `mde_binomial`: the smallest gain over p0 the one-sided exact test detects with `power` at `alpha` (nullopt = None).
std::optional<double> mdeBinomial(std::int64_t n, double p0, double alpha, double power) {
    std::optional<std::int64_t> crit;
    for (std::int64_t k = 0; k <= n; ++k)
        if (upperTail(k, n, p0) <= alpha) {
            crit = k;
            break;
        }
    if (!crit) return std::nullopt;
    double lo = p0, hi = 1.0;
    if (upperTail(*crit, n, hi) < power) return std::nullopt;
    for (int s = 0; s < 60; ++s) {
        const double mid = (lo + hi) / 2;
        if (upperTail(*crit, n, mid) < power) lo = mid;
        else hi = mid;
    }
    return hi - p0;
}

// `kappa` over encoded (a, b) pairs (pairCode): categories as a set, po and pe as the old loops.
struct KeyCodes {
    std::vector<std::string> modes;
    std::int64_t code(const Key& k) {
        if (!k.has) return -1;
        auto it = std::find(modes.begin(), modes.end(), k.mode);
        if (it == modes.end()) {
            modes.push_back(k.mode);
            it = modes.end() - 1;
        }
        return k.tonic * 64 + (it - modes.begin());
    }
};
constexpr std::int64_t kPairBase = 100000;
double pairCode(std::int64_t a, std::int64_t b) { return static_cast<double>((a + 1) * kPairBase + (b + 1)); }

double kappa(const std::vector<double>& pairs) {
    const auto n = static_cast<std::int64_t>(pairs.size());
    if (!n) return xs::kNaN;
    std::vector<std::pair<std::int64_t, std::int64_t>> ab;
    std::set<std::int64_t> cats;
    std::int64_t same = 0;
    for (double x : pairs) {
        const auto c = static_cast<std::int64_t>(x);
        const std::int64_t a = c / kPairBase - 1, b = c % kPairBase - 1;
        ab.emplace_back(a, b);
        cats.insert(a);
        cats.insert(b);
        same += a == b;
    }
    const double po = static_cast<double>(same) / static_cast<double>(n);
    std::vector<double> terms;
    for (auto c : cats) {
        std::int64_t ca = 0, cb = 0;
        for (const auto& [a, b] : ab) {
            ca += a == c;
            cb += b == c;
        }
        terms.push_back((static_cast<double>(ca) / static_cast<double>(n)) * (static_cast<double>(cb) / static_cast<double>(n)));
    }
    const double pe = xs::pySum(terms);
    return pe == 1 ? 1.0 : (po - pe) / (1 - pe);
}

Json rate(std::int64_t k, std::int64_t n) {
    const auto [lo, hi] = xs::wilson(k, n);
    Json r = Json::object();
    r["k"] = Json(k);
    r["n"] = Json(n);
    r["rate"] = n ? Json(static_cast<double>(k) / static_cast<double>(n)) : Json();
    Json iv = Json::array();
    iv.push(Json(lo));
    iv.push(Json(hi));
    r["interval"] = iv;
    return r;
}

// `clean`: undefined values as null (run files are strict JSON).
Json clean(const Json& x) {
    if (x.isNumber() && !x.isInt() && std::isnan(x.asDouble())) return Json();
    if (x.isObject()) {
        Json o = Json::object();
        for (const auto& [k, v] : x.asObject()) o[k] = clean(v);
        return o;
    }
    if (x.isArray()) {
        Json a = Json::array();
        for (const auto& v : x.asArray()) a.push(clean(v));
        return a;
    }
    return x;
}

std::string fixed4(double x) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.4f", x);
    return buf;
}

// Python str() of a constant in a message (int or float repr).
std::string pyStr(const Json& v) { return v.isInt() ? std::to_string(v.asInt()) : pyFloatRepr(v.asDouble()); }

// ----------------------------------------------------------------------------------------------------- rows
struct Row {
    std::string passage, kind, cls, input;
    Json length, caseV, variant, acceptable;
    Key ck, nk, cmk;
    std::map<std::string, Est> estimates;
    std::map<std::string, Score> scores;
};

using Rows = std::vector<const Row*>;

Json acc(const Rows& rs, const std::string& name, const std::string& field = "correct") {
    std::int64_t k = 0, n = 0;
    for (const Row* r : rs) {
        const auto it = r->scores.find(name);
        if (it == r->scores.end()) continue;
        ++n;
        k += field == "correct" ? it->second.correct : field == "tonic_correct" ? it->second.tonic : it->second.follows;
    }
    return rate(k, n);
}

Json obj(std::initializer_list<std::pair<const char*, Json>> kv) {
    Json o = Json::object();
    for (const auto& [k, v] : kv) o[k] = v;
    return o;
}

EntryOutput analyze(const EntryInput& in) {
    EntryOutput out;
    const Json& steps = in.steps;
    const RecordedInputs& rec = *in.recorded;
    auto exclude = [&](const std::string& unit, const std::string& reason) {
        out.exclusions.push(obj({{"unit", Json(unit)}, {"reason", Json(reason)}}));
    };
    // 1. the catalog (`studio --help`): a refused read refuses the analysis; the ids are required.
    const Json& helpCall = need(steps, "help_call", "", "steps.json");
    if (!helpCall.isInt())
        throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json help_call is not a call number");
    const auto help = rec.envelopeOfCall(helpCall.asInt());
    if (!help.refused.empty())
        throw EvidenceError(kExitRefused, "entry.refused." + help.refused, "the catalog call: " + help.refused);
    bool hasKey = false;
    if (help.envelope) {
        const Json& env = *help.envelope;
        if (env.isObject() && env.contains("result") && env["result"].isObject()) {
            // `commands` is required when the call returned a result; each command names its id
            for (const auto& c : needArray(env["result"], "commands", "result", help.path).asArray())
                hasKey = hasKey || (needString(c, "id", "result.commands[]", help.path).asString() == "theory key");
        }
    }
    Json& res = out.result;
    if (!hasKey) {
        res["outcome"] = Json("not_estimable");
        res["reason"] = Json("no `studio theory key` (MG-757) in this build");
        Json cov = Json::array();
        cov.push(obj({{"unit", Json("all passages")}, {"status", Json("no_theory_key_command")}}));
        res["coverage"] = cov;
        return out;
    }
    // 2. the frozen group-hash check of the test split (done by the step list with validity.py)
    const Json& bad = needArray(steps, "bad_groups", "", "steps.json");
    if (bad.size()) {
        res["outcome"] = Json("not_estimable");
        res["reason"] = Json(std::to_string(bad.size()) + " fixture group(s) differ from the frozen hashes");
        Json cov = Json::array();
        for (const auto& g : bad.asArray()) cov.push(obj({{"unit", g}, {"status", Json("fixture_mismatch")}}));
        res["coverage"] = cov;
        return out;
    }
    // 3. rows: product estimates (replayed in the old loop order), reference, baseline, scores
    std::vector<std::pair<std::string, Json>> estimators;
    for (const auto& e : in.c("ESTIMATORS").asArray()) estimators.emplace_back(e.asArray()[0].asString(), e.asArray()[1]);
    std::vector<std::string> refusedOrder;
    std::map<std::string, std::string> refused;
    Json coverage = Json::array();
    std::vector<Row> rows;
    for (const auto& p : needArray(steps, "passages", "", "steps.json").asArray()) {
        const Json& lab = p["label"];
        const Json& con = lab["construction"];
        Row r;
        r.passage = lab["passage_id"].asString();
        r.kind = lab["kind"].asString();
        r.length = lab["length_bars"];
        r.cls = r.kind == "key" ? con["key_class"].asString() : "contradiction";
        r.caseV = con.contains("case") ? con["case"] : Json();
        r.variant = con.contains("variant") ? con["variant"] : Json(std::int64_t{0});
        const std::string src = p["src"].asString();
        r.input = src.substr(src.rfind('.') + 1);
        r.acceptable = lab["expected"].asArray()[0]["evidence"]["acceptable"];
        r.ck = asKey(lab.contains("construction_key") ? lab["construction_key"] : Json());
        r.nk = asKey(con.contains("notes_key") ? con["notes_key"] : Json());
        r.cmk = asKey(con.contains("chord_map_key") ? con["chord_map_key"] : Json());
        const Json& calls = p["calls"];
        for (const auto& [name, opts] : estimators) {
            if (refused.count(name)) continue;
            if (!calls.contains(name) || !calls[name].isInt())
                throw EvidenceError(kExitValidation, "entry.validation.steps",
                                    "steps.json: no theory key call of " + name + " for " + r.passage);
            const std::string unit = r.passage + "|" + name;
            const auto e = rec.envelopeOfCall(calls[name].asInt());
            if (!e.refused.empty()) {  // MG-909: a refused recorded read is a technical failure of that unit
                exclude(unit, "recorded input " + e.refused);
                out.technicalFailures.push(technicalFailure(e.path, e.refused));
                coverage.push(obj({{"unit", Json(unit)}, {"status", Json("excluded")}}));
                continue;
            }
            const Json env = e.envelope ? *e.envelope : Json();
            // optional: error.code exists only on a failed call's envelope (studio error envelopes); old default None
            std::string err;
            if (env.isObject() && env.contains("error") && env["error"].isObject() && env["error"]["code"].isString())
                err = env["error"]["code"].asString();
            const bool timeout = !e.exit.isInt();
            const std::int64_t c = timeout ? -1 : e.exit.asInt();
            if (!timeout && c == 2 && (err == "key.unknown_option" || err == "key.invalid_option")) {
                refused[name] = err;
                refusedOrder.push_back(name);
                coverage.push(obj({{"unit", Json(name)}, {"status", Json("refused: " + err)}}));
                continue;
            }
            const bool ok = env.isObject() && env.contains("ok") && env["ok"].isBool() && env["ok"].asBool();
            if (timeout || c != 0 || !e.envelope || !ok) {
                if (!timeout && c == 0 && e.envelope && !(env.isObject() && env.contains("ok")))
                    need(env, "ok", "", e.path);  // exit 0 needs the envelope's ok key (condition 9)
                exclude(unit, timeout ? "timeout" : "crash exit " + std::to_string(c));
                coverage.push(obj({{"unit", Json(unit)}, {"status", Json("excluded")}}));
                continue;
            }
            const Json& kr = needObject(needObject(env, "result", "", e.path), "key", "result", e.path);
            Est est;
            est.key = asKey(need(kr, "key", "result.key", e.path), "result.key.key", e.path);
            const Json& tied = need(kr, "tied", "result.key", e.path);
            if (tied.isBool() ? tied.asBool() : !tied.isNull())
                for (const auto& t : needArray(kr, "tied_keys", "result.key", e.path).asArray())
                    est.tied.push_back(asKey(t, "result.key.tied_keys[]", e.path));
            r.estimates[name] = est;
        }
        const Json& ref = p["reference"];
        if (ref.contains("refused")) {
            coverage.push(obj({{"unit", Json(r.passage + "|reference")}, {"status", Json("refused: " + ref["refused"].asString())}}));
        } else {
            Est est;
            est.key = asKey(ref["key"]);
            for (const auto& t : ref["tied_keys"].asArray()) est.tied.push_back(asKey(t));
            r.estimates["reference"] = est;
        }
        // `baseline`: the most frequent pitch class by duration as tonic, major (lowest on a tie)
        std::vector<double> x(12, 0.0);
        for (const auto& v : p["notes"]["voices"].asArray())
            for (const auto& nt : v["notes"].asArray())
                x[static_cast<std::size_t>(pyMod12(nt["pitch"].asInt()))] += nt["dur"].asDouble();
        const auto mx = std::max_element(x.begin(), x.end());
        Est base;
        if (*mx > 0) {
            base.key.has = true;
            base.key.tonic = mx - x.begin();
            base.key.mode = "major";
        }
        r.estimates["baseline"] = base;
        for (const auto& [name, est] : r.estimates) {
            const Key target = r.nk.has ? r.nk : r.ck;
            Score s;
            s.correct = correct(est.key, est.tied, r.acceptable);
            s.tonic = est.key.has && r.ck.has && est.key.tonic == r.ck.tonic;
            s.relation = target.has && (target.mode == "major" || target.mode == "minor") ? Json(relation(est.key, target)) : Json();
            s.follows = r.cmk.has && est.key == r.cmk && est.key != r.nk;
            r.scores[name] = s;
        }
        rows.push_back(std::move(r));
    }
    // per-passage.jsonl: json.dumps(sort_keys=True) per row, estimates as {key, tied}
    std::string jsonl;
    for (const auto& r : rows) {
        Json o = Json::object();
        o["passage"] = Json(r.passage);
        o["kind"] = Json(r.kind);
        o["length"] = r.length;
        o["class"] = Json(r.cls);
        o["case"] = r.caseV;
        o["variant"] = r.variant;
        o["input"] = Json(r.input);
        o["acceptable"] = r.acceptable;
        o["construction_key"] = r.ck.json();
        o["notes_key"] = r.nk.json();
        o["chord_map_key"] = r.cmk.json();
        Json es = Json::object(), sc = Json::object();
        for (const auto& [n, e] : r.estimates) {
            Json t = Json::array();
            for (const auto& k : e.tied) t.push(k.json());
            es[n] = obj({{"key", e.key.json()}, {"tied", t}});
        }
        for (const auto& [n, s] : r.scores)
            sc[n] = obj({{"correct", Json(s.correct)}, {"tonic_correct", Json(s.tonic)}, {"relation", s.relation},
                         {"follows_chord_map", Json(s.follows)}});
        o["estimates"] = es;
        o["scores"] = sc;
        jsonl += pyDumpsLine(o) + "\n";
    }
    if (!writeText(in.runDir / "per-passage.jsonl", jsonl))
        throw EvidenceError(kExitIo, "entry.io.write", "cannot write per-passage.jsonl");
    out.written["per-passage.jsonl"] = Json(*fileSha256(in.runDir / "per-passage.jsonl"));

    std::vector<std::string> names;
    for (const auto& [n, _] : estimators)
        if (!refused.count(n)) names.push_back(n);
    for (const auto& l : in.c("LOCAL").asArray()) names.push_back(l.asString());
    for (const auto& [n, _] : estimators)
        if (!refused.count(n)) coverage.push(obj({{"unit", Json(n)}, {"status", Json("scored")}}));
    Rows keyed, contra;
    for (const auto& r : rows) (r.kind == "key" ? keyed : r.kind == "contradiction" ? contra : keyed).push_back(&r);
    // (the old lists are filtered by kind; rows only hold key and contradiction passages)
    keyed.erase(std::remove_if(keyed.begin(), keyed.end(), [](const Row* r) { return r->kind != "key"; }), keyed.end());

    Json accuracy = Json::object();
    std::map<std::string, Rows> cells;
    for (const Row* r : keyed) cells[r->cls + "/" + pyStr(r->length)].push_back(r);
    for (const auto& name : names) {
        Json a = Json::object();
        for (const auto& [c, rs] : cells) a[c] = acc(rs, name, c.rfind("K4", 0) == 0 ? "tonic_correct" : "correct");
        if (!contra.empty()) a["contradiction"] = acc(contra, name);
        accuracy[name] = a;
    }
    const Json& creditTable = in.c("CREDIT");
    Json credit = Json::object();
    for (const auto& name : names) {
        std::vector<std::string> rel;
        Rows both = keyed;
        both.insert(both.end(), contra.begin(), contra.end());
        for (const Row* r : both) {
            const auto it = r->scores.find(name);
            if (it != r->scores.end() && !it->second.relation.isNull()) rel.push_back(it->second.relation.asString());
        }
        std::vector<double> pts;
        std::map<std::string, std::int64_t> counts;
        for (const auto& x : rel) {
            pts.push_back(creditTable.contains(x) ? creditTable[x].asDouble() : 0.0);
            ++counts[x];
        }
        Json rc = Json::object();
        for (const auto& [x, n] : counts) rc[x] = Json(n);
        credit[name] = obj({{"n", Json(static_cast<std::int64_t>(rel.size()))},
                            {"score", rel.empty() ? Json() : Json(xs::pySum(pts) / static_cast<double>(rel.size()))},
                            {"relations", rc}});
    }
    std::set<std::string> cases;
    for (const Row* r : contra) cases.insert(r->caseV.isString() ? r->caseV.asString() : "null");
    Json follow = Json::object();
    for (const auto& name : names) {
        Json f = acc(contra, name, "follows_chord_map");
        Json byCase = Json::object();
        for (const auto& c : cases) {
            Rows rs;
            for (const Row* r : contra)
                if ((r->caseV.isString() ? r->caseV.asString() : "null") == c) rs.push_back(r);
            byCase[c] = acc(rs, name, "follows_chord_map");
        }
        f["by_case"] = byCase;
        follow[name] = f;
    }
    const auto resamples = static_cast<int>(in.c("RESAMPLES").asInt());
    const auto bootSeed = static_cast<std::uint64_t>(in.c("BOOT_SEED").asInt());
    auto clusterBoot = [&](const std::vector<std::vector<double>>& cl, const xs::Statistic& stat, const char* effect) {
        std::int64_t nonEmpty = 0, units = 0;
        for (const auto& c : cl) {
            nonEmpty += !c.empty();
            units += static_cast<std::int64_t>(c.size());
        }
        if (units) out.clusterBootstraps.push(Json(nonEmpty));  // MG-721: every two-stage resample is gated
        return xs::clusterBootstrapCi(cl, stat, resamples, bootSeed, 0.95, effect);
    };
    Json kap = Json::object();
    for (const auto& [a, b] : {std::pair<const char*, const char*>{"shipped", "reference"}, {"notes_only", "reference"}}) {
        std::vector<std::string> order;
        std::map<std::string, std::vector<double>> clusters;
        KeyCodes codes;
        for (const Row* r : keyed) {
            const auto ia = r->estimates.find(a), ib = r->estimates.find(b);
            if (ia == r->estimates.end() || ib == r->estimates.end()) continue;
            const std::string v = pyDumpsLine(r->variant);
            if (!clusters.count(v)) order.push_back(v);
            clusters[v].push_back(pairCode(codes.code(ia->second.key), codes.code(ib->second.key)));
        }
        std::vector<std::vector<double>> cl;
        for (const auto& v : order) cl.push_back(clusters[v]);
        kap[std::string(a) + "_vs_" + b] = clusterBoot(cl, kappa, "cohen_kappa");
    }
    auto mcnemar = [&](const Rows& rs, const char* sid) {
        std::int64_t n = 0, b = 0, c = 0;
        for (const Row* r : rs) {
            const auto x = r->scores.find("notes_only"), y = r->scores.find("shipped");
            if (x == r->scores.end() || y == r->scores.end()) continue;
            ++n;
            b += x->second.correct && !y->second.correct;
            c += y->second.correct && !x->second.correct;
        }
        return obj({{"id", Json(sid)}, {"test", Json("exact McNemar, two-sided, notes_only vs shipped")}, {"n", Json(n)},
                    {"b", Json(b)}, {"c", Json(c)}, {"p_raw", Json(xs::mcnemarExact(b, c))}});
    };
    const std::string pClass = in.c("PRIMARY_CLASS").asString();
    const Json& pBars = in.c("PRIMARY_BARS");
    Rows prim;
    for (const Row* r : keyed)
        if (r->cls == pClass && r->length == pBars) prim.push_back(r);
    Json secondaries = Json::array();
    secondaries.push(mcnemar(contra, "E52.secondary.mcnemar_contradiction"));
    secondaries.push(mcnemar(prim, "E52.secondary.mcnemar_clear"));
    std::vector<Json> lengths;
    {
        std::map<std::string, Json> ls;  // sorted by value (lengths are integers)
        for (const Row* r : keyed) ls[pyDumpsLine(r->length)] = r->length;
        for (const auto& [_, v] : ls) lengths.push_back(v);
        std::sort(lengths.begin(), lengths.end(), [](const Json& x, const Json& y) { return x.asDouble() < y.asDouble(); });
    }
    Json curve = Json::object();
    for (const auto& name : names) {
        Json c = Json::object();
        for (const auto& L : lengths) {
            Rows rs;
            for (const Row* r : keyed)
                if (r->cls == pClass && r->length == L) rs.push_back(r);
            c[pyStr(L)] = acc(rs, name);
        }
        curve[name] = c;
    }
    Json refusedJ = Json::object();
    for (const auto& [n, e] : refused) refusedJ[n] = Json(e);
    const bool shipped = std::find(names.begin(), names.end(), "shipped") != names.end();
    Json secondary = obj({{"accuracy", accuracy}, {"partial_credit", credit}, {"chord_following", follow}, {"kappa", kap},
                          {"shipped_clear", shipped ? acc(prim, "shipped") : Json()},
                          {"length_curve", curve},
                          {"baseline", obj({{"exact", acc(keyed, "baseline")}, {"tonic", acc(keyed, "baseline", "tonic_correct")}})},
                          {"refused", refusedJ},
                          {"counts", obj({{"key_passages", Json(static_cast<std::int64_t>(keyed.size()))},
                                          {"contradiction_cases", Json(static_cast<std::int64_t>(contra.size()))}})}});
    std::int64_t n = 0, k = 0;
    std::vector<std::string> variantOrder;
    std::map<std::string, std::vector<double>> pc;
    for (const Row* r : prim) {
        const auto it = r->scores.find("notes_only");
        if (it == r->scores.end()) continue;
        ++n;
        k += it->second.correct;
        const std::string v = pyDumpsLine(r->variant);
        if (!pc.count(v)) variantOrder.push_back(v);
        pc[v].push_back(it->second.correct ? 1.0 : 0.0);
    }
    Json arms = Json::object();
    for (const auto& name : names) {
        std::int64_t c = 0;
        for (const auto& r : rows) c += r.scores.count(name) > 0;
        arms[name] = Json(c);
    }
    Json achieved = obj({{"arms", arms}});
    const std::string barsS = pyStr(pBars);
    if (!n) {
        res["outcome"] = Json("not_estimable");
        res["reason"] = Json("no scored notes_only estimate on the clear class at " + barsS + " bars");
        if (!coverage.size()) coverage.push(obj({{"unit", Json("primary")}, {"status", Json("no_units")}}));
        res["coverage"] = coverage;
        res["secondary"] = secondary;
        res["achieved"] = achieved;
        res = clean(res);
        return out;
    }
    const double p0 = in.c("BAR_P0").asDouble(), alpha = in.c("ALPHA").asDouble(), power = in.c("POWER").asDouble();
    const double accP = static_cast<double>(k) / static_cast<double>(n);
    const auto [lo, hi] = xs::wilson(k, n);
    std::vector<std::vector<double>> cl;
    for (const auto& v : variantOrder) cl.push_back(pc[v]);
    const Json boot = clusterBoot(cl, [](const std::vector<double>& v) { return xs::mean(v); }, "accuracy");
    const double pRaw = upperTail(k, n, p0);
    const auto m = mdeBinomial(n, p0, alpha, power);
    if (!follow.contains("notes_only"))
        throw EvidenceError(kExitValidation, "entry.validation.notes_only", "notes_only was refused: no primary estimator");
    const Json& fol = follow["notes_only"];
    if (!m)
        secondary["mde_note"] = Json("no attainable one-sided exact test at n = " + std::to_string(n) +
                                     ": even accuracy 1 is not detected with power " + pyStr(in.c("POWER")) +
                                     "; mde is reported as the largest possible gain");
    Json iv = Json::array();
    iv.push(Json(lo));
    iv.push(Json(hi));
    Json primary = obj({{"metric", Json("notes_only (KK, bass 2.0) exact key accuracy, class " + pClass + " at " + barsS +
                                        " bars; one-sided exact binomial against " + pyStr(in.c("BAR_P0")))},
                        {"estimate", Json(accP)}, {"k", Json(k)}, {"n", Json(n)}, {"interval", iv},
                        {"interval_method", Json("wilson_ci")}, {"interval_bootstrap", boot},
                        {"interval_unit", Json("cluster:variant")}, {"p_raw", Json(pRaw)},
                        {"mde", Json(m ? *m : 1.0 - p0)}, {"mde_unit", Json("accuracy above 0.90")}});
    res["primary"] = primary;
    res["secondaries"] = secondaries;
    res["secondary"] = secondary;
    res["coverage"] = coverage;
    res["achieved"] = achieved;
    const double folHi = fol["interval"].asArray()[1].isNumber() ? fol["interval"].asArray()[1].asDouble() : xs::kNaN;
    const double followBar = in.c("FOLLOW_BAR").asDouble();
    const bool folN = fol["n"].asInt() != 0;
    if (hi < p0 || (folN && folHi > followBar)) {
        res["outcome"] = Json("contrary");
        res["reason"] = Json(hi < p0 ? "notes_only clear-class accuracy " + fixed4(accP) + " below " + pyStr(in.c("BAR_P0")) +
                                           " (Wilson upper " + fixed4(hi) + ")"
                                     : "notes_only follows the chord map (Wilson upper " + fixed4(folHi) + " > " +
                                           pyStr(in.c("FOLLOW_BAR")) + ")");
    } else if (pRaw < alpha && accP > p0) {
        res["outcome"] = Json("support");
    } else {
        res["outcome"] = Json("null");
        res["reason"] = Json("notes_only clear-class accuracy " + fixed4(accP) + " not distinguished above " +
                             pyStr(in.c("BAR_P0")));
    }
    res = clean(res);
    return out;
}

}  // namespace

EntryDef e52Entry() {
    EntryDef e;
    e.id = "E52";
    e.summary = "key-estimation accuracy, agreement and chord-map circularity (MG-809, R6-180; migrated by MG-937)";
    e.constants = constants();
    e.methods = {"wilson_ci", "cluster_bootstrap_ci", "exact binomial tail (local)", "mcnemar_exact",
                 "cohen_kappa (local)"};
    e.analyze = analyze;
    return e;
}

}  // namespace mgevidence::entries
