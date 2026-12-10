// MG-903 (Round 7 G7b): stats.py power, MDE and entry sizing, statement by statement (scripts/experiments/stats.py,
// section "Power and minimum detectable effect" to freeze_problem, and freeze.py entry_texts for the entry text).
// Research decisions: specs/903-mg-903-studio-stats-power/research.md D1-D7. Qt-free, network-free, part of mg_core.
#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <functional>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "midigenesis/analysis/experiment_stats.h"
#include "midigenesis/core/python_math.h"

namespace mg::xstats {

namespace {

double pyMax(double a, double b) { return b > a ? b : a; }  // Python max(a, b)
double pyMin(double a, double b) { return b < a ? b : a; }  // Python min(a, b)

// Python float division: x / 0.0 raises ZeroDivisionError whatever x is.
double pyDiv(double a, double b) {
    if (b == 0.0) throw std::domain_error("float division by zero");
    return a / b;
}

// `_mc(hits, reps)`
Json mcRow(std::int64_t hits, int reps) {
    const double p = static_cast<double>(hits) / static_cast<double>(reps);
    Json out = Json::object();
    out["power"] = p;
    out["mc_se"] = pymath::sqrt(p * (1 - p) / static_cast<double>(reps));
    out["reps"] = reps;
    return out;
}

// stats.py `wilson(k, n, z)` with a float k (wilson_halfwidth and newcombe_halfwidth pass p * n).
std::pair<double, double> wilsonF(double k, std::int64_t n, double z) {
    if (n == 0) return {kNaN, kNaN};
    const double nf = static_cast<double>(n);
    const double p = k / nf;
    const double d = 1 + z * z / nf;
    const double c = (p + z * z / static_cast<double>(2 * n)) / d;
    const double h = z * pymath::sqrt(p * (1 - p) / nf + z * z / static_cast<double>(4 * n * n)) / d;
    // MG-1048 PD-01/PD-01b: exact limits at the boundary, as wilson() and stats.py wilson() (Python's k == n compare).
    return {k == 0.0 ? 0.0 : pyMax(0.0, c - h), k == static_cast<double>(n) ? 1.0 : pyMin(1.0, c + h)};
}

double pdf(double x) { return pymath::exp(-x * x / 2) / pymath::sqrt(2 * 3.141592653589793); }

// ---------------------------------------------------------------- text helpers (research D3, D5)
using Cps = std::vector<char32_t>;

bool decodeUtf8(const std::string& s, Cps& out) {
    out.clear();
    for (std::size_t i = 0; i < s.size();) {
        const auto b = static_cast<unsigned char>(s[i]);
        char32_t cp;
        int extra;
        if (b < 0x80) {
            cp = b;
            extra = 0;
        } else if ((b & 0xE0) == 0xC0 && b >= 0xC2) {
            cp = b & 0x1F;
            extra = 1;
        } else if ((b & 0xF0) == 0xE0) {
            cp = b & 0x0F;
            extra = 2;
        } else if ((b & 0xF8) == 0xF0 && b <= 0xF4) {
            cp = b & 0x07;
            extra = 3;
        } else {
            return false;
        }
        if (extra > 0 && i + static_cast<std::size_t>(extra) >= s.size()) return false;
        for (int k = 1; k <= extra; ++k) {
            const auto c = static_cast<unsigned char>(s[i + static_cast<std::size_t>(k)]);
            if ((c & 0xC0) != 0x80) return false;
            cp = (cp << 6) | (c & 0x3F);
        }
        if ((extra == 2 && (cp < 0x800 || (cp >= 0xD800 && cp <= 0xDFFF))) || (extra == 3 && (cp < 0x10000 || cp > 0x10FFFF))) return false;
        out.push_back(cp);
        i += static_cast<std::size_t>(extra) + 1;
    }
    return true;
}

std::string encodeUtf8(const Cps& cps, std::size_t from = 0, std::size_t to = std::string::npos) {
    std::string s;
    to = to == std::string::npos ? cps.size() : to;
    for (std::size_t i = from; i < to; ++i) {
        const char32_t c = cps[i];
        if (c < 0x80) {
            s.push_back(static_cast<char>(c));
        } else if (c < 0x800) {
            s.push_back(static_cast<char>(0xC0 | (c >> 6)));
            s.push_back(static_cast<char>(0x80 | (c & 0x3F)));
        } else if (c < 0x10000) {
            s.push_back(static_cast<char>(0xE0 | (c >> 12)));
            s.push_back(static_cast<char>(0x80 | ((c >> 6) & 0x3F)));
            s.push_back(static_cast<char>(0x80 | (c & 0x3F)));
        } else {
            s.push_back(static_cast<char>(0xF0 | (c >> 18)));
            s.push_back(static_cast<char>(0x80 | ((c >> 12) & 0x3F)));
            s.push_back(static_cast<char>(0x80 | ((c >> 6) & 0x3F)));
            s.push_back(static_cast<char>(0x80 | (c & 0x3F)));
        }
    }
    return s;
}

// str.isspace() (what str.split() and str.strip() remove, and `\s`)
bool isSpace(char32_t c) {
    return (c >= 0x09 && c <= 0x0D) || (c >= 0x1C && c <= 0x20) || c == 0x85 || c == 0xA0 || c == 0x1680 || (c >= 0x2000 && c <= 0x200A) ||
           c == 0x2028 || c == 0x2029 || c == 0x202F || c == 0x205F || c == 0x3000;
}

// Python `\w` (str.isalnum() or '_') on the blocks research D3 names; other non-ASCII code points count as non-word.
bool isWord(char32_t c) {
    if (c < 0x80) return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
    if (c == 0xAA || c == 0xB5 || c == 0xBA || c == 0xB2 || c == 0xB3 || c == 0xB9 || (c >= 0xBC && c <= 0xBE)) return true;
    if (c >= 0xC0 && c <= 0x24F) return c != 0xD7 && c != 0xF7;
    if (c >= 0x370 && c <= 0x3FF)
        return !(c == 0x375 || c == 0x37E || c == 0x384 || c == 0x385 || c == 0x387 || c == 0x3F6 || c == 0x378 || c == 0x379 ||
                 (c >= 0x380 && c <= 0x383) || c == 0x38B || c == 0x38D || c == 0x3A2);
    return (c >= 0x400 && c <= 0x481) || (c >= 0x48A && c <= 0x4FF);
}

bool isDigit(char32_t c) { return c >= '0' && c <= '9'; }

Cps strip(const Cps& v) {
    std::size_t a = 0, b = v.size();
    while (a < b && isSpace(v[a])) ++a;
    while (b > a && isSpace(v[b - 1])) --b;
    return Cps(v.begin() + static_cast<std::ptrdiff_t>(a), v.begin() + static_cast<std::ptrdiff_t>(b));
}

bool startsAt(const Cps& t, std::size_t i, const char* lit) {
    for (std::size_t k = 0; lit[k]; ++k)
        if (i + k >= t.size() || t[i + k] != static_cast<char32_t>(static_cast<unsigned char>(lit[k]))) return false;
    return true;
}

std::size_t litLen(const char* lit) { return std::char_traits<char>::length(lit); }

// `[0-9]*\.?[0-9]+` at i: the matched length (0 when it does not match), as the backtracking regex gives it.
std::size_t decimalAt(const Cps& t, std::size_t i) {
    std::size_t a = i;
    while (a < t.size() && isDigit(t[a])) ++a;
    if (a < t.size() && t[a] == '.' && a + 1 < t.size() && isDigit(t[a + 1])) {
        std::size_t b = a + 1;
        while (b < t.size() && isDigit(t[b])) ++b;
        return b - i;
    }
    return a - i;  // the integer part alone (0 when there is none)
}

std::size_t digitsAt(const Cps& t, std::size_t i) {  // `\d+` (ASCII digits, research D3)
    std::size_t a = i;
    while (a < t.size() && isDigit(t[a])) ++a;
    return a - i;
}

bool boundaryBefore(const Cps& t, std::size_t i) {  // `\b` before a word character at i
    return i == 0 || !isWord(t[i - 1]);
}

double parseFloat(const Cps& t, std::size_t i, std::size_t len) {
    std::string s = encodeUtf8(t, i, i + len);
    if (!s.empty() && s[0] == '.') s.insert(s.begin(), '0');
    double v = 0;
    std::from_chars(s.data(), s.data() + s.size(), v);
    return v;
}

std::int64_t parseInt(const Cps& t, std::size_t i, std::size_t len) {
    const std::string s = encodeUtf8(t, i, i + len);
    std::int64_t v = 0;
    const auto r = std::from_chars(s.data(), s.data() + s.size(), v);
    if (r.ec != std::errc()) throw std::overflow_error("integer " + s + " outside the 64-bit range of the C++ port");
    return v;
}

// One pattern: `<prefix><number>` with an optional `\b` before the prefix and an optional group between.
struct Found {
    bool ok = false;
    std::size_t at = 0, len = 0;
};

Found findPrefixed(const Cps& t, const char* prefix, bool wordBoundary, bool integer, const char* optional = nullptr) {
    const std::size_t pl = litLen(prefix);
    for (std::size_t i = 0; i + pl <= t.size(); ++i) {
        if (!startsAt(t, i, prefix)) continue;
        if (wordBoundary && !boundaryBefore(t, i)) continue;
        std::size_t j = i + pl;
        if (optional && startsAt(t, j, optional)) {
            const std::size_t k = j + litLen(optional);
            const std::size_t len = integer ? digitsAt(t, k) : decimalAt(t, k);
            if (len) return {true, k, len};
        }
        const std::size_t len = integer ? digitsAt(t, j) : decimalAt(t, j);
        if (len) return {true, j, len};
    }
    return {};
}

// `half-width\s*(?:<=|of|is)?\s*([0-9]*\.?[0-9]+)`
Found findHalfWidth(const Cps& t) {
    const char* prefix = "half-width";
    for (std::size_t i = 0; i + litLen(prefix) <= t.size(); ++i) {
        if (!startsAt(t, i, prefix)) continue;
        std::size_t j = i + litLen(prefix);
        while (j < t.size() && isSpace(t[j])) ++j;
        for (const char* alt : {"<=", "of", "is", ""}) {
            if (!startsAt(t, j, alt)) continue;
            std::size_t k = j + litLen(alt);
            while (k < t.size() && isSpace(t[k])) ++k;
            const std::size_t len = decimalAt(t, k);
            if (len) return {true, k, len};
        }
    }
    return {};
}

bool contains(const Cps& t, const char* lit) {
    for (std::size_t i = 0; i + litLen(lit) <= t.size(); ++i)
        if (startsAt(t, i, lit)) return true;
    return false;
}

Cps removeAll(const Cps& t, const char* lit) {
    Cps out;
    const std::size_t l = litLen(lit);
    for (std::size_t i = 0; i < t.size();) {
        if (startsAt(t, i, lit)) {
            i += l;
        } else {
            out.push_back(t[i++]);
        }
    }
    return out;
}

std::string fixed3(double x) {  // f"{x:.3f}" (research D6)
    char buf[400];
    const auto r = std::to_chars(buf, buf + sizeof buf, x, std::chars_format::fixed, 3);
    return std::string(buf, r.ptr);
}

}  // namespace

// ---------------------------------------------------------------- power functions
Json powerSign(std::int64_t n, double effect, double alpha, int reps, std::uint64_t seed) {
    PyRandom rng(seed);
    std::int64_t hits = 0;
    std::vector<double> d(static_cast<std::size_t>(n));
    for (int rep = 0; rep < reps; ++rep) {
        for (auto& x : d) x = rng.gauss(effect, 1.0);
        std::int64_t pos = 0, neg = 0;
        for (double x : d) {
            pos += x > 0;
            neg += x < 0;
        }
        hits += mcnemarExact(pos, neg, "greater") <= alpha;
    }
    Json out = mcRow(hits, reps);
    out["test"] = "sign";
    out["n"] = n;
    out["effect"] = effect;
    out["prob_positive"] = phi(effect);
    out["alpha"] = alpha;
    out["seed"] = seed;
    return out;
}

Json powerMcnemar(std::int64_t n, double pB, double pC, double alpha, const std::string& alternative) {
    const double pd = pB + pC;
    const double q = pd > 0 ? pB / pd : 0.5;
    double total = 0.0;
    for (std::int64_t d = 0; d <= n; ++d) {
        const double pdisc = PyInt::comb(static_cast<std::uint32_t>(n), static_cast<std::uint32_t>(d)).toDouble() * pymath::pow(pd, static_cast<double>(d)) *
                             pymath::pow(1 - pd, static_cast<double>(n - d));
        if (pdisc == 0.0) continue;
        for (std::int64_t b = 0; b <= d; ++b)
            if (mcnemarExact(b, d - b, alternative) <= alpha)
                total += pdisc * PyInt::comb(static_cast<std::uint32_t>(d), static_cast<std::uint32_t>(b)).toDouble() * pymath::pow(q, static_cast<double>(b)) *
                         pymath::pow(1 - q, static_cast<double>(d - b));
    }
    Json out = Json::object();
    out["test"] = "mcnemar_exact";
    out["power"] = pyMin(1.0, total);
    out["n"] = n;
    out["p_b"] = pB;
    out["p_c"] = pC;
    out["alpha"] = alpha;
    return out;
}

double wilsonHalfwidth(std::int64_t n, double p, double z) {
    const auto [lo, hi] = wilsonF(p * static_cast<double>(n), n, z);
    return (hi - lo) / 2;
}

double newcombeHalfwidth(std::int64_t n1, double p1, std::int64_t n2, double p2, double z) {
    const auto [l1, u1] = wilsonF(p1 * static_cast<double>(n1), n1, z);
    const auto [l2, u2] = wilsonF(p2 * static_cast<double>(n2), n2, z);
    const double lower = pymath::sqrt(pymath::pow(p1 - l1, 2.0) + pymath::pow(u2 - p2, 2.0));
    const double upper = pymath::sqrt(pymath::pow(u1 - p1, 2.0) + pymath::pow(p2 - l2, 2.0));
    return (lower + upper) / 2;
}

double spearmanHalfwidth(std::int64_t n, double rho, double level) {
    if (n <= 3) return kNaN;
    const double z = pymath::atanh(pyMax(-0.999999, pyMin(0.999999, rho)));
    const double se = pymath::sqrt((1 + rho * rho / 2) / static_cast<double>(n - 3));
    const double c = phiInv(1 - (1 - level) / 2);
    return (pymath::tanh(z + c * se) - pymath::tanh(z - c * se)) / 2;
}

Json powerTost(std::int64_t n, double margin, double effect, double sd, double alpha) {
    const double se = sd / pymath::sqrt(static_cast<double>(n));
    const double z = phiInv(1 - alpha);
    Json out = Json::object();
    out["test"] = "tost";
    out["power"] = pyMax(0.0, phi(pyDiv(margin - effect, se) - z) + phi(pyDiv(margin + effect, se) - z) - 1);
    out["n"] = n;
    out["margin"] = margin;
    out["effect"] = effect;
    out["alpha"] = alpha;
    return out;
}

Json retrodesign(double trueEffect, double se, double alpha) {
    const double z = phiInv(1 - alpha / 2);
    const double lam = pyDiv(trueEffect, se);
    const double pHi = 1 - phi(z - lam);
    const double pLo = phi(-z - lam);
    const double power = pHi + pLo;
    const double eAbs = (trueEffect * pHi + se * pdf(z - lam)) + (-trueEffect * pLo + se * pdf(-z - lam));
    const double typeS = trueEffect >= 0 ? pyDiv(pLo, power) : pyDiv(pHi, power);
    const double typeM = trueEffect != 0 ? pyDiv(eAbs, power * std::fabs(trueEffect)) : std::numeric_limits<double>::infinity();
    Json out = Json::object();
    out["power"] = power;
    out["type_s"] = typeS;
    out["type_m"] = typeM;
    out["true_effect"] = trueEffect;
    out["se"] = se;
    out["alpha"] = alpha;
    return out;
}

double designEffect(double clusterSize, double icc) { return 1.0 + (clusterSize - 1) * icc; }

double effectiveN(double units, double clusterSize, double icc) { return pyDiv(units, designEffect(clusterSize, icc)); }

std::optional<std::int64_t> nForPower(const std::function<double(std::int64_t)>& powerOfN, double target, std::int64_t nMax) {
    std::int64_t lo = 2, hi = nMax;
    if (powerOfN(hi) < target) return std::nullopt;
    while (lo < hi) {
        const std::int64_t mid = (lo + hi) / 2;
        if (powerOfN(mid) >= target)
            hi = mid;
        else
            lo = mid + 1;
    }
    return lo;
}

// ---------------------------------------------------------------- size_entry and freeze_problem
Json sizeEntry(const std::string& unitsText, int reps, std::uint64_t seed, bool searches) {
    Cps raw;
    if (!decodeUtf8(unitsText, raw)) throw std::invalid_argument("units text is not UTF-8");
    // t = " ".join(units_text.split())
    Cps t;
    for (std::size_t i = 0; i < raw.size();) {
        while (i < raw.size() && isSpace(raw[i])) ++i;
        if (i >= raw.size()) break;
        if (!t.empty()) t.push_back(' ');
        while (i < raw.size() && !isSpace(raw[i])) t.push_back(raw[i++]);
    }
    Cps low = t;
    for (auto& c : low)
        if (c >= 'A' && c <= 'Z') c = c - 'A' + 'a';
    Json out = Json::object();
    out["kind"] = "not_sized";
    out["text"] = encodeUtf8(t);
    out["target_power"] = kPowerTarget;
    auto num = [](const Found& f, const Cps& text) { return f.ok ? Json(parseFloat(text, f.at, f.len)) : Json(); };
    if (contains(low, "precision-only")) {
        out["kind"] = "precision-only";
        out["half_width"] = num(findHalfWidth(low), low);
        if (!out["half_width"].isNull()) return out;
        out["kind"] = "not_sized";
        out["label_problem"] = "precision-only without a target half-width";
        low = removeAll(low, "precision-only");
    }
    if (contains(low, "no inferential test") || contains(low, "descriptive census")) {
        out["kind"] = "census";
        return out;
    }
    const Found nF = findPrefixed(t, "n = ", true, true);
    const Json alphaJ = num(findPrefixed(low, "one-sided alpha ", false, false), low);
    std::string kind;
    Json effectJ;
    if (contains(low, "wilcoxon signed-rank")) {
        kind = "wilcoxon_signed_rank";
        effectJ = num(findPrefixed(t, "d ", true, false), t);
    } else if (contains(low, "sign test")) {
        kind = "sign";
        effectJ = num(findPrefixed(t, "d ", true, false), t);
    } else if (contains(low, "mcnemar")) {
        kind = "mcnemar_exact";
    } else {
        return out;
    }
    if (!nF.ok) {
        out["problem"] = "no n found";
        return out;
    }
    const std::int64_t n = parseInt(t, nF.at, nF.len);
    double alpha;
    if (alphaJ.isNull()) {
        alpha = 0.05;
        out["alpha_default"] = true;
    } else {
        alpha = alphaJ.asDouble();
    }
    Json iccJ = num(findPrefixed(low, "icc ", true, false), low);
    const Found mF = findPrefixed(low, "cluster size ", false, true, "m = ");
    const std::int64_t m = mF.ok ? parseInt(low, mF.at, mF.len) : 0;
    std::int64_t nEff = n;
    if (mF.ok && m > 1) {
        const double icc = iccJ.isNull() ? kDefaultIcc : iccJ.asDouble();
        nEff = std::max<std::int64_t>(2, static_cast<std::int64_t>(std::floor(effectiveN(static_cast<double>(n), static_cast<double>(m), icc) + 1e-9)));
        out["cluster_size"] = m;
        out["icc"] = icc;
        out["effective_n"] = nEff;
    }
    out["kind"] = kind;
    out["n"] = n;
    out["alpha"] = alpha;
    if (kind == "mcnemar_exact") {
        const Json pB = num(findPrefixed(low, "p_b ", false, false), low);
        const Json pC = num(findPrefixed(low, "p_c ", false, false), low);
        if (pB.isNull() || pC.isNull()) {
            out["kind"] = "not_sized";
            out["problem"] = "McNemar without p_b and p_c";
            return out;
        }
        const double b = pB.asDouble(), c = pC.asDouble();
        auto f = [&](std::int64_t k) { return powerMcnemar(k, b, c, alpha)["power"].asDouble(); };
        out["p_b"] = b;
        out["p_c"] = c;
        out["power"] = f(nEff);
        out["mde"] = Json();
        if (searches) {
            const auto nf = nForPower(f, kPowerTarget, 2000);
            out["n_for_power"] = nf ? Json(*nf) : Json();
        } else {
            out["n_for_power"] = Json();
        }
        return out;
    }
    if (effectJ.isNull()) {
        out["kind"] = "not_sized";
        out["problem"] = "no effect of interest (d) found";
        return out;
    }
    const double effect = effectJ.asDouble();
    const bool wilcoxon = kind == "wilcoxon_signed_rank";
    auto sim = [wilcoxon, alpha, seed](std::int64_t k, double e, int r) {
        return wilcoxon ? powerWilcoxon(k, e, alpha, r, seed) : powerSign(k, e, alpha, r, seed);
    };
    const Json at = sim(nEff, effect, reps);
    const int small = std::max(1000, reps / 5);
    out["effect"] = effect;
    out["prob_positive"] = at["prob_positive"];
    out["power"] = at["power"];
    out["mc_se"] = at["mc_se"];
    out["reps"] = reps;
    out["seed"] = seed;
    out["n_for_power"] = Json();
    out["mde"] = Json();
    if (searches) {
        out["search_reps"] = small;
        const auto nf = nForPower([&](std::int64_t k) { return sim(k, effect, small)["power"].asDouble(); }, kPowerTarget, 1000);
        out["n_for_power"] = nf ? Json(*nf) : Json();
        const double v = mde([&](double d) { return sim(nEff, d, small)["power"].asDouble(); });
        out["mde"] = std::isnan(v) ? Json() : Json(v);
    }
    return out;
}

std::optional<std::string> freezeProblem(const Json& sizing) {
    const std::string kind = sizing["kind"].asString("");
    if (kind != "wilcoxon_signed_rank" && kind != "sign" && kind != "mcnemar_exact") return std::nullopt;
    const double power = sizing.contains("power") ? sizing["power"].asDouble() : 1.0;
    if (!(power < kPowerTarget)) return std::nullopt;
    std::string note;
    if (sizing.contains("label_problem") && sizing["label_problem"].isString() && !sizing["label_problem"].asString().empty())
        note = " (" + sizing["label_problem"].asString() + ")";
    return "power " + fixed3(power) + " < " + pyRepr(kPowerTarget) + " at n = " + sizing["n"].dump() + note +
           ": label the entry precision-only with a target half-width, or raise n";
}

// ---------------------------------------------------------------- entry ids and texts
std::optional<std::string> normalizeEntryId(const std::string& given) {
    std::string up = given;
    for (auto& c : up)
        if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    std::size_t i = 0;
    while (i < up.size() && up[i] == 'E') ++i;
    while (i < up.size() && up[i] == '-') ++i;
    std::string digits = up.substr(i);
    if (digits.empty()) return std::nullopt;
    for (char c : digits)
        if (c < '0' || c > '9') return std::nullopt;
    const auto nz = digits.find_first_not_of('0');
    digits = nz == std::string::npos ? "0" : digits.substr(nz);
    if (digits.size() < 2) digits.insert(digits.begin(), 2 - digits.size(), '0');
    return "E" + digits;
}

std::optional<std::string> entryField(const std::string& fileText, const std::string& id, const std::string& field) {
    std::string text;
    text.reserve(fileText.size());
    for (std::size_t i = 0; i < fileText.size(); ++i) {
        if (fileText[i] == '\r' && i + 1 < fileText.size() && fileText[i + 1] == '\n') continue;
        text.push_back(fileText[i]);
    }
    std::vector<std::string> lines;
    for (std::size_t a = 0;;) {
        const auto b = text.find('\n', a);
        lines.push_back(text.substr(a, b == std::string::npos ? std::string::npos : b - a));
        if (b == std::string::npos) break;
        a = b + 1;
    }
    auto headingId = [](const std::string& line) -> std::optional<std::string> {  // ^## (E\d+)\s*$
        if (line.rfind("## E", 0) != 0) return std::nullopt;
        Cps cps;
        if (!decodeUtf8(line, cps)) return std::nullopt;
        std::size_t j = 4;
        while (j < cps.size() && isDigit(cps[j])) ++j;
        if (j == 4) return std::nullopt;
        for (std::size_t k = j; k < cps.size(); ++k)
            if (!isSpace(cps[k])) return std::nullopt;
        return encodeUtf8(cps, 3, j);
    };
    std::optional<std::string> value;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        const auto hid = headingId(lines[i]);
        if (!hid || *hid != id) continue;
        std::size_t j = i + 1;
        while (j < lines.size() && lines[j].rfind("## ", 0) != 0) ++j;
        // a later section with the same id replaces an earlier one (dict assignment)
        std::optional<std::string> found = std::string();
        for (std::size_t k = i; k < j; ++k) {
            const std::string& line = lines[k];  // ^- \*\*(.+?)\*\*: (.*)$
            if (line.rfind("- **", 0) != 0) continue;
            const auto close = line.find("**: ", 5);
            if (close == std::string::npos) continue;
            Cps name, val;
            if (!decodeUtf8(line.substr(4, close - 4), name) || !decodeUtf8(line.substr(close + 4), val)) continue;
            if (encodeUtf8(strip(name)) == field) found = encodeUtf8(strip(val));
        }
        value = found;
    }
    return value;
}

std::string pyReprString(const std::string& s) {
    const bool single = s.find('\'') == std::string::npos || s.find('"') != std::string::npos;
    const char q = single ? '\'' : '"';
    std::string out(1, q);
    for (unsigned char c : s) {
        if (c == '\\' || c == static_cast<unsigned char>(q)) {
            out.push_back('\\');
            out.push_back(static_cast<char>(c));
        } else if (c == '\n') {
            out += "\\n";
        } else if (c == '\r') {
            out += "\\r";
        } else if (c == '\t') {
            out += "\\t";
        } else if (c < 0x20 || c == 0x7F) {
            char buf[8];
            std::snprintf(buf, sizeof buf, "\\x%02x", c);
            out += buf;
        } else {
            out.push_back(static_cast<char>(c));
        }
    }
    out.push_back(q);
    return out;
}

}  // namespace mg::xstats
