// MG-051 registry and MG-052..MG-058 mathematical composition engines.
#include <algorithm>
#include <cmath>
#include <cctype>
#include <functional>
#include <numeric>
#include <set>

#include "midigenesis/generators/math.h"
#include "midigenesis/core/portable_math.h"  // MG-1246

namespace mg::gen {

using theory::pc;

// ---------------- MG-051 ----------------
double StrategyInput::param(const std::string& name) const {
    auto it = params.find(name);
    return it == params.end() ? 0.0 : it->second;
}

const GeneratorRegistry::Entry* GeneratorRegistry::find(const std::string& id) const {
    for (const auto& e : entries_) if (e.info.id == id) return &e;
    return nullptr;
}
GeneratorRegistry::Entry* GeneratorRegistry::find(const std::string& id) {
    for (auto& e : entries_) if (e.info.id == id) return &e;
    return nullptr;
}

Status GeneratorRegistry::add(StrategyInfo info, StrategyFn fn) {
    if (info.id.empty() || info.name.empty()) return Status::fail("registry.bad_info", "strategy id and name are required");
    if (find(info.id)) return Status::fail("registry.duplicate", "strategy id '" + info.id + "' already registered");
    if (info.version < 1) return Status::fail("registry.bad_version", "strategy version must be >= 1");
    if (info.provenance.empty()) return Status::fail("registry.no_provenance", "strategy '" + info.id + "' lacks provenance");
    if (!fn) return Status::fail("registry.bad_fn", "strategy function missing");
    std::set<std::string> names;
    for (const auto& p : info.params) {
        if (!(p.min <= p.max) || p.def < p.min || p.def > p.max || !std::isfinite(p.def))
            return Status::fail("registry.bad_param", "parameter '" + p.name + "' of '" + info.id + "' has invalid bounds/default");
        if (!names.insert(p.name).second) return Status::fail("registry.bad_param", "duplicate parameter '" + p.name + "'");
        if (p.integer && (p.min != std::floor(p.min) || p.max != std::floor(p.max) || p.def != std::floor(p.def)))
            return Status::fail("registry.bad_param", "integer parameter '" + p.name + "' of '" + info.id + "' needs whole-number bounds and default");
    }
    entries_.push_back({std::move(info), std::move(fn), true});
    return okStatus();
}

Status checkParamValue(const ParamSpec& spec, double v) {
    auto num = [](double x) {
        std::string s = std::to_string(x);
        s.erase(s.find_last_not_of('0') + 1);
        if (!s.empty() && s.back() == '.') s.pop_back();
        return s;
    };
    if (!std::isfinite(v) || v < spec.min || v > spec.max)
        return Status::fail("registry.param_range", "parameter '" + spec.name + "' = " + num(v) + " is outside " + num(spec.min) + ".." + num(spec.max));
    if (spec.integer && v != std::floor(v)) {
        const double lo = std::max(spec.min, std::floor(v)), hi = std::min(spec.max, std::ceil(v));
        return Status::fail("registry.param_integer", "parameter '" + spec.name + "' = " + num(v) + " must be a whole number; use " + num(lo) + " or " + num(hi));
    }
    return okStatus();
}

Status checkStrategyParam(const StrategyInfo& info, const std::string& name, double v) {
    const auto spec = std::find_if(info.params.begin(), info.params.end(), [&](const ParamSpec& p) { return p.name == name; });
    if (spec == info.params.end()) return Status::fail("params.unknown", "parameter '" + name + "' is not a parameter of " + info.id);
    if (!std::isfinite(v)) return Status::fail("params.number", "parameter '" + name + "' of " + info.id + " must be a finite number");
    if (auto st = checkParamValue(*spec, v); !st) {
        const bool fraction = st.error().code == "registry.param_integer";
        return Status::fail(fraction ? "params.integer" : "params.range", st.error().message + " (" + info.id + ")");
    }
    return okStatus();
}

Status GeneratorRegistry::setEnabled(const std::string& id, bool en) {
    Entry* e = find(id);
    if (!e) return Status::fail("registry.unknown", "unknown strategy '" + id + "'");
    e->enabled = en;
    e->disabledReason.clear();
    return okStatus();
}
Status GeneratorRegistry::disable(const std::string& id, std::string reason) {
    Entry* e = find(id);
    if (!e) return Status::fail("registry.unknown", "unknown strategy '" + id + "'");
    if (std::all_of(reason.begin(), reason.end(), [](unsigned char ch) { return std::isspace(ch) != 0; }))
        return Status::fail("registry.bad_reason", "disabling '" + id + "' needs a reason");
    e->enabled = false;
    e->disabledReason = std::move(reason);
    return okStatus();
}
std::string GeneratorRegistry::disabledReason(const std::string& id) const {
    const Entry* e = find(id);
    return e && !e->enabled ? e->disabledReason : std::string();
}
Status GeneratorRegistry::declareSeedPolicy(const std::string& id, SeedPolicy policy, std::string reason) {
    Entry* e = find(id);
    if (!e) return Status::fail("registry.unknown", "unknown strategy '" + id + "'");
    if (policy != SeedPolicy::Open && reason.empty()) return Status::fail("registry.bad_policy", "seed policy of '" + id + "' needs a reason");
    e->info.seedPolicy = policy;
    e->info.seedPolicyReason = std::move(reason);
    return okStatus();
}
Status GeneratorRegistry::declareSustained(const std::string& id) {
    Entry* e = find(id);
    if (!e) return Status::fail("registry.unknown", "unknown strategy '" + id + "'");
    e->info.sustained = true;
    return okStatus();
}
std::string seedPolicyName(SeedPolicy p) {
    switch (p) {
        case SeedPolicy::Limited: return "limited";
        case SeedPolicy::Independent: return "independent";
        default: return "open";
    }
}
bool GeneratorRegistry::enabled(const std::string& id) const { const Entry* e = find(id); return e && e->enabled; }
bool GeneratorRegistry::contains(const std::string& id) const { return find(id) != nullptr; }
Result<StrategyInfo> GeneratorRegistry::info(const std::string& id) const {
    const Entry* e = find(id);
    if (!e) return Result<StrategyInfo>::fail("registry.unknown", "unknown strategy '" + id + "'");
    return e->info;
}
std::vector<StrategyInfo> GeneratorRegistry::list(bool includeDisabled) const {
    std::vector<StrategyInfo> out;
    for (const auto& e : entries_) if (includeDisabled || e.enabled) out.push_back(e.info);
    return out;
}

Result<std::vector<Note>> GeneratorRegistry::run(const std::string& id, StrategyInput in, const RandomStream& seedStream, bool substreamById) const {
    using R = Result<std::vector<Note>>;
    const Entry* e = find(id);
    if (!e) return R::fail("registry.unknown", "unknown strategy '" + id + "'");
    if (!e->enabled) return R::fail("registry.disabled", "strategy '" + id + "' is disabled");
    for (const auto& [k, v] : in.params) {
        auto it = std::find_if(e->info.params.begin(), e->info.params.end(), [&](const ParamSpec& p) { return p.name == k; });
        if (it == e->info.params.end()) return R::fail("registry.unknown_param", "strategy '" + id + "' has no parameter '" + k + "'");
        if (!(v >= it->min && v <= it->max)) return R::fail("registry.param_range", "parameter '" + k + "' outside [" + std::to_string(it->min) + ", " + std::to_string(it->max) + "]");
    }
    for (const auto& p : e->info.params) in.params.emplace(p.name, p.def);
    if (in.bars <= 0 || in.low >= in.high) return R::fail("registry.bad_input", "bars must be positive and low < high");
    for (auto& chord : in.ctx.chords)  // the engines pick tones by position: a stored chord without any has at least its root
        if (chord.pitchClasses.empty()) chord.pitchClasses = {chord.root};
    RandomStream rng = substreamById ? seedStream.substream(id) : seedStream;
    auto out = e->fn(in, rng);
    if (!out) return out;
    Tick t0 = in.ctx.barTick(in.startBar), t1 = in.ctx.barTick(in.startBar + in.bars);
    std::vector<Note> clean;
    for (auto n : out.value()) {
        if (n.duration <= 0 || n.start < t0 || n.start >= t1) continue;  // generators never emit outside their span
        n.duration = std::min(n.duration, t1 - n.start);
        n.velocity = std::clamp(n.velocity, 1, 127);
        if (in.role != TrackRole::Drums && in.role != TrackRole::Percussion && in.high - in.low >= 11) {
            while (n.pitch < in.low) n.pitch += 12;  // octave-fold into the requested register
            while (n.pitch > in.high) n.pitch -= 12;
        }
        n.pitch = std::clamp(n.pitch, 0, 127);
        clean.push_back(n);
    }
    std::stable_sort(clean.begin(), clean.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
    return clean;
}

// ---------------- MG-052 ----------------
Result<std::vector<Segment>> fractalSubdivide(Tick start, Tick span, const FractalSpec& s, RandomStream& rng) {
    using R = Result<std::vector<Segment>>;
    if (s.depth < 0 || s.depth > 16 || s.branching < 2 || s.branching > 7 || span <= 0) return R::fail("fractal.bad_spec", "depth 0..16, branching 2..7, positive span required");
    std::vector<Segment> out;
    std::string err;
    std::function<bool(Tick, Tick, int, int)> rec = [&](Tick st, Tick sp, int level, int path) -> bool {
        bool split = level < s.depth && (level == 0 || rng.uniform() < s.keepProbability);
        if (!split) {
            out.push_back({st, sp, level, path});
            if (out.size() > s.maxEvents) { err = "fractal.budget"; return false; }
            return true;
        }
        if (sp % s.branching != 0) { err = "fractal.inexact"; return false; }
        Tick child = sp / s.branching;
        for (int i = 0; i < s.branching; ++i)
            if (!rec(st + i * child, child, level + 1, path * s.branching + i)) return false;
        return true;
    };
    if (!rec(start, span, 0, 0)) return R::fail(err, err == "fractal.budget" ? "fractal event budget exceeded" : "span not exactly divisible at some level");
    return out;
}

std::vector<bool> cantorRhythm(int levels) {
    std::vector<bool> v = {true};
    for (int l = 0; l < std::clamp(levels, 0, 8); ++l) {
        std::vector<bool> n;
        for (bool b : v) { n.push_back(b); n.push_back(false); n.push_back(b); }
        v = n;
    }
    return v;
}

// ---------------- MG-053 ----------------
namespace seq {
std::vector<std::int64_t> fibonacci(int n) { std::vector<std::int64_t> v; std::int64_t a = 0, b = 1; for (int i = 0; i < n; ++i) { v.push_back(a); std::int64_t c = a + b; a = b; b = c; } return v; }
std::vector<std::int64_t> lucas(int n) { std::vector<std::int64_t> v; std::int64_t a = 2, b = 1; for (int i = 0; i < n; ++i) { v.push_back(a); std::int64_t c = a + b; a = b; b = c; } return v; }
std::vector<std::int64_t> tribonacci(int n) { std::vector<std::int64_t> v = {0, 0, 1}; while (static_cast<int>(v.size()) < n) v.push_back(v[v.size() - 1] + v[v.size() - 2] + v[v.size() - 3]); v.resize(static_cast<std::size_t>(std::max(0, n))); return v; }
std::vector<std::int64_t> pell(int n) { std::vector<std::int64_t> v; std::int64_t a = 0, b = 1; for (int i = 0; i < n; ++i) { v.push_back(a); std::int64_t c = 2 * b + a; a = b; b = c; } return v; }
std::vector<std::int64_t> padovan(int n) { std::vector<std::int64_t> v = {1, 1, 1}; while (static_cast<int>(v.size()) < n) v.push_back(v[v.size() - 2] + v[v.size() - 3]); v.resize(static_cast<std::size_t>(std::max(0, n))); return v; }
std::vector<std::int64_t> catalan(int n) { std::vector<std::int64_t> v; std::int64_t c = 1; for (int i = 0; i < n; ++i) { v.push_back(c); c = c * 2 * (2 * i + 1) / (i + 2); } return v; }
std::vector<std::int64_t> primes(int n) { std::vector<std::int64_t> v; for (std::int64_t k = 2; static_cast<int>(v.size()) < n; ++k) { bool p = true; for (auto q : v) { if (q * q > k) break; if (k % q == 0) { p = false; break; } } if (p) v.push_back(k); } return v; }
std::vector<std::int64_t> collatz(std::int64_t s, int maxLen) { std::vector<std::int64_t> v; while (s >= 1 && static_cast<int>(v.size()) < maxLen) { v.push_back(s); if (s == 1) break; s = s % 2 ? 3 * s + 1 : s / 2; } return v; }
std::vector<int> thueMorse(int n) { std::vector<int> v; for (int i = 0; i < n; ++i) { int c = 0; for (unsigned x = static_cast<unsigned>(i); x; x &= x - 1) ++c; v.push_back(c % 2); } return v; }
std::vector<int> rudinShapiro(int n) { std::vector<int> v; for (int i = 0; i < n; ++i) { int pairs = 0; for (unsigned x = static_cast<unsigned>(i); x; x >>= 1) if ((x & 3u) == 3u) ++pairs; v.push_back(pairs % 2 ? -1 : 1); } return v; }
std::vector<int> kolakoski(int n) {
    std::vector<int> v = {1, 2, 2};
    for (std::size_t i = 2; static_cast<int>(v.size()) < n; ++i) { int next = v.back() == 1 ? 2 : 1; for (int k = 0; k < v[i]; ++k) v.push_back(next); }
    v.resize(static_cast<std::size_t>(std::max(0, n)));
    return v;
}
std::vector<std::int64_t> golomb(int n) { std::vector<std::int64_t> a = {0, 1}; for (int i = 2; i <= n; ++i) a.push_back(1 + a[static_cast<std::size_t>(i - a[static_cast<std::size_t>(a[static_cast<std::size_t>(i - 1)])])]); return {a.begin() + 1, a.begin() + 1 + std::max(0, n)}; }
std::vector<std::int64_t> recaman(int n) { std::vector<std::int64_t> v; std::set<std::int64_t> seen; std::int64_t a = 0; for (int i = 0; i < n; ++i) { if (i) { std::int64_t b = a - i; a = (b > 0 && !seen.count(b)) ? b : a + i; } v.push_back(a); seen.insert(a); } return v; }
std::vector<double> vanDerCorput(int n, int base) { std::vector<double> v; for (int i = 0; i < n; ++i) { double q = 0, bk = 1.0 / base; for (int k = i; k; k /= base, bk /= base) q += (k % base) * bk; v.push_back(q); } return v; }
std::vector<int> fibonacciWord(int n) { std::string a = "0", b = "01"; while (static_cast<int>(b.size()) < n) { std::string c = b + a; a = b; b = c; } std::vector<int> v; for (int i = 0; i < n; ++i) v.push_back(b[static_cast<std::size_t>(i)] - '0'); return v; }
std::vector<std::int64_t> sternDiatomic(int n) { std::vector<std::int64_t> s = {0, 1}; for (int i = 2; i < n; ++i) s.push_back(i % 2 ? s[static_cast<std::size_t>(i / 2)] + s[static_cast<std::size_t>(i / 2 + 1)] : s[static_cast<std::size_t>(i / 2)]); s.resize(static_cast<std::size_t>(std::max(0, n))); return s; }
std::vector<std::int64_t> norgard(int n) { std::vector<std::int64_t> a(static_cast<std::size_t>(std::max(1, n)), 0); for (int i = 1; i < n; ++i) a[static_cast<std::size_t>(i)] = i % 2 ? a[static_cast<std::size_t>(i / 2)] + 1 : -a[static_cast<std::size_t>(i / 2)]; a.resize(static_cast<std::size_t>(std::max(0, n))); return a; }
std::vector<std::int64_t> lookAndSayLengths(int n) {
    std::vector<std::int64_t> v; std::string s = "1";
    for (int i = 0; i < n; ++i) {
        v.push_back(static_cast<std::int64_t>(s.size()));
        if (s.size() > 100000) break;
        std::string t;
        for (std::size_t j = 0; j < s.size();) { std::size_t k = j; while (k < s.size() && s[k] == s[j]) ++k; t += std::to_string(k - j) + s[j]; j = k; }
        s = t;
    }
    return v;
}
}  // namespace seq

std::vector<int> mapToDegrees(const std::vector<std::int64_t>& v, int span) {
    std::vector<int> out;
    span = std::max(1, span);
    for (auto x : v) out.push_back(static_cast<int>(((x % span) + span) % span) - span / 2);
    return out;
}
std::vector<Tick> mapToDurations(const std::vector<std::int64_t>& v, const std::vector<Tick>& palette) {
    std::vector<Tick> out;
    if (palette.empty()) return out;
    for (auto x : v) out.push_back(palette[static_cast<std::size_t>(((x % static_cast<std::int64_t>(palette.size())) + static_cast<std::int64_t>(palette.size())) % static_cast<std::int64_t>(palette.size()))]);
    return out;
}
std::vector<int> mapToAccents(const std::vector<int>& bits, int low, int high) {
    std::vector<int> out;
    for (int b : bits) out.push_back(b != 0 ? high : low);
    return out;
}

// ---------------- MG-054 ----------------
std::vector<std::vector<int>> elementaryCA(int rule, int width, int gens, const std::vector<int>& init) {
    if (rule < 0 || rule > 255 || width <= 0 || gens < 0 || width > 4096 || gens > 4096) return {};
    std::vector<int> row(static_cast<std::size_t>(width), 0);
    if (init.size() == row.size()) row = init; else row[static_cast<std::size_t>(width / 2)] = 1;
    std::vector<std::vector<int>> out = {row};
    for (int g = 0; g < gens; ++g) {
        std::vector<int> n(row.size());
        for (int i = 0; i < width; ++i) {
            int l = row[static_cast<std::size_t>((i - 1 + width) % width)], c = row[static_cast<std::size_t>(i)], r = row[static_cast<std::size_t>((i + 1) % width)];
            n[static_cast<std::size_t>(i)] = (rule >> (l << 2 | c << 1 | r)) & 1;
        }
        row = n;
        out.push_back(row);
    }
    return out;
}

std::vector<std::vector<int>> lifeSteps(std::vector<std::vector<int>> g, int steps) {
    if (g.empty() || g[0].empty()) return g;
    int h = static_cast<int>(g.size()), w = static_cast<int>(g[0].size());
    for (int s = 0; s < steps; ++s) {
        auto n = g;
        for (int r = 0; r < h; ++r)
            for (int c = 0; c < w; ++c) {
                int cnt = 0;
                for (int dr = -1; dr <= 1; ++dr)
                    for (int dc = -1; dc <= 1; ++dc)
                        if (dr || dc) cnt += g[static_cast<std::size_t>((r + dr + h) % h)][static_cast<std::size_t>((c + dc + w) % w)];
                n[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)] = (cnt == 3 || (g[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)] && cnt == 2)) ? 1 : 0;
            }
        g = std::move(n);
    }
    return g;
}

Result<std::vector<std::vector<int>>> boundedGrid(int w, int h, std::size_t maxCells) {
    if (w <= 0 || h <= 0 || static_cast<std::size_t>(w) * static_cast<std::size_t>(h) > maxCells)
        return Result<std::vector<std::vector<int>>>::fail("ca.too_large", "grid exceeds cell budget");
    return std::vector<std::vector<int>>(static_cast<std::size_t>(h), std::vector<int>(static_cast<std::size_t>(w), 0));
}

// ---------------- MG-055 ----------------
Result<std::vector<Vec3>> attractor(const AttractorSpec& s) {
    using R = Result<std::vector<Vec3>>;
    if (s.system != "lorenz" && s.system != "rossler") return R::fail("chaos.unknown", "unknown attractor '" + s.system + "'");
    if (!(s.dt > 0 && s.dt <= 0.05)) return R::fail("chaos.bad_dt", "dt must be in (0, 0.05]");
    if (s.steps <= 0 || s.steps > 1'000'000) return R::fail("chaos.budget", "steps must be 1..1000000");
    for (double v : {s.a, s.b, s.c, s.init.x, s.init.y, s.init.z})
        if (!std::isfinite(v) || std::abs(v) > 1000) return R::fail("chaos.bad_param", "parameters must be finite and |v| <= 1000");
    auto f = [&](const Vec3& p) -> Vec3 {
        if (s.system == "lorenz") return {s.a * (p.y - p.x), p.x * (s.b - p.z) - p.y, p.x * p.y - s.c * p.z};
        return {-p.y - p.z, p.x + s.a * p.y, s.b + p.z * (p.x - s.c)};
    };
    std::vector<Vec3> out = {s.init};
    out.reserve(static_cast<std::size_t>(s.steps) + 1);
    Vec3 p = s.init;
    double dt = s.dt;
    for (int i = 0; i < s.steps; ++i) {
        Vec3 k1 = f(p);
        Vec3 k2 = f({p.x + dt / 2 * k1.x, p.y + dt / 2 * k1.y, p.z + dt / 2 * k1.z});
        Vec3 k3 = f({p.x + dt / 2 * k2.x, p.y + dt / 2 * k2.y, p.z + dt / 2 * k2.z});
        Vec3 k4 = f({p.x + dt * k3.x, p.y + dt * k3.y, p.z + dt * k3.z});
        p.x += dt / 6 * (k1.x + 2 * k2.x + 2 * k3.x + k4.x);
        p.y += dt / 6 * (k1.y + 2 * k2.y + 2 * k3.y + k4.y);
        p.z += dt / 6 * (k1.z + 2 * k2.z + 2 * k3.z + k4.z);
        if (!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z) || std::abs(p.x) > 1e6) return R::fail("chaos.diverged", "trajectory diverged");
        out.push_back(p);
    }
    return out;
}

Result<std::vector<double>> discreteMap(const std::string& map, double r, double x0, int steps, double y0) {
    using R = Result<std::vector<double>>;
    if (steps <= 0 || steps > 1'000'000) return R::fail("chaos.budget", "steps must be 1..1000000");
    std::vector<double> out = {x0};
    if (map == "logistic") {
        if (!(r >= 0 && r <= 4) || !(x0 >= 0 && x0 <= 1)) return R::fail("chaos.bad_param", "logistic requires r in [0,4], x0 in [0,1]");
        double x = x0;
        for (int i = 0; i < steps; ++i) { x = r * x * (1 - x); out.push_back(x); }
    } else if (map == "tent") {
        if (!(r >= 0 && r <= 2) || !(x0 >= 0 && x0 <= 1)) return R::fail("chaos.bad_param", "tent requires r in [0,2], x0 in [0,1]");
        double x = x0;
        for (int i = 0; i < steps; ++i) { x = x < 0.5 ? r * x : r * (1 - x); out.push_back(x); }
    } else if (map == "henon") {
        if (!(r > 0 && r <= 1.5)) return R::fail("chaos.bad_param", "henon requires a in (0,1.5]");
        double x = x0, y = y0;
        for (int i = 0; i < steps; ++i) {
            double nx = 1 - r * x * x + y;
            y = 0.3 * x;
            x = nx;
            if (!std::isfinite(x) || std::abs(x) > 1e6) return R::fail("chaos.diverged", "henon orbit diverged");
            out.push_back(x);
        }
    } else {
        return R::fail("chaos.unknown", "unknown map '" + map + "'");
    }
    return out;
}

std::vector<int> mapToPitches(const std::vector<double>& v, int low, int high, const Context& ctx) {
    std::vector<int> cand;
    Scale s = ctx.scale();
    for (int p = low; p <= high; ++p) if (theory::inScale(p, ctx.key.tonic, s)) cand.push_back(p);
    std::vector<int> out;
    if (v.empty() || cand.empty()) return out;
    auto [mn, mx] = std::minmax_element(v.begin(), v.end());
    double lo = *mn, range = *mx - *mn;
    for (double x : v) {
        double u = range > 0 ? (x - lo) / range : 0.5;
        out.push_back(cand[static_cast<std::size_t>(std::clamp(static_cast<int>(std::lround(u * double(cand.size() - 1))), 0, static_cast<int>(cand.size()) - 1))]);
    }
    return out;
}

// ---------------- MG-056 ----------------
Result<std::string> expandLSystem(const LSystem& l, int depth, std::size_t maxLength) {
    if (depth < 0 || depth > 64) return Result<std::string>::fail("lsys.bad_depth", "depth must be 0..64");
    std::string s = l.axiom;
    for (int d = 0; d < depth; ++d) {
        std::string n;
        for (char c : s) {
            auto it = l.rules.find(c);
            n += it == l.rules.end() ? std::string(1, c) : it->second;
            if (n.size() > maxLength) return Result<std::string>::fail("lsys.too_long", "expansion exceeds length cap at depth " + std::to_string(d + 1));
        }
        s = std::move(n);
    }
    return s;
}

Result<std::vector<Note>> interpretLSystem(const std::string& s, Tick start, Tick unit, Tick limit, const Context& ctx, int tonicPitch, std::size_t maxEvents) {
    using R = Result<std::vector<Note>>;
    if (unit <= 0) return R::fail("lsys.bad_unit", "unit must be positive");
    struct St { int degree; Tick dur; };
    St st{0, unit};
    std::vector<St> stack;
    std::vector<Note> out;
    Scale sc = ctx.scale();
    int tonic = tonicPitch - pc(tonicPitch - ctx.key.tonic);
    Tick t = start;
    for (char c : s) {
        if (t >= limit) break;
        switch (c) {
            case 'F': case 'G':
                if (out.size() >= maxEvents) return R::fail("lsys.budget", "event budget exceeded");
                out.push_back({0, t, std::min(st.dur, limit - t), std::clamp(theory::degreeToPitch(st.degree, tonic, sc), 0, 127), 85});
                t += st.dur;
                break;
            case 'f': t += st.dur; break;
            case '+': ++st.degree; break;
            case '-': --st.degree; break;
            case '[': stack.push_back(st); break;
            case ']':
                if (stack.empty()) return R::fail("lsys.unbalanced", "']' without matching '['");
                st = stack.back(); stack.pop_back();
                break;
            case '>': st.dur *= 2; break;
            case '<': st.dur = std::max<Tick>(1, st.dur / 2); break;
            default: break;
        }
        st.degree = std::clamp(st.degree, -21, 21);
    }
    return out;
}

// ---------------- MG-057 ----------------
Result<int> weightedIndex(const std::vector<double>& w, RandomStream& rng) {
    if (w.empty()) return Result<int>::fail("prob.empty", "no weights");
    double total = 0;
    for (double x : w) {
        if (!std::isfinite(x) || x < 0) return Result<int>::fail("prob.bad_weight", "weights must be finite and non-negative");
        total += x;
    }
    if (total <= 0) return Result<int>::fail("prob.zero_total", "all weights are zero");
    return rng.weighted(w);
}

double sampleDistribution(const std::string& name, double a, double b, RandomStream& rng) {
    if (name == "gaussian") return rng.gaussian(a, b);
    if (name == "exponential") return a > 0 ? -pmath::log(1.0 - rng.uniform()) / a : 0.0;
    if (name == "triangular") { double u = rng.uniform(), c = 0.5; return u < c ? a + pmath::sqrt(u * c) * (b - a) : b - pmath::sqrt((1 - u) * (1 - c)) * (b - a); }
    if (name == "poisson") { double L = pmath::exp(-a), p = 1.0; int k = 0; do { ++k; p *= rng.uniform(); } while (p > L && k < 10000); return double(k - 1); }
    return rng.uniform(a, b);
}

int zipf(int n, double s, RandomStream& rng) {
    std::vector<double> w;
    for (int k = 1; k <= std::max(1, n); ++k) w.push_back(1.0 / pmath::pow(double(k), s));
    return rng.weighted(w) + 1;
}

std::vector<int> constrainedWalk(int start, int steps, int low, int high, int maxStep, int maxRepeats, RandomStream& rng) {
    std::vector<int> v = {std::clamp(start, low, high)};
    int run = 0;
    for (int i = 0; i < steps; ++i) {
        std::vector<int> opts;
        for (int d = -maxStep; d <= maxStep; ++d) {
            int p = v.back() + d;
            if (p < low || p > high) continue;
            if (d == 0 && run + 1 >= maxRepeats) continue;
            opts.push_back(p);
        }
        if (opts.empty()) opts.push_back(v.back() < high ? v.back() + 1 : v.back() - 1);
        int p = opts[static_cast<std::size_t>(rng.below(opts.size()))];
        run = p == v.back() ? run + 1 : 0;
        v.push_back(p);
    }
    return v;
}

std::vector<double> pinkNoise(int n, int rows, RandomStream& rng) {
    rows = std::clamp(rows, 1, 16);
    std::vector<double> r(static_cast<std::size_t>(rows));
    for (auto& x : r) x = rng.uniform();
    std::vector<double> out;
    for (int i = 0; i < n; ++i) {
        unsigned k = static_cast<unsigned>(i + 1);
        int row = 0;
        while ((k & 1u) == 0 && row < rows - 1) { k >>= 1; ++row; }
        r[static_cast<std::size_t>(row)] = rng.uniform();
        out.push_back(std::accumulate(r.begin(), r.end(), 0.0) / rows);
    }
    return out;
}

// ---------------- MG-058 ----------------
namespace {
std::vector<int> scalePitchesOf(const Context& ctx, int low, int high) {
    std::vector<int> v;
    Scale s = ctx.scale();
    for (int p = std::max(0, low); p <= std::min(127, high); ++p) if (theory::inScale(p, ctx.key.tonic, s)) v.push_back(p);
    return v;
}

// MG-1108 (FB-028): the swell third above `root` (pitch class): the sounding chord's major third, else its minor third;
// with no chord or a chord without a third, the key scale's major third above the root, else its minor third; else none
// (0). Major chords and major keys keep the major tenth of the earlier fixed rule. Draws no random number.
int swellThird(const Context& ctx, const ChordEvent* ch, int root) {
    auto has = [](const std::vector<int>& pcs, int p) { return std::find(pcs.begin(), pcs.end(), ((p % 12) + 12) % 12) != pcs.end(); };
    if (ch) {
        if (has(ch->pitchClasses, root + 4)) return 4;
        if (has(ch->pitchClasses, root + 3)) return 3;
    }
    const Scale sc = ctx.scale();
    const int rel = ((root - ctx.key.tonic) % 12 + 12) % 12;
    if (has(sc.intervals, rel + 4)) return 4;
    if (has(sc.intervals, rel + 3)) return 3;
    return 0;
}
}  // namespace

Result<std::vector<Note>> generateAmbience(const AmbienceSpec& s, const Context& ctx, RandomStream& rng) {
    if (s.bars <= 0 || s.low >= s.high || s.maxNotesPerBar < 1) return Result<std::vector<Note>>::fail("ambience.bad_spec", "positive bars, valid range and density >= 1 required");
    std::vector<Note> out;
    std::vector<int> onsetsPerBar(static_cast<std::size_t>(s.bars), 0);
    auto add = [&](Tick t, Tick d, int p, int v) {
        int bar = ctx.timeMap.tickToBar(t).bar - s.startBar;
        if (bar < 0 || bar >= s.bars || onsetsPerBar[static_cast<std::size_t>(bar)] >= static_cast<int>(s.maxNotesPerBar)) return false;
        if (p < s.low || p > s.high) return false;
        out.push_back({0, t, d, p, std::clamp(v, 1, 127)});
        onsetsPerBar[static_cast<std::size_t>(bar)]++;
        return true;
    };
    Tick end = ctx.barTick(s.startBar + s.bars);
    int tonic = s.low + pc(ctx.key.tonic - s.low);
    if (s.drone > 0) {
        for (int b = s.startBar; b < s.startBar + s.bars; b += 8) {
            Tick t = ctx.barTick(b), d = std::min(ctx.barTick(std::min(b + 8, s.startBar + s.bars)), end) - t;
            add(t, d, tonic, 50);
            if (tonic + 7 <= s.high) add(t, d, tonic + 7, 42);
        }
    }
    Scale sc = ctx.scale();
    auto pitches = scalePitchesOf(ctx, s.low + 12, s.high);
    auto noise = pinkNoise(s.bars, 6, rng);
    for (int i = 0; i < s.bars; ++i) {
        int b = s.startBar + i;
        if (s.swells > 0 && i % 4 == 0 && rng.chance(s.swells)) {
            const ChordEvent* ch = ctx.chordAt(ctx.barTick(b));
            int root = ch ? ch->root : ctx.key.tonic;
            int base = s.low + 12 + pc(root - s.low - 12);
            Tick d = std::min(ctx.barTick(b + 4), end) - ctx.barTick(b);
            const int third = swellThird(ctx, ch, root);
            for (int iv : {0, 7, third ? 12 + third : -1})
                if (iv >= 0) add(ctx.barTick(b), d, base + iv, 40 + static_cast<int>(noise[static_cast<std::size_t>(i)] * 30));
        }
        if (s.sparkle > 0 && !pitches.empty() && rng.chance(s.sparkle)) {
            Tick beat = ctx.beatTicks(b);
            Tick t = ctx.barTick(b) + beat * rng.range(0, 3);
            int idx = static_cast<int>(noise[static_cast<std::size_t>(i)] * double(pitches.size() - 1));
            add(t, std::min(beat * 2, end - t), pitches[static_cast<std::size_t>(idx)], 35 + rng.range(0, 20));
        }
    }
    (void)sc;
    std::stable_sort(out.begin(), out.end(), [](const Note& a, const Note& b) { return a.start < b.start; });
    return out;
}

}  // namespace mg::gen
