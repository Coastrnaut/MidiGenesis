// MG-283 local preference modeling: store, regularized Bradley-Terry fit (Newton on the penalized
// log-likelihood), sufficiency reporting, candidate ranking and synthetic fixtures. Pure C++20, no Qt, no network.
#include "midigenesis/analysis/preference.h"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <set>

#include "midigenesis/core/project.h"
#include "midigenesis/core/random.h"

namespace mg::pref {

namespace {
double sigmoid(double x) { return x >= 0 ? 1.0 / (1.0 + std::exp(-x)) : std::exp(x) / (1.0 + std::exp(x)); }
double logSigmoid(double x) { return x >= 0 ? -std::log1p(std::exp(-x)) : x - std::log1p(std::exp(x)); }

Status checkComparison(const Comparison& c) {
    auto bad = [](const std::string& m) { return Status::fail("pref.bad_comparison", m); };
    if (c.a.empty() || c.b.empty() || c.a.size() > kMaxIdLength || c.b.size() > kMaxIdLength) return bad("item ids must be 1..128 characters");
    if (c.a == c.b) return bad("an item cannot be compared with itself");
    if (c.outcome < -1 || c.outcome > 1) return bad("outcome must be 1, 0 or -1");
    if (c.genre.size() > 64) return bad("genre must be at most 64 characters");
    return okStatus();
}

// Solves A x = b in place (A symmetric positive definite, n x n row-major) by Gaussian elimination with partial
// pivoting. Returns false when singular.
bool solve(std::vector<double> A, std::vector<double>& b, std::size_t n) {
    for (std::size_t col = 0; col < n; ++col) {
        std::size_t piv = col;
        for (std::size_t r = col + 1; r < n; ++r) if (std::abs(A[r * n + col]) > std::abs(A[piv * n + col])) piv = r;
        if (std::abs(A[piv * n + col]) < 1e-300) return false;
        if (piv != col) { for (std::size_t k = 0; k < n; ++k) std::swap(A[col * n + k], A[piv * n + k]); std::swap(b[col], b[piv]); }
        for (std::size_t r = col + 1; r < n; ++r) {
            const double f = A[r * n + col] / A[col * n + col];
            if (f == 0.0) continue;
            for (std::size_t k = col; k < n; ++k) A[r * n + k] -= f * A[col * n + k];
            b[r] -= f * b[col];
        }
    }
    for (std::size_t i = n; i-- > 0;) {
        double s = b[i];
        for (std::size_t k = i + 1; k < n; ++k) s -= A[i * n + k] * b[k];
        b[i] = s / A[i * n + i];
    }
    return true;
}

std::size_t findRoot(std::vector<std::size_t>& p, std::size_t x) { while (p[x] != x) { p[x] = p[p[x]]; x = p[x]; } return x; }
}  // namespace

std::string provenanceName(Provenance p) { return p == Provenance::User ? "user" : "synthetic"; }

Result<PreferenceFit> fitBradleyTerry(const std::vector<Comparison>& all, const FitOptions& o) {
    using R = Result<PreferenceFit>;
    if (!(o.l2 > 0.0) || !std::isfinite(o.l2) || o.maxIterations < 1 || o.maxIterations > 1000 || !(o.tolerance > 0.0) || o.minPerItem < 0)
        return R::fail("pref.bad_options", "l2 > 0, 1..1000 iterations, tolerance > 0 and minPerItem >= 0 are required");
    if (all.size() > kMaxComparisons) return R::fail("pref.too_large", "more than 100000 comparisons");
    std::vector<const Comparison*> cs;
    for (const auto& c : all) {
        if (auto st = checkComparison(c); !st) return st.error();
        if (o.genre.empty() || c.genre == o.genre) cs.push_back(&c);
    }
    std::set<std::string> idSet;
    for (auto* c : cs) { idSet.insert(c->a); idSet.insert(c->b); }
    if (idSet.size() > kMaxItems) return R::fail("pref.too_large", "more than 300 items");
    const std::vector<std::string> ids(idSet.begin(), idSet.end());
    const std::size_t n = ids.size();
    auto index = [&](const std::string& s) { return static_cast<std::size_t>(std::lower_bound(ids.begin(), ids.end(), s) - ids.begin()); };
    struct P { std::size_t a, b; double s; };
    std::vector<P> pairs;
    std::vector<int> counts(n, 0);
    PreferenceFit fit;
    for (auto* c : cs) {
        const std::size_t a = index(c->a), b = index(c->b);
        pairs.push_back({a, b, c->outcome == 1 ? 1.0 : (c->outcome == -1 ? 0.0 : 0.5)});
        ++counts[a]; ++counts[b];
        if (c->provenance == Provenance::User) ++fit.userComparisons; else ++fit.syntheticComparisons;
    }
    fit.comparisons = static_cast<int>(pairs.size());

    std::vector<double> theta(n, 0.0), info(n * n, 0.0);
    auto buildInfo = [&](std::vector<double>& g) {
        std::fill(info.begin(), info.end(), 0.0);
        g.assign(n, 0.0);
        for (std::size_t i = 0; i < n; ++i) { g[i] = -o.l2 * theta[i]; info[i * n + i] = o.l2; }
        for (const auto& p : pairs) {
            const double pr = sigmoid(theta[p.a] - theta[p.b]);
            g[p.a] += p.s - pr;
            g[p.b] -= p.s - pr;
            const double w = pr * (1.0 - pr);
            info[p.a * n + p.a] += w; info[p.b * n + p.b] += w;
            info[p.a * n + p.b] -= w; info[p.b * n + p.a] -= w;
        }
    };
    std::vector<double> g;
    for (int it = 0; it < o.maxIterations && n > 0; ++it) {
        buildInfo(g);
        std::vector<double> step = g;
        if (!solve(info, step, n)) break;
        double maxStep = 0.0;
        for (std::size_t i = 0; i < n; ++i) { theta[i] += step[i]; maxStep = std::max(maxStep, std::abs(step[i])); }
        fit.iterations = it + 1;
        if (maxStep < o.tolerance) { fit.converged = true; break; }
    }
    if (n == 0) fit.converged = true;
    const double mean = n ? std::accumulate(theta.begin(), theta.end(), 0.0) / static_cast<double>(n) : 0.0;
    for (auto& t : theta) t -= mean;
    buildInfo(g);
    std::vector<double> se(n, 0.0);
    for (std::size_t i = 0; i < n; ++i) {
        std::vector<double> e(n, 0.0);
        e[i] = 1.0;
        if (solve(info, e, n)) se[i] = std::sqrt(std::max(0.0, e[i]));
    }
    for (const auto& p : pairs) {
        const double d = theta[p.a] - theta[p.b];
        fit.logLikelihood += p.s * logSigmoid(d) + (1.0 - p.s) * logSigmoid(-d);
    }
    for (std::size_t i = 0; i < n; ++i) {
        ItemStrength s;
        s.id = ids[i];
        s.strength = theta[i];
        s.standardError = se[i];
        s.low = theta[i] - 1.96 * se[i];
        s.high = theta[i] + 1.96 * se[i];
        s.comparisons = counts[i];
        fit.ranking.push_back(s);
    }
    std::stable_sort(fit.ranking.begin(), fit.ranking.end(), [](const ItemStrength& a, const ItemStrength& b) {
        if (a.strength != b.strength) return a.strength > b.strength;
        return a.id < b.id;
    });
    std::vector<std::size_t> parent(n);
    std::iota(parent.begin(), parent.end(), std::size_t{0});
    for (const auto& p : pairs) parent[findRoot(parent, p.a)] = findRoot(parent, p.b);
    std::set<std::size_t> roots;
    for (std::size_t i = 0; i < n; ++i) roots.insert(findRoot(parent, i));
    fit.connected = roots.size() == 1;
    if (pairs.empty()) {
        fit.sufficiency = "none";
        fit.reasons.push_back("no comparisons");
    } else {
        if (pairs.size() < o.minComparisons) fit.reasons.push_back("fewer than " + std::to_string(o.minComparisons) + " comparisons");
        if (!fit.connected) fit.reasons.push_back("comparison graph not connected");
        for (std::size_t i = 0; i < n; ++i)
            if (counts[i] < o.minPerItem) { fit.reasons.push_back("item '" + ids[i] + "' has fewer than " + std::to_string(o.minPerItem) + " comparisons"); break; }
        if (!fit.converged) fit.reasons.push_back("fit did not converge");
        fit.sufficiency = fit.reasons.empty() ? "sufficient" : "insufficient";
    }
    if (fit.userComparisons == 0 && fit.syntheticComparisons == 0) fit.dataLabel = "no data";
    else if (fit.userComparisons == 0) fit.dataLabel = "synthetic fixture only (not a human preference)";
    else if (fit.syntheticComparisons == 0) fit.dataLabel = "local user comparisons";
    else fit.dataLabel = "mixed user and synthetic comparisons (not a pure human preference)";
    return fit;
}

double preferenceProbability(const PreferenceFit& fit, const std::string& a, const std::string& b) {
    auto strength = [&](const std::string& id) -> std::optional<double> {
        for (const auto& s : fit.ranking) if (s.id == id) return s.strength;
        return std::nullopt;
    };
    auto sa = strength(a), sb = strength(b);
    if (!sa || !sb) return 0.5;
    return sigmoid(*sa - *sb);
}

// ---------------- store ----------------
Status PreferenceStore::addComparison(const Comparison& c) {
    if (auto st = checkComparison(c); !st) return st;
    if (comparisons_.size() >= kMaxComparisons) return Status::fail("pref.too_large", "the store holds at most 100000 comparisons");
    comparisons_.push_back(c);
    return okStatus();
}

Status PreferenceStore::setGenrePreference(const std::string& genre, int rating) {
    if (genre.empty() || genre.size() > 64) return Status::fail("pref.bad_genre", "genre must be 1..64 characters");
    if (rating < -2 || rating > 2) return Status::fail("pref.bad_genre", "rating must be -2..2");
    if (rating == 0) genres_.erase(genre); else genres_[genre] = rating;
    return okStatus();
}

int PreferenceStore::importListeningSession(const listening::ListeningSession& s, const std::string& genre) {
    int added = 0;
    for (const auto& [winner, loser] : s.resolvedPairs()) {
        Comparison c{winner, loser, 1, genre, Provenance::User};
        if (addComparison(c).ok()) ++added;
    }
    return added;
}

std::vector<GenrePreference> PreferenceStore::genrePreferences() const {
    std::vector<GenrePreference> v;
    for (const auto& [g, r] : genres_) v.push_back({g, r});
    std::stable_sort(v.begin(), v.end(), [](const GenrePreference& a, const GenrePreference& b) { return a.rating > b.rating; });
    return v;
}

int PreferenceStore::genreRating(const std::string& genre) const { auto it = genres_.find(genre); return it == genres_.end() ? 0 : it->second; }

void PreferenceStore::reset() { comparisons_.clear(); genres_.clear(); }

int PreferenceStore::resetGenre(const std::string& genre) {
    const auto before = comparisons_.size();
    comparisons_.erase(std::remove_if(comparisons_.begin(), comparisons_.end(), [&](const Comparison& c) { return c.genre == genre; }), comparisons_.end());
    genres_.erase(genre);
    return static_cast<int>(before - comparisons_.size());
}

Json PreferenceStore::exportJson() const {
    Json j = Json::object();
    j["schema"] = kPreferenceSchema;
    j["version"] = kPreferenceVersion;
    j["upload"] = "never";
    j["note"] = "Local preference data. MidiGenesis never uploads it; this file stays where you saved it.";
    Json cs = Json::array();
    for (const auto& c : comparisons_) {
        Json o = Json::object();
        o["a"] = c.a; o["b"] = c.b; o["outcome"] = c.outcome; o["genre"] = c.genre; o["provenance"] = provenanceName(c.provenance);
        cs.push(o);
    }
    j["comparisons"] = cs;
    Json gs = Json::array();
    for (const auto& [g, r] : genres_) { Json o = Json::object(); o["genre"] = g; o["rating"] = r; gs.push(o); }
    j["genres"] = gs;
    return j;
}

Result<PreferenceStore> PreferenceStore::importJson(const Json& j) {
    using R = Result<PreferenceStore>;
    auto bad = [](const std::string& m) { return R::fail("pref.bad_store", "preference store rejected: " + m); };
    if (!j.isObject() || j["schema"].asString() != kPreferenceSchema || j["version"].asInt() != kPreferenceVersion) return bad("schema or version");
    if (!j["comparisons"].isArray() || !j["genres"].isArray()) return bad("missing comparisons or genres");
    PreferenceStore s;
    for (const auto& o : j["comparisons"].asArray()) {
        const std::string prov = o["provenance"].asString();
        if (prov != "user" && prov != "synthetic") return bad("unknown provenance '" + prov + "'");
        if (!o["outcome"].isInt()) return bad("outcome must be an integer");
        Comparison c{o["a"].asString(), o["b"].asString(), static_cast<int>(o["outcome"].asInt()), o["genre"].asString(), prov == "user" ? Provenance::User : Provenance::Synthetic};
        if (auto st = s.addComparison(c); !st) return bad(st.error().message);
    }
    for (const auto& o : j["genres"].asArray()) {
        if (!o["rating"].isInt()) return bad("rating must be an integer");
        if (auto st = s.setGenrePreference(o["genre"].asString(), static_cast<int>(o["rating"].asInt())); !st) return bad(st.error().message);
    }
    return s;
}

Status PreferenceStore::saveLocal(const std::string& path) const { return writeTextAtomic(path, exportJson().dump(1), false); }

Result<PreferenceStore> PreferenceStore::loadLocal(const std::string& path) {
    auto t = readText(path, 64u * 1024u * 1024u);
    if (!t) return t.error();
    auto j = Json::parse(t.value());
    if (!j) return Result<PreferenceStore>::fail("pref.bad_store", "preference store rejected: not valid JSON");
    return importJson(j.value());
}

// ---------------- ranking ----------------
CandidateRanking rankCandidates(const PreferenceFit& fit, const std::vector<std::pair<std::string, std::string>>& idAndGenre,
                                const PreferenceStore& store, double genreWeight) {
    CandidateRanking r;
    r.sufficiency = fit.sufficiency;
    r.dataLabel = fit.dataLabel;
    r.provisional = fit.sufficiency != "sufficient";
    for (const auto& [id, genre] : idAndGenre) {
        RankedCandidate c;
        c.id = id;
        c.genre = genre;
        for (const auto& s : fit.ranking) if (s.id == id) c.strength = s.strength;
        c.genreBonus = genreWeight * store.genreRating(genre);
        c.score = c.strength + c.genreBonus;
        r.order.push_back(c);
    }
    std::stable_sort(r.order.begin(), r.order.end(), [](const RankedCandidate& a, const RankedCandidate& b) {
        if (a.score != b.score) return a.score > b.score;
        return a.id < b.id;
    });
    return r;
}

std::vector<Comparison> syntheticComparisons(const std::map<std::string, double>& trueStrengths, std::size_t n, std::uint64_t seed, const std::string& genre) {
    std::vector<Comparison> out;
    std::vector<std::pair<std::string, double>> items(trueStrengths.begin(), trueStrengths.end());
    if (items.size() < 2) return out;
    RandomStream rng(seed);
    for (std::size_t k = 0; k < n; ++k) {
        const auto i = static_cast<std::size_t>(rng.below(items.size()));
        auto j = static_cast<std::size_t>(rng.below(items.size() - 1));
        if (j >= i) ++j;
        const double p = sigmoid(items[i].second - items[j].second);
        out.push_back({items[i].first, items[j].first, rng.uniform() < p ? 1 : -1, genre, Provenance::Synthetic});
    }
    return out;
}

Json fitToJson(const PreferenceFit& f) {
    Json j = Json::object();
    j["schema"] = "midigenesis.preference-fit";
    j["model"] = "Bradley-Terry, L2-regularized log-strengths (S039)";
    j["comparisons"] = f.comparisons;
    j["userComparisons"] = f.userComparisons;
    j["syntheticComparisons"] = f.syntheticComparisons;
    j["iterations"] = f.iterations;
    j["converged"] = f.converged;
    j["connected"] = f.connected;
    j["sufficiency"] = f.sufficiency;
    Json rs = Json::array(); for (const auto& s : f.reasons) rs.push(s); j["reasons"] = rs;
    j["dataLabel"] = f.dataLabel;
    j["logLikelihood"] = f.logLikelihood;
    Json rk = Json::array();
    for (const auto& s : f.ranking) {
        Json o = Json::object();
        o["id"] = s.id; o["strength"] = s.strength; o["standardError"] = s.standardError; o["low"] = s.low; o["high"] = s.high; o["comparisons"] = s.comparisons;
        rk.push(o);
    }
    j["ranking"] = rk;
    j["upload"] = "never";
    return j;
}

}  // namespace mg::pref
