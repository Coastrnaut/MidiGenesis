// MG-666 (R6-002) statistics parity program: links mg_core only (Qt-free, every preset).
//   r6_stats_parity write <parity_vectors.json> <out.json>
//       writes the include/midigenesis/analysis/paired_stats.h results for the shared vectors (Wilcoxon fields,
//       rank-biserial r, quantile7, seeded bootstrap of r, Holm) as canonical JSON; governance.r6_stats_parity
//       compares the Python module scripts/experiments/stats.py with them.
//   r6_stats_parity reference <published_examples.json>
//       checks paired_stats.h against published worked examples; prints "r6_stats_parity_reference: OK"
//       (core.r6_stats_parity_reference).
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/analysis/paired_stats.h"
#include "midigenesis/core/json.h"

namespace {

bool readText(const char* path, std::string& out) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    std::ostringstream ss;
    ss << in.rdbuf();
    out = ss.str();
    return true;
}

std::vector<double> numbers(const mg::Json& a) {
    std::vector<double> v;
    for (const auto& x : a.asArray()) v.push_back(x.asDouble());
    return v;
}

mg::Json signedRankJson(const mg::stats::SignedRank& s) {
    mg::Json j = mg::Json::object();
    j["pairs"] = s.pairs;
    j["zeros"] = s.zeros;
    j["n"] = s.n;
    j["w_plus"] = s.wPlus;
    j["w_minus"] = s.wMinus;
    j["p_two_sided"] = s.pTwoSided;
    j["exact"] = s.exact;
    j["ties"] = s.ties;
    j["min_attainable_p"] = s.minAttainableP;
    return j;
}

int writeMode(const char* vectorsPath, const char* outPath) {
    std::string text;
    if (!readText(vectorsPath, text)) { std::fprintf(stderr, "cannot read %s\n", vectorsPath); return 3; }
    auto parsed = mg::Json::parse(text);
    if (!parsed) { std::fprintf(stderr, "parse error in %s\n", vectorsPath); return 4; }
    const mg::Json& doc = parsed.value();
    const int resamples = static_cast<int>(doc["bootstrap"]["resamples"].asInt());
    const auto seed = static_cast<std::uint64_t>(doc["bootstrap"]["seed"].asInt());
    const double level = doc["bootstrap"]["level"].asDouble();
    const auto qp = numbers(doc["quantile_p"]);

    mg::Json out = mg::Json::object();
    out["schema"] = "midigenesis.r6.parity_results.v1";
    mg::Json vectors = mg::Json::array();
    for (const auto& v : doc["vectors"].asArray()) {
        const auto d = numbers(v["diffs"]);
        const auto s = mg::stats::wilcoxonSignedRank(d);
        mg::Json r = mg::Json::object();
        r["id"] = v["id"].asString();
        r["wilcoxon"] = signedRankJson(s);
        r["rank_biserial"] = mg::stats::rankBiserial(s);
        mg::Json q = mg::Json::array();
        for (double p : qp) q.push(d.empty() ? mg::Json() : mg::Json(mg::stats::quantile7(d, p)));
        r["quantile7"] = q;
        r["mean"] = d.empty() ? mg::Json() : mg::Json(mg::stats::mean(d));
        const auto b = mg::stats::bootstrapRankBiserial(d, resamples, seed, level);
        mg::Json bj = mg::Json::object();
        bj["estimate"] = b.estimate;
        bj["low"] = b.low;
        bj["high"] = b.high;
        bj["resamples"] = b.resamples;
        bj["degenerate"] = b.degenerate;
        r["bootstrap_rank_biserial"] = bj;
        vectors.push(r);
    }
    out["vectors"] = vectors;
    mg::Json families = mg::Json::array();
    for (const auto& f : doc["holm_families"].asArray()) {
        std::vector<mg::stats::FamilyCell> cells;
        for (const auto& c : f["cells"].asArray()) {
            mg::stats::FamilyCell cell;
            cell.id = c.asArray().at(0).asString();
            if (!c.asArray().at(1).isNull()) cell.p = c.asArray().at(1).asDouble();
            cells.push_back(cell);
        }
        mg::Json fj = mg::Json::object();
        fj["id"] = f["id"].asString();
        mg::Json rows = mg::Json::array();
        for (const auto& h : mg::stats::holm(cells, f["alpha"].asDouble())) {
            mg::Json row = mg::Json::object();
            row["id"] = h.id;
            row["p"] = h.p;
            row["run"] = h.run;
            row["adjusted_p"] = h.adjustedP;
            row["rejected"] = h.rejected;
            rows.push(row);
        }
        fj["cells"] = rows;
        families.push(fj);
    }
    out["holm_families"] = families;
    std::ofstream o(outPath, std::ios::binary);
    if (!o) { std::fprintf(stderr, "cannot write %s\n", outPath); return 3; }
    o << out.dump(2) << "\n";
    std::printf("r6_stats_parity write: %zu vectors, %zu families\n", doc["vectors"].size(), doc["holm_families"].size());
    return 0;
}

int failures = 0;
void expect(bool ok, const std::string& what) {
    if (!ok) {
        ++failures;
        std::fprintf(stderr, "MISMATCH %s\n", what.c_str());
    }
}
bool near(double a, double b, double tol) { return std::abs(a - b) <= tol; }

// Exact one-sided lower-tail probability P(W+ <= t) for n distinct ranks, from the two-sided p of paired_stats.h:
// for an all-negative-ish construction we instead build differences whose W+ equals t and read the lower tail.
double lowerTail(int n, int t) {
    // Differences 1..n with the signs chosen greedily so that W+ = t (largest ranks first); the two-sided p is
    // 2 min(P(W+ <= t), P(W+ >= t)); for t below the mean the lower tail is the minimum.
    std::vector<double> d;
    int remaining = t;
    for (int r = n; r >= 1; --r) {
        if (r <= remaining) { d.push_back(static_cast<double>(r)); remaining -= r; }
        else d.push_back(-static_cast<double>(r));
    }
    const auto s = mg::stats::wilcoxonSignedRank(d);
    return s.pTwoSided / 2.0;
}

int referenceMode(const char* path) {
    std::string text;
    if (!readText(path, text)) { std::fprintf(stderr, "cannot read %s\n", path); return 3; }
    auto parsed = mg::Json::parse(text);
    if (!parsed) { std::fprintf(stderr, "parse error in %s\n", path); return 4; }
    const mg::Json& doc = parsed.value();
    int checked = 0;

    for (const auto& w : doc["wilcoxon"].asArray()) {
        const auto x = numbers(w["x"]);
        const auto y = numbers(w["y"]);
        std::vector<double> d;
        for (std::size_t i = 0; i < x.size(); ++i) d.push_back(x[i] - y[i]);
        const auto s = mg::stats::wilcoxonSignedRank(d);
        const double tol = w["tolerance"].asDouble();
        // one-sided "greater" p is the upper tail; the two-sided p is twice the smaller tail
        const double pGreater = s.wPlus >= s.n * (s.n + 1) / 4.0 ? s.pTwoSided / 2.0 : 1.0 - s.pTwoSided / 2.0;
        expect(near(s.wPlus, w["w_plus"].asDouble(), 1e-9), w["id"].asString() + " V");
        expect(near(pGreater, w["p_greater"].asDouble(), tol), w["id"].asString() + " p_greater");
        checked += 2;
    }
    const auto& cv = doc["wilcoxon_critical_values"];
    const int n = static_cast<int>(cv["n"].asInt());
    for (const auto& row : cv["one_sided"].asArray()) {
        const double alpha = row.asArray().at(0).asDouble();
        const int t = static_cast<int>(row.asArray().at(1).asInt());
        expect(lowerTail(n, t) <= alpha + 1e-15, "critical value " + std::to_string(t) + " tail <= alpha");
        expect(lowerTail(n, t + 1) > alpha, "critical value " + std::to_string(t) + " is the largest");
        checked += 2;
    }
    const auto& h = doc["holm"];
    std::vector<mg::stats::FamilyCell> cells;
    const auto ps = numbers(h["p"]);
    for (std::size_t i = 0; i < ps.size(); ++i) cells.push_back({"H" + std::to_string(i + 1), ps[i]});
    const auto res = mg::stats::holm(cells, h["alpha"].asDouble());
    for (std::size_t i = 0; i < res.size(); ++i) {
        expect(res[i].rejected == h["rejected"].asArray().at(i).asBool(), "holm rejected " + res[i].id);
        ++checked;
    }
    const auto& q = doc["quantile7"];
    const auto values = numbers(q["values"]);
    const auto qp = numbers(q["p"]);
    const auto qe = numbers(q["expected"]);
    for (std::size_t i = 0; i < qp.size(); ++i) {
        expect(near(mg::stats::quantile7(values, qp[i]), qe[i], q["tolerance"].asDouble()), "quantile7 p=" + std::to_string(qp[i]));
        ++checked;
    }
    if (failures) {
        std::fprintf(stderr, "r6_stats_parity_reference: %d of %d checks failed\n", failures, checked);
        return 1;
    }
    std::printf("r6_stats_parity_reference: OK (%d published values)\n", checked);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_stats_parity, int argc, char** argv) {
    if (argc == 4 && std::string(argv[1]) == "write") return writeMode(argv[2], argv[3]);
    if (argc == 3 && std::string(argv[1]) == "reference") return referenceMode(argv[2]);
    std::fprintf(stderr, "usage: r6_stats_parity write <vectors.json> <out.json> | reference <published.json>\n");
    return 2;
}
