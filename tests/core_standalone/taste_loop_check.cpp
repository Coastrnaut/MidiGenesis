// MG-2601: takes bound to order positions and a learned taste model (extends MG-632). Synthetic-test ratings only: the
// sheets are sampled by syntheticSheetCsv from a planted true taste (strength = 0.9 f1 - 0.7 f2); no one listened, no
// provider, no files written. Oracles, independent of the product code: each bound take carries its declared position,
// run and cell and its MG-632 values unchanged; predictions for new candidates follow the planted order (Spearman >= 0.8)
// and cover the centred planted strength for at least 70% of them; every interval has positive width and contains its
// value. Planted behaviours that must fail: bindings by list order, a reused position accepted, a model that ignores
// the features, a sign-flipped model, zero-width intervals.
// Contract: specs/2601-mg-2601-extends-mg-632-owner-preference-loop/contracts/taste-loop.md.
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/analysis/taste_loop.h"

using namespace mg;
using namespace mg::pref;

namespace {
int g_fail = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    std::printf("FAIL %s\n", what.c_str());
    ++g_fail;
}

double trueTaste(double f1, double f2) { return 0.9 * f1 - 0.7 * f2; }
FeatureRow takeRow(int i) { return {"take" + std::to_string(i), {{"f1", (i % 4) * 1.0 + 0.3 * (i / 4)}, {"f2", ((i * 7) % 5) * 0.5}}}; }
FeatureRow candRow(int j) { return {"cand" + std::to_string(j), {{"f1", 0.2 + 0.37 * j}, {"f2", ((j * 3) % 5) * 0.45}}}; }

// Average ranks (ties share their mean rank), then Pearson on the ranks; NaN when either side has no spread.
std::vector<double> ranks(const std::vector<double>& v) {
    std::vector<double> r(v.size());
    for (std::size_t i = 0; i < v.size(); ++i) {
        double below = 0, same = 0;
        for (double x : v) {
            below += x < v[i];
            same += x == v[i];
        }
        r[i] = below + (same - 1.0) / 2.0;
    }
    return r;
}
double spearmanOf(const std::vector<double>& a, const std::vector<double>& b) {
    const auto ra = ranks(a), rb = ranks(b);
    const double n = static_cast<double>(a.size());
    double ma = 0, mb = 0;
    for (std::size_t i = 0; i < ra.size(); ++i) {
        ma += ra[i] / n;
        mb += rb[i] / n;
    }
    double sab = 0, saa = 0, sbb = 0;
    for (std::size_t i = 0; i < ra.size(); ++i) {
        sab += (ra[i] - ma) * (rb[i] - mb);
        saa += (ra[i] - ma) * (ra[i] - ma);
        sbb += (rb[i] - mb) * (rb[i] - mb);
    }
    return saa > 0 && sbb > 0 ? sab / std::sqrt(saa * sbb) : std::nan("");
}

// Oracle: every take carries its declared position, run and cell, and the MG-632 values unchanged.
std::string judgeBound(const BoundRanking& b, const LoopResult& r, const std::map<std::string, OrderPosition>& declared) {
    if (b.entries.size() != r.ranking.size()) return "entry count";
    for (std::size_t i = 0; i < b.entries.size(); ++i) {
        const auto& e = b.entries[i];
        const auto& w = r.ranking[i];
        if (e.weight.id != w.id || e.weight.strength != w.strength || e.weight.standardError != w.standardError ||
            e.weight.weight != w.weight)
            return w.id + ": MG-632 values changed";
        const auto& d = declared.at(w.id);
        if (e.orderPosition != d.position || e.run != d.run || e.cell != d.cell)
            return w.id + " carries position " + std::to_string(e.orderPosition) + ", declared " + std::to_string(d.position);
    }
    return "";
}

// Oracle: intervals have positive width and contain their value.
std::string judgeIntervals(const TastePredictions& p) {
    for (const auto& x : p.predictions)
        if (!(x.low <= x.strength && x.strength <= x.high && x.low < x.high)) return x.id + ": interval [" + std::to_string(x.low) + ", " + std::to_string(x.high) + "]";
    return "";
}

// Oracle: predictions follow the planted taste.
std::string judgeTaste(const TastePredictions& p, double centre, double* rhoOut = nullptr, double* coverOut = nullptr) {
    std::map<std::string, FeatureRow> rows;
    for (int j = 0; j < 10; ++j) rows[candRow(j).id] = candRow(j);
    std::vector<double> pred, planted;
    std::size_t covered = 0;
    for (const auto& x : p.predictions) {
        const auto& r = rows.at(x.id);
        const double t = trueTaste(r.values.at("f1"), r.values.at("f2")) - centre;
        pred.push_back(x.strength);
        planted.push_back(t);
        covered += x.low <= t && t <= x.high;
    }
    for (std::size_t i = 1; i < p.predictions.size(); ++i)
        if (p.predictions[i - 1].strength < p.predictions[i].strength) return "not sorted by predicted strength";
    const double rho = spearmanOf(pred, planted);
    const double cover = static_cast<double>(covered) / static_cast<double>(pred.size());
    if (rhoOut) *rhoOut = rho;
    if (coverOut) *coverOut = cover;
    if (!(rho >= 0.8)) return "Spearman " + std::to_string(rho) + " with the planted taste";
    if (cover < 0.7) return "coverage " + std::to_string(cover);
    return "";
}

// A lenient binder (planted): takes positions without checking reuse.
Result<BoundRanking> lenientBind(const LoopPackage& pkg, const LoopResult& r, const std::vector<OrderPosition>& order,
                                 const std::vector<TakeBinding>& bindings) {
    std::map<int, OrderPosition> byPos;
    for (const auto& o : order) byPos[o.position] = o;
    std::map<std::string, int> tp;
    for (const auto& b : bindings) tp[b.take] = b.position;
    BoundRanking out;
    out.packageId = pkg.id;
    for (const auto& w : r.ranking) {
        BoundEntry e;
        e.weight = w;
        e.orderPosition = tp[w.id];
        e.run = byPos[tp[w.id]].run;
        e.cell = byPos[tp[w.id]].cell;
        out.entries.push_back(e);
    }
    return out;
}
}  // namespace

MG_TEST_MAIN(taste_loop_check) {
    // Package of 16 takes, all 120 pairs, one synthetic-test sheet from the planted taste.
    LoopDesign d;
    for (int i = 0; i < 16; ++i) d.variants.push_back({"take" + std::to_string(i), "take" + std::to_string(i) + ".mid"});
    d.repeats = 0;
    d.seed = 2601;
    auto pkgR = planListeningPackage(d);
    if (!pkgR.ok()) {
        std::printf("FAIL package: %s\n", pkgR.error().message.c_str());
        return 1;
    }
    const LoopPackage pkg = std::move(pkgR).take();
    std::map<std::string, double> planted;
    for (int i = 0; i < 16; ++i) {
        const auto r = takeRow(i);
        planted[r.id] = trueTaste(r.values.at("f1"), r.values.at("f2"));
    }
    auto sheet = parseListeningSheet(pkg, syntheticSheetCsv(pkg, planted, 17));
    check(sheet.ok(), "synthetic sheet parses");
    auto rankedR = rankListeningSheet(pkg, sheet.value());
    check(rankedR.ok(), "ranking");
    const LoopResult ranked = std::move(rankedR).take();
    check(ranked.synthetic && !ranked.ownerListening && ranked.fit.sufficiency == "sufficient", "ranking is synthetic and sufficient");
    const std::string mg632Before = loopResultJson(ranked).dump();

    // Order file: positions 101..120, listed in order; take i bound to position 120 - i, bindings listed in reverse.
    Json order = Json::object();
    order["schema"] = Json(kFactoryOrderSchema);
    Json positions = Json::array();
    for (int k = 0; k < 20; ++k) {
        Json p = Json::object();
        p["position"] = Json(101 + k);
        p["run"] = Json(k % 2 ? std::string("run-b") : std::string("run-a"));
        p["cell"] = Json(k / 2);
        positions.push(std::move(p));
    }
    order["positions"] = positions;
    auto orderR = parseOrderPositions(order);
    check(orderR.ok() && orderR.value().size() == 20, "order parses");
    const auto ord = orderR.value();
    Json bj = Json::array();
    for (int i = 15; i >= 0; --i) {
        Json b = Json::object();
        b["take"] = Json("take" + std::to_string(i));
        b["position"] = Json(120 - i);
        bj.push(std::move(b));
    }
    const auto binds = takeBindingsFromJson(bj).value();
    std::map<std::string, OrderPosition> declared;
    for (const auto& b : binds)
        for (const auto& o : ord)
            if (o.position == b.position) declared[b.take] = o;

    // US1: bound ranking.
    auto boundR = bindRanking(pkg, ranked, ord, binds);
    check(boundR.ok(), "bind");
    const BoundRanking bound = boundR.value();
    const std::string boundWhy = judgeBound(bound, ranked, declared);
    check(boundWhy.empty(), "bound ranking: " + boundWhy);
    check(bound.unboundPositions == std::vector<int>({101, 102, 103, 104}), "unbound positions listed");
    const Json bjson = boundRankingJson(bound);
    check(bjson["schema"].asString() == kBoundRankSchema && bjson["entries"].size() == 16, "bound JSON");
    check(loopResultJson(ranked).dump() == mg632Before, "MG-632 JSON unchanged");
    for (const auto& e : bound.entries)
        check(e.low && e.high && *e.low < *e.weight.strength && *e.weight.strength < *e.high, "bound interval for " + e.weight.id);

    // US1 refusals.
    auto refuse = [&](std::vector<TakeBinding> b, const char* code, const char* what) {
        auto r = bindRanking(pkg, ranked, ord, b);
        check(!r.ok() && r.error().code == code, std::string("refused: ") + what);
    };
    {
        auto b = binds;
        b[0].position = 999;
        refuse(b, "pref.bind.position", "position not in the order");
        b = binds;
        b[1].position = b[0].position;
        refuse(b, "pref.bind.position", "reused position");
        b = binds;
        b[0].take = "nope";
        refuse(b, "pref.bind.take", "unknown take");
        b = binds;
        b.push_back({binds[0].take, 101});
        refuse(b, "pref.bind.take", "take bound twice");
        b = binds;
        b.pop_back();
        refuse(b, "pref.bind.take", "take without a binding");
        Json bad = order;
        bad["schema"] = Json(std::string("mg.factory.order/0"));
        check(parseOrderPositions(bad).error().code == "pref.bind.order", "wrong order schema");
        Json dup = order;
        dup["positions"].mutArray().push_back(positions.asArray()[0]);
        check(parseOrderPositions(dup).error().code == "pref.bind.order", "duplicate order position");
        Json missing = Json::object();
        missing["schema"] = Json(kFactoryOrderSchema);
        Json one = Json::array();
        Json p = Json::object();
        p["position"] = Json(1);
        p["cell"] = Json(0);
        one.push(std::move(p));
        missing["positions"] = std::move(one);
        check(parseOrderPositions(missing).error().code == "pref.bind.order", "order position without a run");
    }

    // US2: taste model and predictions.
    std::vector<FeatureRow> rows, cands;
    for (int i = 0; i < 16; ++i) rows.push_back(takeRow(i));
    for (int j = 0; j < 10; ++j) cands.push_back(candRow(j));
    auto modelR = learnTaste(ranked, rows);
    check(modelR.ok(), "learn: " + (modelR.ok() ? std::string() : modelR.error().message));
    if (!modelR.ok()) return 1;
    const TasteModel model = modelR.value();
    check(model.features == std::vector<std::string>({"f1", "f2"}) && model.takesUsed == 16, "model features and takes");
    auto predR = predictTaste(model, cands);
    check(predR.ok(), "predict");
    const TastePredictions preds = predR.value();
    double centre = 0.0;
    for (const auto& [id, s] : planted) centre += s;
    centre /= static_cast<double>(planted.size());
    double rho = 0, cover = 0;
    const std::string tasteWhy = judgeTaste(preds, centre, &rho, &cover);
    check(tasteWhy.empty(), "taste: " + tasteWhy);
    const std::string ivWhy = judgeIntervals(preds);
    check(ivWhy.empty(), "intervals: " + ivWhy);
    check(preds.label == "predicted from synthetic-test ratings, not listening", "label");
    const Json pj = tastePredictionsJson(preds);
    check(pj["schema"].asString() == kTastePredictionsSchema && !pj["owner_listening"].asBool() && pj["predictions"].size() == 10, "predictions JSON");
    check(tastePredictionsText(preds).find("not listening") != std::string::npos, "text label");
    std::printf("taste: weights %.3f %.3f, Spearman %.3f, coverage %.2f\n", model.weights[0], model.weights[1], rho, cover);

    // US2 refusals.
    {
        auto r2 = rows;
        r2.pop_back();
        check(learnTaste(ranked, r2).error().code == "pref.taste.features", "take without a feature row");
        auto c2 = cands;
        c2[0].values.erase("f2");
        check(predictTaste(model, c2).error().code == "pref.taste.features", "candidate missing a feature");
        c2 = cands;
        c2[0].values["f3"] = 1.0;
        check(predictTaste(model, c2).error().code == "pref.taste.features", "extra feature");
        c2 = cands;
        c2[0].values["f1"] = std::nan("");
        check(predictTaste(model, c2).error().code == "pref.taste.features", "non-finite value");
        r2 = rows;
        for (auto& r : r2) r.values["f3"] = 2.0;
        check(learnTaste(ranked, r2).error().code == "pref.taste.features", "zero-spread feature");
        r2 = rows;
        for (std::size_t i = 0; i < r2.size(); ++i)
            for (int k = 3; k < 17; ++k) r2[i].values["g" + std::to_string(k)] = static_cast<double>((i * static_cast<std::size_t>(k)) % 7) + 0.1 * k;
        check(learnTaste(ranked, r2).error().code == "pref.taste.insufficient", "too few takes for the features");
        LoopResult thin = ranked;
        thin.fit.sufficiency = "insufficient";
        check(learnTaste(thin, rows).error().code == "pref.taste.insufficient", "insufficient fit");
    }

    // US4: planted behaviours.
    int caught = 0;
    auto planted_ = [&](const char* name, const std::string& why) {
        check(!why.empty(), std::string("planted ") + name + " is rejected");
        if (!why.empty()) {
            ++caught;
            std::printf("caught planted: %s (%s)\n", name, why.c_str());
        }
    };
    {
        BoundRanking byList = bound;  // positions taken by the bindings' list order, not their declared take
        std::map<std::string, std::size_t> pkgIndex;
        for (std::size_t i = 0; i < pkg.variants.size(); ++i) pkgIndex[pkg.variants[i].id] = i;
        for (auto& e : byList.entries) {
            const auto& o = declared.at(binds[pkgIndex.at(e.weight.id)].take);
            e.orderPosition = o.position;
            e.run = o.run;
            e.cell = o.cell;
        }
        planted_("by_list_order", judgeBound(byList, ranked, declared));
    }
    {
        auto b = binds;
        b[1].position = b[0].position;
        auto lenient = lenientBind(pkg, ranked, ord, b);
        planted_("reused_position", lenient.ok() ? std::string("a reused position was accepted") : std::string());
    }
    {
        TasteModel flat = model;
        for (auto& w : flat.weights) w = 0.0;
        planted_("ignores_features", judgeTaste(predictTaste(flat, cands).value(), centre));
    }
    {
        TasteModel flip = model;
        for (auto& w : flip.weights) w = -w;
        planted_("sign_flipped", judgeTaste(predictTaste(flip, cands).value(), centre));
    }
    {
        TastePredictions zero = preds;
        for (auto& x : zero.predictions) x.low = x.high = x.strength;
        planted_("zero_width", judgeIntervals(zero));
    }

    if (g_fail || caught != 5) return 1;
    std::printf("taste_loop_check: OK\n");
    return 0;
}
