// Independent calibration, ranking, study-statistics and validity-statistics oracles (MG-863, R6-287).
// Standard C++20 only; written from the documented definitions of the former Python oracles (MG-273, MG-274, MG-285,
// MG-287), never from product sources. Comparison tolerances are the Python oracles':
//   calibration 1e-9; ranking exact; signed-rank n/zeros/W+/W- exact, p and r 1e-9; Holm adjusted 1e-12, decisions
//   exact; Spearman, Kendall tau-b and Krippendorff alpha 1e-9 with unknown equal only to unknown.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <map>
#include <numeric>
#include <optional>
#include <set>
#include <sstream>

#include "pyfmt.h"
#include "pyrandom.h"
#include "stats.h"

namespace oracle {

// ---------------------------------------------------------------------------------------------------------------
// shared helpers

void writePlan(const std::string& work, const std::vector<Step>& steps) {
    const std::string path = work + "/plan.txt";
    std::ofstream f(path, std::ios::binary);
    if (!f) throw InputError("cannot write " + path);
    for (const Step& s : steps) {
        f << s.out;
        for (const std::string& a : s.args) {
            std::string enc;
            for (char c : a) {
                if (c == ';') enc += "%3B";
                else enc.push_back(c);
            }
            f << '\t' << enc;
        }
        f << '\n';
    }
}

JValue readOutput(const std::string& work, const std::string& name) {
    const std::string path = work + "/" + name;
    std::ifstream f(path, std::ios::binary);
    if (!f) throw InputError("cannot read " + path);
    std::ostringstream ss;
    ss << f.rdbuf();
    try {
        return parseJson(ss.str());
    } catch (const std::exception& e) {
        throw InputError("cannot parse " + path + ": " + e.what());
    }
}

JValue* member(JValue& v, const std::string& key) {
    if (v.kind != JValue::Kind::Object) return nullptr;
    for (auto& kv : v.obj) {
        if (kv.first == key) return &kv.second;
    }
    return nullptr;
}

int applyPerturbs(const Options& o, const std::string& label, JValue& obj) {
    int n = 0;
    for (const Perturb& p : o.perturbs) {
        if (p.caseLabel != label) continue;
        JValue* m = member(obj, p.field);
        if (!m) throw InputError("perturb: case " + label + " has no field " + p.field);
        if (m->kind == JValue::Kind::Bool) {
            m->b = !m->b;  // any delta flips a decision
        } else {
            m->kind = JValue::Kind::Number;
            m->num += p.delta;
            m->isInt = false;
        }
        ++n;
    }
    return n;
}

std::string show(const JValue& v) {
    switch (v.kind) {
    case JValue::Kind::Null: return "None";
    case JValue::Kind::Bool: return v.b ? "True" : "False";
    case JValue::Kind::Number: return v.isInt ? std::to_string(static_cast<long long>(v.num)) : pyRepr(v.num);
    case JValue::Kind::String: return "'" + v.str + "'";
    case JValue::Kind::Array: {
        std::string s = "[";
        for (std::size_t i = 0; i < v.arr.size(); ++i) s += (i ? ", " : "") + show(v.arr[i]);
        return s + "]";
    }
    case JValue::Kind::Object: {
        std::string s = "{";
        for (std::size_t i = 0; i < v.obj.size(); ++i) s += (i ? ", '" : "'") + v.obj[i].first + "': " + show(v.obj[i].second);
        return s + "}";
    }
    }
    return "?";
}

namespace {

std::optional<double> optNum(const JValue& v) {
    if (v.isNull()) return std::nullopt;
    return v.d();
}

bool close(const std::optional<double>& a, const std::optional<double>& b, double tol) {
    if (!a || !b) return !a && !b;
    return std::fabs(*a - *b) <= tol;
}

// Strict variant (|a - b| < tol), as the validity oracle compared.
bool closeLt(const std::optional<double>& a, const std::optional<double>& b, double tol) {
    if (!a || !b) return !a && !b;
    return std::fabs(*a - *b) < tol;
}

int finish(const std::vector<std::string>& bad, const std::string& summary) {
    for (std::size_t i = 0; i < bad.size() && i < 20; ++i) std::cout << "MISMATCH " << bad[i] << "\n";
    std::cout << summary << std::endl;
    return bad.empty() ? 0 : 1;
}

std::string joinInts(const std::vector<long long>& v, const char* sep) {
    std::string s;
    for (std::size_t i = 0; i < v.size(); ++i) s += (i ? sep : "") + std::to_string(v[i]);
    return s;
}

}  // namespace

// ---------------------------------------------------------------------------------------------------------------
// calibration (MG-273): quantiles by Hyndman-Fan definition 7, bands, held-out coverage

namespace {

// statistics.quantiles(v, n=100, method="inclusive")[p*100 - 1]; a single value is returned as is.
double q7(std::vector<double> v, double p) {
    std::sort(v.begin(), v.end());
    if (v.size() == 1) return v[0];
    const long long n = 100;
    const long long i = std::llround(p * 100.0);
    const long long m = static_cast<long long>(v.size()) - 1;
    const long long j = (i * m) / n;
    const long long delta = (i * m) % n;
    return (v[static_cast<std::size_t>(j)] * static_cast<double>(n - delta) +
            v[static_cast<std::size_t>(j + 1)] * static_cast<double>(delta)) / static_cast<double>(n);
}

std::vector<double> nums(const JValue& arr) {
    std::vector<double> out;
    for (const JValue& x : arr.arr) out.push_back(x.d());
    return out;
}

}  // namespace

std::vector<Step> planCalibration(const Options&) { return {{"calibrate.json", {"calibrate"}}}; }

int checkCalibration(const Options& o) {
    JValue rep = readOutput(o.work, "calibrate.json");
    std::vector<std::string> bad;
    if (!rep.has("schema") || rep["schema"].kind != JValue::Kind::String || rep["schema"].s() != "mg.calibration.v1")
        bad.push_back("schema");
    JValue* targets = member(rep, "targets");
    if (!targets) throw InputError("calibrate.json has no targets");
    long long pooledIn = 0;
    long long pooledN = 0;
    constexpr double TOL = 1e-9;
    for (JValue& t : targets->arr) {
        const std::string key = t["style"].s() + "/" + t["metric"].s();
        applyPerturbs(o, key, t);
        const std::vector<double> cal = nums(t["calibration_values"]);
        const std::vector<double> held = nums(t["held_out_values"]);
        if (t["known"].i() != static_cast<long long>(cal.size()) || t["held_out_known"].i() != static_cast<long long>(held.size()) ||
            t["known"].i() > t["total"].i())
            bad.push_back(key + " counts");
        const bool suff = cal.size() >= 5;
        if (t["sufficient"].truthy() != suff) bad.push_back(key + " sufficient");
        if (!cal.empty()) {
            const std::vector<std::pair<std::string, double>> exp = {
                {"q10", q7(cal, 0.10)}, {"q25", q7(cal, 0.25)}, {"q50", q7(cal, 0.50)}, {"q75", q7(cal, 0.75)},
                {"q90", q7(cal, 0.90)}, {"mean", fsum(cal.data(), cal.size()) / static_cast<double>(cal.size())}};
            for (const auto& [k, v] : exp) {
                if (!close(optNum(t[k]), v, TOL)) bad.push_back(key + " " + k + " " + show(t[k]) + " != " + pyRepr(v));
            }
        }
        const double conf = t["confidence"].d();
        if (!(0.0 <= conf && conf < 1.0)) bad.push_back(key + " confidence");
        if (suff) {
            const double low = std::min(1.0, std::max(0.0, q7(cal, 0.10) - 0.02));
            const double high = std::min(1.0, std::max(0.0, q7(cal, 0.90) + 0.02));
            if (!(close(optNum(t["low"]), low, TOL) && close(optNum(t["high"]), high, TOL)))
                bad.push_back(key + " band " + show(t["low"]) + "," + show(t["high"]) + " != " + pyRepr(low) + "," + pyRepr(high));
            long long inside = 0;
            for (double x : held) inside += (low <= x && x <= high) ? 1 : 0;
            if (t["held_out_inside"].i() != inside)
                bad.push_back(key + " inside " + show(t["held_out_inside"]) + " != " + std::to_string(inside));
            const std::optional<double> cov =
                held.empty() ? std::nullopt : std::optional<double>(static_cast<double>(inside) / static_cast<double>(held.size()));
            if (!close(optNum(t["held_out_coverage"]), cov, TOL)) bad.push_back(key + " coverage");
            pooledIn += inside;
            pooledN += static_cast<long long>(held.size());
        } else if (!t["low"].isNull() || !t["held_out_coverage"].isNull()) {
            bad.push_back(key + " insufficient target carries a band");
        }
    }
    const std::optional<double> pooled =
        pooledN ? std::optional<double>(static_cast<double>(pooledIn) / static_cast<double>(pooledN)) : std::nullopt;
    if (!close(optNum(rep["held_out_coverage"]), pooled, TOL))
        bad.push_back("pooled coverage " + show(rep["held_out_coverage"]) + " != " + pyReprOpt(pooled));
    return finish(bad, std::to_string(targets->arr.size()) + " targets, " + std::to_string(bad.size()) +
                           " mismatches; pooled held-out coverage " + pyReprOpt(pooled));
}

// ---------------------------------------------------------------------------------------------------------------
// ranking (MG-274): brute-force Pareto dominance and fronts by definition

namespace {

using Vec = std::vector<std::optional<double>>;

bool dominates(const Vec& a, const Vec& b, const std::string& policy) {
    bool strict = false;
    for (std::size_t k = 0; k < a.size() && k < b.size(); ++k) {
        if ((!a[k] || !b[k]) && policy == "incomparable") return false;
        const double x = a[k] ? *a[k] : -1.0;
        const double y = b[k] ? *b[k] : -1.0;
        if (x < y) return false;
        if (x > y) strict = true;
    }
    return strict;
}

std::vector<std::vector<long long>> frontsByDefinition(const std::vector<Vec>& vals, const std::string& policy) {
    std::set<std::size_t> remaining;
    for (std::size_t i = 0; i < vals.size(); ++i) remaining.insert(i);
    std::vector<std::vector<long long>> fronts;
    while (!remaining.empty()) {
        std::vector<long long> f;
        for (std::size_t i : remaining) {
            bool dominated = false;
            for (std::size_t j : remaining) {
                if (j != i && dominates(vals[j], vals[i], policy)) {
                    dominated = true;
                    break;
                }
            }
            if (!dominated) f.push_back(static_cast<long long>(i));
        }
        for (long long i : f) remaining.erase(static_cast<std::size_t>(i));
        fronts.push_back(f);
    }
    return fronts;
}

}  // namespace

std::vector<Step> planRanking(const Options&) { return {{"rank.json", {"rank-synthetic"}}}; }

int checkRanking(const Options& o) {
    JValue rep = readOutput(o.work, "rank.json");
    JValue* policies = member(rep, "policies");
    if (!policies) throw InputError("rank.json has no policies");
    std::vector<std::string> bad;
    std::size_t n = 0;
    for (JValue& p : policies->arr) {
        const std::string policy = p["policy"].s();
        JValue* cands = member(p, "candidates");
        if (!cands) throw InputError("rank.json: policy " + policy + " has no candidates");
        n = cands->arr.size();
        std::vector<Vec> vals;
        for (JValue& c : cands->arr) {
            applyPerturbs(o, policy + "/" + c["id"].s(), c);
            Vec v;
            for (const JValue& x : c["values"].arr) v.push_back(optNum(x));
            vals.push_back(v);
        }
        const auto exp = frontsByDefinition(vals, policy);
        std::vector<std::vector<long long>> got;
        for (const JValue& f : p["fronts"].arr) {
            std::vector<long long> row;
            for (const JValue& x : f.arr) row.push_back(x.i());
            got.push_back(row);
        }
        if (exp != got)
            bad.push_back(policy + ": fronts differ (" + std::to_string(exp.size()) + " expected, " + std::to_string(got.size()) + " reported)");
        for (std::size_t k = 0; k < exp.size(); ++k) {
            for (long long i : exp[k]) {
                const JValue& c = cands->arr[static_cast<std::size_t>(i)];
                if (c["front"].i() != static_cast<long long>(k))
                    bad.push_back(policy + ": " + c["id"].s() + " front " + show(c["front"]) + " != " + std::to_string(k));
            }
        }
        for (std::size_t i = 0; i < n; ++i) {
            long long by = 0;
            for (std::size_t j = 0; j < n; ++j) by += (j != i && dominates(vals[j], vals[i], policy)) ? 1 : 0;
            const JValue& c = cands->arr[i];
            if (c["dominated_by"].i() != by)
                bad.push_back(policy + ": " + c["id"].s() + " dominated_by " + show(c["dominated_by"]) + " != " + std::to_string(by));
        }
    }
    return finish(bad, std::to_string(n) + " candidates x " + std::to_string(policies->arr.size()) + " policies, " +
                           std::to_string(bad.size()) + " mismatches");
}

// ---------------------------------------------------------------------------------------------------------------
// study statistics (MG-285): Wilcoxon signed-rank with exact enumeration, rank-biserial r, Holm step-down

namespace {

struct HolmCase {
    std::vector<std::optional<double>> ps;
    std::vector<std::string> args;
};

// The former Python oracle's datasets: fixed cases, then 60 signed-rank and 40 Holm cases from Random(20261130).
void studyCases(std::vector<std::vector<long long>>& sr, std::vector<HolmCase>& holm) {
    PyRandom rng(20261130U);
    sr = {{1, 2, 3, 4, 5, 6}, {1, -2, 3, 4, 5, 6}, {1, 1, -1, 2}, {0, 0, 0}, {0, 1, -1, 0, 2, -2, 3}};
    for (int k = 0; k < 60; ++k) {
        const auto n = rng.randint(1, 13);
        std::vector<long long> d;
        for (long long i = 0; i < n; ++i) d.push_back(rng.randint(-3, 4));
        sr.push_back(d);
    }
    holm.clear();
    for (int k = 0; k < 40; ++k) {
        const auto m = rng.randint(1, 12);
        HolmCase c;
        for (long long i = 0; i < m; ++i) {
            if (rng.random() < 0.2) {
                c.ps.push_back(std::nullopt);
                c.args.push_back("na");
            } else {
                const double p = pyRound(std::pow(rng.random(), 3.0), 6);
                c.ps.push_back(p);
                c.args.push_back(pyRepr(p));
            }
        }
        holm.push_back(c);
    }
}

struct SignedRank {
    long long n = 0;
    long long zeros = 0;
    double wPlus = 0.0;
    double wMinus = 0.0;
    double p = 1.0;
    double r = 0.0;
};

// Mid-ranks doubled (integers): the k-th smallest of a tie block i..j gets i + j + 2.
std::vector<long long> midranks2(const std::vector<long long>& values) {
    std::vector<std::size_t> order(values.size());
    std::iota(order.begin(), order.end(), 0);
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return values[a] < values[b]; });
    std::vector<long long> ranks(values.size(), 0);
    std::size_t i = 0;
    while (i < order.size()) {
        std::size_t j = i;
        while (j + 1 < order.size() && values[order[j + 1]] == values[order[i]]) ++j;
        for (std::size_t k = i; k <= j; ++k) ranks[order[k]] = static_cast<long long>(i + 1 + j + 1);
        i = j + 1;
    }
    return ranks;
}

SignedRank signedRank(const std::vector<long long>& diffs) {
    std::vector<long long> nz;
    for (long long d : diffs) {
        if (d != 0) nz.push_back(d);
    }
    SignedRank out;
    out.n = static_cast<long long>(nz.size());
    out.zeros = static_cast<long long>(diffs.size() - nz.size());
    if (nz.empty()) return out;
    std::vector<long long> absd;
    for (long long d : nz) absd.push_back(d < 0 ? -d : d);
    const std::vector<long long> r2 = midranks2(absd);
    long long wp2 = 0;
    long long wm2 = 0;
    for (std::size_t k = 0; k < nz.size(); ++k) (nz[k] > 0 ? wp2 : wm2) += r2[k];
    long long le = 0;
    long long ge = 0;
    const unsigned long long total = 1ULL << nz.size();
    for (unsigned long long mask = 0; mask < total; ++mask) {
        long long w2 = 0;
        for (std::size_t k = 0; k < nz.size(); ++k) {
            if (mask & (1ULL << k)) w2 += r2[k];
        }
        le += w2 <= wp2 ? 1 : 0;
        ge += w2 >= wp2 ? 1 : 0;
    }
    const long long mn = std::min(le, ge);
    out.p = std::min(1.0, 2.0 * static_cast<double>(mn) / static_cast<double>(total));
    out.wPlus = static_cast<double>(wp2) / 2.0;
    out.wMinus = static_cast<double>(wm2) / 2.0;
    out.r = static_cast<double>(wp2 - wm2) / static_cast<double>(wp2 + wm2);
    return out;
}

void holmAdjust(const std::vector<std::optional<double>>& ps, double alpha, std::vector<double>& adjusted, std::vector<bool>& rejected) {
    const std::size_t m = ps.size();
    std::vector<double> vals(m);
    for (std::size_t i = 0; i < m; ++i) vals[i] = ps[i] ? *ps[i] : 1.0;
    std::vector<std::size_t> order(m);
    std::iota(order.begin(), order.end(), 0);
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
        return vals[a] < vals[b] || (vals[a] == vals[b] && a < b);
    });
    adjusted.assign(m, 1.0);
    rejected.assign(m, false);
    double running = 0.0;
    bool stop = false;
    for (std::size_t step = 0; step < m; ++step) {
        const std::size_t i = order[step];
        running = std::max(running, std::min(1.0, static_cast<double>(m - step) * vals[i]));
        adjusted[i] = running;
        if (!stop && ps[i] && vals[i] <= alpha / static_cast<double>(m - step)) rejected[i] = true;
        else stop = true;
    }
}

}  // namespace

std::vector<Step> planStudy(const Options&) {
    std::vector<std::vector<long long>> sr;
    std::vector<HolmCase> holm;
    studyCases(sr, holm);
    std::vector<Step> steps;
    for (std::size_t i = 0; i < sr.size(); ++i) {
        Step s{"case" + std::to_string(i) + ".json", {"signed-rank"}};
        for (long long d : sr[i]) s.args.push_back(std::to_string(d));
        steps.push_back(s);
    }
    for (std::size_t i = 0; i < holm.size(); ++i) {
        Step s{"case" + std::to_string(sr.size() + i) + ".json", {"holm", "0.05"}};
        for (const std::string& a : holm[i].args) s.args.push_back(a);
        steps.push_back(s);
    }
    return steps;
}

int checkStudy(const Options& o) {
    std::vector<std::vector<long long>> sr;
    std::vector<HolmCase> holm;
    studyCases(sr, holm);
    long long cases = 0;
    long long mismatches = 0;
    for (std::size_t i = 0; i < sr.size(); ++i, ++cases) {
        const std::string label = std::to_string(cases);
        JValue got = readOutput(o.work, "case" + label + ".json");
        applyPerturbs(o, label, got);
        const SignedRank e = signedRank(sr[i]);
        const bool ok = got["n"].i() == e.n && got["zeros"].i() == e.zeros && got["w_plus"].d() == e.wPlus &&
                        got["w_minus"].d() == e.wMinus && std::fabs(got["p"].d() - e.p) < 1e-9 && std::fabs(got["r"].d() - e.r) < 1e-9;
        if (!ok) {
            ++mismatches;
            std::cout << "MISMATCH signed-rank case " << label << " [" << joinInts(sr[i], ", ") << "]: tool " << show(got)
                      << " oracle {'n': " << e.n << ", 'zeros': " << e.zeros << ", 'w_plus': " << pyRepr(e.wPlus)
                      << ", 'w_minus': " << pyRepr(e.wMinus) << ", 'p': " << pyRepr(e.p) << ", 'r': " << pyRepr(e.r) << "}\n";
        }
    }
    for (std::size_t i = 0; i < holm.size(); ++i, ++cases) {
        const std::string label = std::to_string(cases);
        JValue got = readOutput(o.work, "case" + label + ".json");
        if (got.kind != JValue::Kind::Array) throw InputError("case" + label + ".json is not an array");
        for (std::size_t k = 0; k < got.arr.size(); ++k) applyPerturbs(o, label + "." + std::to_string(k), got.arr[k]);
        std::vector<double> adj;
        std::vector<bool> rej;
        holmAdjust(holm[i].ps, 0.05, adj, rej);
        bool ok = got.arr.size() == holm[i].ps.size();
        for (std::size_t k = 0; ok && k < got.arr.size(); ++k) {
            ok = std::fabs(got.arr[k]["adjusted"].d() - adj[k]) < 1e-12 && got.arr[k]["rejected"].truthy() == rej[k];
        }
        if (!ok) {
            ++mismatches;
            std::string exp;
            for (std::size_t k = 0; k < adj.size(); ++k) exp += (k ? ", (" : "(") + pyRepr(adj[k]) + ", " + (rej[k] ? "True" : "False") + ")";
            std::string args;
            for (std::size_t k = 0; k < holm[i].args.size(); ++k) args += (k ? ", " : "") + holm[i].args[k];
            std::cout << "MISMATCH holm case " << label << " [" << args << "]: tool " << show(got) << " oracle [" << exp << "]\n";
        }
    }
    std::cout << cases << " cases, " << mismatches << " mismatches" << std::endl;
    return mismatches ? 1 : 0;
}

// ---------------------------------------------------------------------------------------------------------------
// validity statistics (MG-287): Spearman rho, Kendall tau-b, Krippendorff alpha (interval, ordinal)

namespace {

using Matrix = std::vector<std::vector<std::optional<long long>>>;

void validityCases(std::vector<std::pair<std::vector<long long>, std::vector<long long>>>& corr, std::vector<Matrix>& mats) {
    PyRandom rng(20261130U);
    corr = {{{1, 2, 3, 4, 5}, {2, 1, 4, 3, 5}}, {{1, 2, 2, 3}, {1, 2, 3, 4}}, {{1, 1, 1}, {1, 2, 3}}, {{1, 2}, {2, 1}}};
    for (int k = 0; k < 40; ++k) {
        const auto n = rng.randint(3, 25);
        std::vector<long long> x;
        std::vector<long long> y;
        for (long long i = 0; i < n; ++i) x.push_back(rng.randint(0, 6));
        for (long long i = 0; i < n; ++i) y.push_back(rng.randint(1, 7));
        corr.emplace_back(x, y);
    }
    mats = {{{1, 2, 3, 4}, {1, 2, 3, 4}}, {{1, 7, 1, 7}, {7, 1, 7, 1}}, {{1, std::nullopt, 3}, {2, 5, std::nullopt}, {1, 4, 3}}};
    for (int k = 0; k < 30; ++k) {
        const auto r = rng.randint(2, 5);
        const auto u = rng.randint(2, 15);
        Matrix m;
        for (long long a = 0; a < r; ++a) {
            std::vector<std::optional<long long>> row;
            for (long long b = 0; b < u; ++b) {
                if (rng.random() < 0.15) row.push_back(std::nullopt);
                else row.push_back(rng.randint(1, 7));
            }
            m.push_back(row);
        }
        mats.push_back(m);
    }
}

std::vector<double> midranks(const std::vector<long long>& v) {
    const std::vector<long long> r2 = midranks2(v);
    std::vector<double> r;
    for (long long x : r2) r.push_back(static_cast<double>(x) / 2.0);
    return r;
}

std::optional<double> pearson(const std::vector<double>& a, const std::vector<double>& b) {
    const double n = static_cast<double>(a.size());
    double sa = 0.0;
    double sb = 0.0;
    for (double x : a) sa += x;
    for (double y : b) sb += y;
    const double ma = sa / n;
    const double mb = sb / n;
    double sab = 0.0;
    double saa = 0.0;
    double sbb = 0.0;
    for (std::size_t i = 0; i < a.size(); ++i) sab += (a[i] - ma) * (b[i] - mb);
    for (double x : a) saa += (x - ma) * (x - ma);
    for (double y : b) sbb += (y - mb) * (y - mb);
    if (saa == 0.0 || sbb == 0.0) return std::nullopt;
    return sab / std::sqrt(saa * sbb);
}

std::optional<double> spearman(const std::vector<long long>& x, const std::vector<long long>& y) {
    if (x.size() < 3 || x.size() != y.size()) return std::nullopt;
    return pearson(midranks(x), midranks(y));
}

std::optional<double> kendallTauB(const std::vector<long long>& x, const std::vector<long long>& y) {
    const std::size_t n = x.size();
    if (n < 3 || n != y.size()) return std::nullopt;
    long long c = 0;
    long long d = 0;
    long long tx = 0;
    long long ty = 0;
    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = i + 1; j < n; ++j) {
            const long long dx = x[i] - x[j];
            const long long dy = y[i] - y[j];
            if (dx == 0 && dy == 0) continue;
            if (dx == 0) ++tx;
            else if (dy == 0) ++ty;
            else if ((dx > 0) == (dy > 0)) ++c;
            else ++d;
        }
    }
    const double denom = std::sqrt(static_cast<double>((c + d + tx) * (c + d + ty)));
    if (denom == 0.0) return std::nullopt;
    return static_cast<double>(c - d) / denom;
}

std::optional<double> alpha(const Matrix& matrix, const std::string& level) {
    std::vector<std::vector<long long>> units;
    for (std::size_t u = 0; u < matrix[0].size(); ++u) {
        std::vector<long long> vals;
        for (const auto& row : matrix) {
            if (row[u]) vals.push_back(*row[u]);
        }
        if (vals.size() >= 2) units.push_back(vals);
    }
    if (units.size() < 2) return std::nullopt;
    std::vector<long long> allv;
    for (const auto& vals : units) allv.insert(allv.end(), vals.begin(), vals.end());
    const double n = static_cast<double>(allv.size());
    std::map<long long, long long> freq;
    for (long long v : allv) ++freq[v];
    auto delta2 = [&](long long a, long long b) -> double {
        if (level == "interval") return static_cast<double>((a - b) * (a - b));
        const long long lo = std::min(a, b);
        const long long hi = std::max(a, b);
        long long s = 0;
        for (const auto& [g, f] : freq) {
            if (lo <= g && g <= hi) s += f;
        }
        const double sd = static_cast<double>(s) - static_cast<double>(freq[a] + freq[b]) / 2.0;
        return sd * sd;
    };
    double dobs = 0.0;
    for (const auto& vals : units) {
        const std::size_t m = vals.size();
        for (std::size_t i = 0; i < m; ++i) {
            for (std::size_t j = 0; j < m; ++j) {
                if (i != j) dobs += delta2(vals[i], vals[j]) / static_cast<double>(m - 1);
            }
        }
    }
    double dexp = 0.0;
    for (long long a : allv) {
        for (long long b : allv) dexp += delta2(a, b);
    }
    if (dexp == 0.0) return std::nullopt;
    return 1.0 - (n - 1.0) * dobs / dexp;
}

std::string matrixArg(const Matrix& m) {
    std::string s;
    for (std::size_t r = 0; r < m.size(); ++r) {
        if (r) s += ";";
        for (std::size_t u = 0; u < m[r].size(); ++u) {
            if (u) s += ",";
            s += m[r][u] ? std::to_string(*m[r][u]) : "na";
        }
    }
    return s;
}

}  // namespace

std::vector<Step> planValidity(const Options&) {
    std::vector<std::pair<std::vector<long long>, std::vector<long long>>> corr;
    std::vector<Matrix> mats;
    validityCases(corr, mats);
    std::vector<Step> steps;
    std::size_t k = 0;
    for (const auto& [x, y] : corr) steps.push_back({"case" + std::to_string(k++) + ".json", {"stats", "corr", joinInts(x, ","), joinInts(y, ",")}});
    for (const Matrix& m : mats) {
        for (const char* level : {"interval", "ordinal"}) steps.push_back({"case" + std::to_string(k++) + ".json", {"stats", "alpha", level, matrixArg(m)}});
    }
    return steps;
}

int checkValidity(const Options& o) {
    std::vector<std::pair<std::vector<long long>, std::vector<long long>>> corr;
    std::vector<Matrix> mats;
    validityCases(corr, mats);
    long long cases = 0;
    long long mismatches = 0;
    for (const auto& [x, y] : corr) {
        const std::string label = std::to_string(cases++);
        JValue got = readOutput(o.work, "case" + label + ".json");
        applyPerturbs(o, label, got);
        const auto rho = spearman(x, y);
        const auto tau = kendallTauB(x, y);
        if (!(closeLt(optNum(got["rho"]), rho, 1e-9) && closeLt(optNum(got["tau_b"]), tau, 1e-9))) {
            ++mismatches;
            std::cout << "MISMATCH corr case " << label << " [" << joinInts(x, ", ") << "] [" << joinInts(y, ", ") << "]: tool " << show(got)
                      << " oracle " << pyReprOpt(rho) << " " << pyReprOpt(tau) << "\n";
        }
    }
    for (const Matrix& m : mats) {
        for (const char* level : {"interval", "ordinal"}) {
            const std::string label = std::to_string(cases++);
            JValue got = readOutput(o.work, "case" + label + ".json");
            applyPerturbs(o, label, got);
            const auto exp = alpha(m, level);
            if (!closeLt(optNum(got["alpha"]), exp, 1e-9)) {
                ++mismatches;
                std::cout << "MISMATCH alpha " << level << " case " << label << " " << matrixArg(m) << ": tool " << show(got["alpha"])
                          << " oracle " << pyReprOpt(exp) << "\n";
            }
        }
    }
    std::cout << cases << " cases, " << mismatches << " mismatches" << std::endl;
    return mismatches ? 1 : 0;
}

}  // namespace oracle
