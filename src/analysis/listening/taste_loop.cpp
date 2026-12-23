// MG-2601: takes bound to order positions and a learned taste model. See taste_loop.h.
#include "midigenesis/analysis/taste_loop.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>
#include <sstream>
#include <utility>

namespace mg::pref {
namespace {

Json num(double v) { return Json(v); }
Json optNum(const std::optional<double>& v) { return v ? Json(*v) : Json(nullptr); }

bool intField(const Json& o, const char* key, std::int64_t& out) {
    if (!o.contains(key) || !o[key].isInt()) return false;
    out = o[key].asInt();
    return true;
}

// Gauss-Jordan inverse of a small symmetric positive definite matrix.
std::vector<std::vector<double>> invert(std::vector<std::vector<double>> a) {
    const std::size_t n = a.size();
    std::vector<std::vector<double>> inv(n, std::vector<double>(n, 0.0));
    for (std::size_t i = 0; i < n; ++i) inv[i][i] = 1.0;
    for (std::size_t c = 0; c < n; ++c) {
        std::size_t piv = c;
        for (std::size_t r = c + 1; r < n; ++r)
            if (std::fabs(a[r][c]) > std::fabs(a[piv][c])) piv = r;
        std::swap(a[c], a[piv]);
        std::swap(inv[c], inv[piv]);
        const double d = a[c][c];
        for (std::size_t k = 0; k < n; ++k) {
            a[c][k] /= d;
            inv[c][k] /= d;
        }
        for (std::size_t r = 0; r < n; ++r) {
            if (r == c) continue;
            const double f = a[r][c];
            if (f == 0.0) continue;
            for (std::size_t k = 0; k < n; ++k) {
                a[r][k] -= f * a[c][k];
                inv[r][k] -= f * inv[c][k];
            }
        }
    }
    return inv;
}

std::vector<std::string> namesOf(const FeatureRow& r) {
    std::vector<std::string> n;
    for (const auto& [k, v] : r.values) n.push_back(k);
    return n;
}

Status checkRow(const FeatureRow& r, const std::vector<std::string>& names) {
    if (namesOf(r) != names)
        return Status::fail("pref.taste.features", "'" + r.id + "' does not have exactly the model's features");
    for (const auto& [k, v] : r.values)
        if (!std::isfinite(v)) return Status::fail("pref.taste.features", "'" + r.id + "' has a non-finite value for " + k);
    return okStatus();
}

std::string labelFor(const std::string& provenance) {
    return "predicted from " + (provenance.empty() ? std::string("unknown") : provenance) + " ratings, not listening";
}

}  // namespace

Result<std::vector<OrderPosition>> parseOrderPositions(const Json& order) {
    using R = Result<std::vector<OrderPosition>>;
    if (!order.isObject() || !order.contains("schema") || !order["schema"].isString() ||
        order["schema"].asString() != kFactoryOrderSchema)
        return R::fail("pref.bind.order", std::string("the order file is not ") + kFactoryOrderSchema);
    if (!order.contains("positions") || !order["positions"].isArray() || order["positions"].size() == 0)
        return R::fail("pref.bind.order", "the order file has no positions");
    std::vector<OrderPosition> out;
    std::set<int> seen;
    for (const auto& p : order["positions"].asArray()) {
        std::int64_t pos = 0, cell = 0;
        if (!p.isObject() || !intField(p, "position", pos) || pos < 1 || !intField(p, "cell", cell) || cell < 0 ||
            !p.contains("run") || !p["run"].isString() || p["run"].asString().empty())
            return R::fail("pref.bind.order", "an order position needs position >= 1, a run name and cell >= 0");
        if (!seen.insert(static_cast<int>(pos)).second)
            return R::fail("pref.bind.order", "position " + std::to_string(pos) + " appears twice in the order file");
        out.push_back({static_cast<int>(pos), p["run"].asString(), static_cast<int>(cell)});
    }
    return out;
}

Result<std::vector<TakeBinding>> takeBindingsFromJson(const Json& bindings) {
    using R = Result<std::vector<TakeBinding>>;
    if (!bindings.isArray()) return R::fail("pref.bind.take", "the bindings are not a list");
    std::vector<TakeBinding> out;
    for (const auto& b : bindings.asArray()) {
        std::int64_t pos = 0;
        if (!b.isObject() || !b.contains("take") || !b["take"].isString() || b["take"].asString().empty() ||
            !intField(b, "position", pos))
            return R::fail("pref.bind.take", "a binding needs a take id and an integer position");
        out.push_back({b["take"].asString(), static_cast<int>(pos)});
    }
    return out;
}

Result<BoundRanking> bindRanking(const LoopPackage& package, const LoopResult& ranking,
                                 const std::vector<OrderPosition>& order, const std::vector<TakeBinding>& bindings) {
    using R = Result<BoundRanking>;
    if (ranking.packageId != package.id) return R::fail("pref.bind.take", "the ranking belongs to another package");
    std::map<int, const OrderPosition*> byPos;
    for (const auto& o : order) byPos[o.position] = &o;
    std::set<std::string> variants;
    for (const auto& v : package.variants) variants.insert(v.id);
    std::map<std::string, int> takePos;
    std::set<int> used;
    for (const auto& b : bindings) {
        if (!variants.count(b.take)) return R::fail("pref.bind.take", "'" + b.take + "' is not a take of the package");
        if (takePos.count(b.take)) return R::fail("pref.bind.take", "'" + b.take + "' is bound twice");
        if (!byPos.count(b.position))
            return R::fail("pref.bind.position", "position " + std::to_string(b.position) + " is not in the order file");
        if (!used.insert(b.position).second)
            return R::fail("pref.bind.position", "position " + std::to_string(b.position) + " is bound to two takes");
        takePos[b.take] = b.position;
    }
    for (const auto& v : package.variants)
        if (!takePos.count(v.id)) return R::fail("pref.bind.take", "'" + v.id + "' has no binding");
    BoundRanking out;
    out.packageId = ranking.packageId;
    out.provenance = ranking.provenance;
    out.ownerListening = ranking.ownerListening;
    out.synthetic = ranking.synthetic;
    for (const auto& w : ranking.ranking) {
        BoundEntry e;
        e.weight = w;
        const OrderPosition& o = *byPos.at(takePos.at(w.id));
        e.orderPosition = o.position;
        e.run = o.run;
        e.cell = o.cell;
        if (w.compared && w.strength && w.standardError) {
            e.low = *w.strength - 1.96 * *w.standardError;
            e.high = *w.strength + 1.96 * *w.standardError;
        }
        out.entries.push_back(std::move(e));
    }
    for (const auto& o : order)
        if (!used.count(o.position)) out.unboundPositions.push_back(o.position);
    std::stable_sort(out.unboundPositions.begin(), out.unboundPositions.end());
    return out;
}

Json boundRankingJson(const BoundRanking& b) {
    Json j = Json::object();
    j["schema"] = Json(kBoundRankSchema);
    j["package"] = Json(b.packageId);
    j["provenance"] = Json(b.provenance);
    j["owner_listening"] = Json(b.ownerListening);
    j["synthetic"] = Json(b.synthetic);
    Json entries = Json::array();
    for (const auto& e : b.entries) {
        Json x = Json::object();
        x["position"] = Json(static_cast<std::int64_t>(e.weight.position));
        x["id"] = Json(e.weight.id);
        x["order_position"] = Json(e.orderPosition);
        x["run"] = Json(e.run);
        x["cell"] = Json(e.cell);
        x["compared"] = Json(e.weight.compared);
        x["comparisons"] = Json(e.weight.comparisons);
        x["strength"] = optNum(e.weight.strength);
        x["standard_error"] = optNum(e.weight.standardError);
        x["low"] = optNum(e.low);
        x["high"] = optNum(e.high);
        x["weight"] = optNum(e.weight.weight);
        x["preferred_over_average"] = optNum(e.weight.preferredOverAverage);
        entries.push(std::move(x));
    }
    j["entries"] = std::move(entries);
    Json unbound = Json::array();
    for (int p : b.unboundPositions) unbound.push(Json(p));
    j["unbound_positions"] = std::move(unbound);
    return j;
}

Result<TasteModel> learnTaste(const LoopResult& ranking, const std::vector<FeatureRow>& rows) {
    using R = Result<TasteModel>;
    if (ranking.fit.sufficiency != "sufficient")
        return R::fail("pref.taste.insufficient", "the listening fit is " + ranking.fit.sufficiency + ", not sufficient");
    std::map<std::string, const FeatureRow*> byId;
    for (const auto& r : rows)
        if (!byId.emplace(r.id, &r).second) return R::fail("pref.taste.features", "'" + r.id + "' has two feature rows");
    std::vector<const VariantWeight*> compared;
    for (const auto& w : ranking.ranking)
        if (w.compared && w.strength) compared.push_back(&w);
    if (compared.empty()) return R::fail("pref.taste.insufficient", "no compared takes");
    if (!byId.count(compared.front()->id))
        return R::fail("pref.taste.features", "'" + compared.front()->id + "' has no feature row");
    TasteModel m;
    m.features = namesOf(*byId.at(compared.front()->id));
    if (m.features.empty()) return R::fail("pref.taste.features", "no features");
    const std::size_t p = m.features.size(), n = compared.size();
    for (const auto* w : compared) {
        if (!byId.count(w->id)) return R::fail("pref.taste.features", "'" + w->id + "' has no feature row");
        auto st = checkRow(*byId.at(w->id), m.features);
        if (!st.ok()) return R::fail(st.error().code, st.error().message);
    }
    if (n < p + 2)
        return R::fail("pref.taste.insufficient", std::to_string(n) + " compared takes for " + std::to_string(p) +
                                                      " features; at least " + std::to_string(p + 2) + " are needed");
    m.means.assign(p, 0.0);
    m.spreads.assign(p, 0.0);
    for (std::size_t k = 0; k < p; ++k) {
        for (const auto* w : compared) m.means[k] += byId.at(w->id)->values.at(m.features[k]);
        m.means[k] /= static_cast<double>(n);
        for (const auto* w : compared) {
            const double d = byId.at(w->id)->values.at(m.features[k]) - m.means[k];
            m.spreads[k] += d * d;
        }
        m.spreads[k] = std::sqrt(m.spreads[k] / static_cast<double>(n));
        if (m.spreads[k] < 1e-12) return R::fail("pref.taste.features", "feature " + m.features[k] + " does not vary across the takes");
    }
    // Design matrix with an intercept column first.
    std::vector<std::vector<double>> X(n, std::vector<double>(p + 1, 1.0));
    std::vector<double> y(n);
    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t k = 0; k < p; ++k)
            X[i][k + 1] = (byId.at(compared[i]->id)->values.at(m.features[k]) - m.means[k]) / m.spreads[k];
        y[i] = *compared[i]->strength;
    }
    std::vector<std::vector<double>> A(p + 1, std::vector<double>(p + 1, 0.0));
    std::vector<double> b(p + 1, 0.0);
    for (std::size_t i = 0; i < n; ++i)
        for (std::size_t r = 0; r <= p; ++r) {
            b[r] += X[i][r] * y[i];
            for (std::size_t c = 0; c <= p; ++c) A[r][c] += X[i][r] * X[i][c];
        }
    for (std::size_t r = 1; r <= p; ++r) A[r][r] += kTasteRidge;
    m.inverse = invert(A);
    std::vector<double> beta(p + 1, 0.0);
    for (std::size_t r = 0; r <= p; ++r)
        for (std::size_t c = 0; c <= p; ++c) beta[r] += m.inverse[r][c] * b[c];
    m.intercept = beta[0];
    m.weights.assign(beta.begin() + 1, beta.end());
    double rss = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
        double f = 0.0;
        for (std::size_t r = 0; r <= p; ++r) f += X[i][r] * beta[r];
        rss += (y[i] - f) * (y[i] - f);
    }
    m.residualSpread = std::sqrt(rss / static_cast<double>(n - p - 1));
    if (m.residualSpread < 1e-9) {  // perfect fit: fall back to the mean listening standard error
        double se = 0.0;
        for (const auto* w : compared) se += w->standardError.value_or(0.0);
        m.residualSpread = std::max(se / static_cast<double>(n), 1e-6);
    }
    m.takesUsed = n;
    m.provenance = ranking.provenance;
    return m;
}

Result<TastePredictions> predictTaste(const TasteModel& model, const std::vector<FeatureRow>& candidates) {
    using R = Result<TastePredictions>;
    TastePredictions out;
    out.provenance = model.provenance;
    out.label = labelFor(model.provenance);
    out.model = model;
    std::set<std::string> seen;
    const std::size_t p = model.features.size();
    const double s2 = model.residualSpread * model.residualSpread;
    for (const auto& c : candidates) {
        if (!seen.insert(c.id).second) return R::fail("pref.taste.features", "'" + c.id + "' is listed twice");
        auto st = checkRow(c, model.features);
        if (!st.ok()) return R::fail(st.error().code, st.error().message);
        std::vector<double> x(p + 1, 1.0);
        for (std::size_t k = 0; k < p; ++k) x[k + 1] = (c.values.at(model.features[k]) - model.means[k]) / model.spreads[k];
        double pred = model.intercept, quad = 0.0;
        for (std::size_t k = 0; k < p; ++k) pred += model.weights[k] * x[k + 1];
        for (std::size_t r = 0; r <= p; ++r)
            for (std::size_t q = 0; q <= p; ++q) quad += x[r] * model.inverse[r][q] * x[q];
        const double half = 1.96 * std::sqrt(s2 + s2 * quad);
        out.predictions.push_back({c.id, pred, pred - half, pred + half, 1.0 / (1.0 + std::exp(-pred))});
    }
    std::stable_sort(out.predictions.begin(), out.predictions.end(), [](const TastePrediction& a, const TastePrediction& b) {
        return a.strength != b.strength ? a.strength > b.strength : a.id < b.id;
    });
    return out;
}

Json tastePredictionsJson(const TastePredictions& p) {
    Json j = Json::object();
    j["schema"] = Json(kTastePredictionsSchema);
    j["provenance"] = Json(p.provenance);
    j["owner_listening"] = Json(false);
    j["label"] = Json(p.label);
    Json model = Json::object();
    Json names = Json::array(), weights = Json::array();
    for (const auto& f : p.model.features) names.push(Json(f));
    for (double w : p.model.weights) weights.push(num(w));
    model["features"] = std::move(names);
    model["weights"] = std::move(weights);
    model["intercept"] = num(p.model.intercept);
    model["residual_spread"] = num(p.model.residualSpread);
    model["takes_used"] = Json(static_cast<std::int64_t>(p.model.takesUsed));
    j["model"] = std::move(model);
    Json preds = Json::array();
    for (std::size_t i = 0; i < p.predictions.size(); ++i) {
        const auto& x = p.predictions[i];
        Json e = Json::object();
        e["rank"] = Json(static_cast<std::int64_t>(i + 1));
        e["id"] = Json(x.id);
        e["strength"] = num(x.strength);
        e["low"] = num(x.low);
        e["high"] = num(x.high);
        e["preferred_over_average"] = num(x.preferredOverAverage);
        preds.push(std::move(e));
    }
    j["predictions"] = std::move(preds);
    return j;
}

std::string tastePredictionsText(const TastePredictions& p) {
    std::ostringstream o;
    o << p.label << " (" << p.model.takesUsed << " rated takes, " << p.model.features.size() << " features)\n";
    char buf[160];
    for (std::size_t i = 0; i < p.predictions.size(); ++i) {
        const auto& x = p.predictions[i];
        std::snprintf(buf, sizeof buf, "%zu. %s  predicted %.3f  [%.3f, %.3f]  preferred over average %.2f\n", i + 1,
                      x.id.c_str(), x.strength, x.low, x.high, x.preferredOverAverage);
        o << buf;
    }
    return o.str();
}

}  // namespace mg::pref
