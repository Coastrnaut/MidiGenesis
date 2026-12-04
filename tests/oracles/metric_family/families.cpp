// Independent recomputation of the round-2 metric families (MG-843, R6-267). Ported line by line from the former
// Python oracle tests/oracles/metric_family_oracle.py (MG-258..MG-269); written only from that oracle's documented
// formulas, never from product sources. Standard C++20 only.
#include "families.h"

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdlib>
#include <functional>
#include <numbers>
#include <set>
#include <stdexcept>
#include <tuple>

namespace oracle {

namespace {

constexpr double kPi = std::numbers::pi;

// Python integer semantics: floor division and non-negative modulo for a positive divisor.
std::int64_t fdiv(std::int64_t a, std::int64_t b) {
    std::int64_t q = a / b;
    if ((a % b != 0) && ((a < 0) != (b < 0))) --q;
    return q;
}
std::int64_t pmod(std::int64_t a, std::int64_t b) {
    std::int64_t m = a % b;
    if (m != 0 && ((m < 0) != (b < 0))) m += b;
    return m;
}
// Python float floor division (CPython float_floor_div).
double ffdiv(double a, double b) {
    double mod = std::fmod(a, b);
    double div = (a - mod) / b;
    if (mod != 0.0 && ((b < 0) != (mod < 0))) div -= 1.0;
    if (div != 0.0) {
        double fl = std::floor(div);
        if (div - fl > 0.5) fl += 1.0;
        return fl;
    }
    return std::copysign(0.0, a / b);
}

template <class K>
double entropyOf(const std::map<K, double>& counter) {
    double tot = 0.0;
    for (const auto& [k, v] : counter) tot += v;
    if (tot <= 0) return 0.0;
    double s = 0.0;
    for (const auto& [k, v] : counter)
        if (v > 0) s += (v / tot) * std::log2(v / tot);
    return -s;
}

template <class K>
double condEntropy(const std::vector<std::pair<K, K>>& pairs) {
    std::map<std::pair<K, K>, double> joint;
    std::map<K, double> prev;
    for (const auto& p : pairs) {
        joint[p] += 1;
        prev[p.first] += 1;
    }
    return entropyOf(joint) - entropyOf(prev);
}

double jsd(const std::map<int, double>& p, const std::map<int, double>& q) {
    std::set<int> keys;
    double sp = 0, sq = 0;
    for (const auto& [k, v] : p) { keys.insert(k); sp += v; }
    for (const auto& [k, v] : q) { keys.insert(k); sq += v; }
    double total = 0.0;
    for (int k : keys) {
        double a = (p.count(k) ? p.at(k) : 0.0) / sp, b = (q.count(k) ? q.at(k) : 0.0) / sq;
        double m = (a + b) / 2;
        if (a > 0) total += 0.5 * a * std::log2(a / m);
        if (b > 0) total += 0.5 * b * std::log2(b / m);
    }
    return total;
}

std::optional<double> pearson(const std::vector<double>& xs, const std::vector<double>& ys) {
    double mx = 0, my = 0;
    for (double x : xs) mx += x;
    for (double y : ys) my += y;
    mx /= static_cast<double>(xs.size());
    my /= static_cast<double>(ys.size());
    double sxy = 0, sxx = 0, syy = 0;
    for (std::size_t i = 0; i < xs.size() && i < ys.size(); ++i) sxy += (xs[i] - mx) * (ys[i] - my);
    for (double x : xs) sxx += (x - mx) * (x - mx);
    for (double y : ys) syy += (y - my) * (y - my);
    if (sxx <= 1e-12 || syy <= 1e-12) return std::nullopt;
    return sxy / std::sqrt(sxx * syy);
}

Values unknowns(std::initializer_list<const char*> ids) {
    Values v;
    for (const char* id : ids) v.emplace_back(id, std::nullopt);
    return v;
}
void put(Values& v, const std::string& id, std::optional<double> x) {
    for (auto& [k, val] : v)
        if (k == id) { val = x; return; }
    v.emplace_back(id, x);
}

std::vector<Note> pitchedNotes(const Doc& d, bool positiveOnly) {
    std::vector<Note> out;
    for (const auto& t : d.tracks)
        if (!isDrumRole(t.role))
            for (const auto& n : t.notes)
                if (!positiveOnly || n.duration > 0) out.push_back(n);
    return out;
}

std::vector<Meter> sortedMeters(const Doc& d) {
    std::vector<Meter> m = d.meters;
    std::stable_sort(m.begin(), m.end(), [](const Meter& a, const Meter& b) { return a.bar < b.bar; });
    if (m.empty()) m.push_back(Meter{0, 4, 4});
    return m;
}

// Python `[x for x in meters if x["bar"] <= b][-1]` (raises when none).
const Meter& meterAtStrict(const std::vector<Meter>& ms, std::int64_t b) {
    const Meter* cur = nullptr;
    for (const auto& m : ms)
        if (m.bar <= b) cur = &m;
    if (!cur) throw std::runtime_error("no meter at or before bar " + std::to_string(b));
    return *cur;
}

std::vector<Note> melodyLine(const Doc& d) {
    const Track* best = nullptr;
    double bestMean = -1.0;
    for (const auto& t : d.tracks) {
        if (isDrumRole(t.role) || t.notes.empty()) continue;
        if (t.role == "lead") { best = &t; break; }
        double s = 0;
        for (const auto& n : t.notes) s += n.pitch;
        double m = s / static_cast<double>(t.notes.size());
        if (m > bestMean) { best = &t; bestMean = m; }
    }
    return best ? skyline(best->notes) : std::vector<Note>{};
}

// Chord active at tick t: the last chord in dump order that contains t.
const Chord* chordAt(const Doc& d, std::int64_t t) {
    const Chord* found = nullptr;
    for (const auto& ch : d.chords)
        if (ch.start <= t && t < ch.start + ch.duration) found = &ch;
    return found;
}
bool isChordTone(int pitch, const Chord& ch) {
    for (int p : ch.pitchClasses)
        if (pmod(p, 12) == pmod(pitch, 12)) return true;
    return false;
}

// Sixteenth grid of MG-263/264/268 rebuilt from the dumped meter map and swing.
class Grid {
public:
    struct BarInfo { std::int64_t start; int num, den; };
    double unit;
    std::vector<BarInfo> bars;

    Grid(const Doc& d, const std::vector<Note>& notes) : ppq_(d.ppq) {
        unit = static_cast<double>(d.ppq) / 4.0;
        swing_ = 0.5;
        for (const auto& [k, v] : d.metadata)
            if (k == "analysis.swing") swing_ = parseSwing(v);
        auto ms = sortedMeters(d);
        std::int64_t last = 0;
        bool any = false;
        for (const auto& n : notes) {
            last = any ? std::max(last, n.start + n.duration) : n.start + n.duration;
            any = true;
        }
        std::int64_t b = 0, start = 0;
        while (start <= last + 16 * d.ppq) {
            const Meter& m = meterAtStrict(ms, b);
            bars.push_back({start, m.numerator, m.denominator});
            start += fdiv(d.ppq * 4, m.denominator) * m.numerator;
            ++b;
        }
    }
    std::size_t barOf(std::int64_t tick) const {
        std::size_t lo = 0, hi = bars.size() - 1;
        while (lo < hi) {
            std::size_t mid = (lo + hi + 1) / 2;
            if (bars[mid].start <= tick) lo = mid; else hi = mid - 1;
        }
        return lo;
    }
    std::int64_t grid(std::int64_t tick) const {
        std::int64_t bs = bars[barOf(tick)].start;
        std::int64_t tib = tick - bs;
        double t2;
        if (swing_ == 0.5) {
            t2 = static_cast<double>(tick);
        } else {
            std::int64_t q = fdiv(tib, ppq_) * ppq_;
            double x = static_cast<double>(tib - q);
            double sp = swing_ * static_cast<double>(ppq_);
            double half = static_cast<double>(ppq_) / 2.0;
            double xd = x < sp ? x * half / sp : half + (x - sp) * half / (static_cast<double>(ppq_) - sp);
            t2 = static_cast<double>(bs + q) + xd;
        }
        return static_cast<std::int64_t>(std::floor(t2 / unit + 0.5));
    }
    struct Info { std::size_t bar; std::int64_t slot; int num, den; };
    Info info(std::int64_t g) const {
        double gt = static_cast<double>(g) * unit;
        std::size_t bi = barOf(static_cast<std::int64_t>(gt));  // int() truncates toward zero
        const auto& bar = bars[bi];
        auto slot = static_cast<std::int64_t>(ffdiv(gt - static_cast<double>(bar.start), unit));
        return {bi, slot, bar.num, bar.den};
    }

private:
    std::int64_t ppq_;
    double swing_ = 0.5;

    static double parseSwing(const std::string& s) {
        // Python float(): surrounding whitespace allowed; any other text keeps the default.
        std::size_t a = s.find_first_not_of(" \t\n\r\f\v");
        std::size_t b = s.find_last_not_of(" \t\n\r\f\v");
        if (a == std::string::npos) return 0.5;
        std::string t = s.substr(a, b - a + 1);
        char* end = nullptr;
        double v = std::strtod(t.c_str(), &end);
        if (end == t.c_str() || *end != '\0') return 0.5;
        if (t.find_first_of("xX") != std::string::npos) return 0.5;  // no hex floats in Python
        return (v > 0 && v < 1) ? v : 0.5;
    }
};

std::optional<std::vector<int>> levelTable(int num, int den) {
    if (num < 1 || !(den == 1 || den == 2 || den == 4 || den == 8 || den == 16)) return std::nullopt;
    int n = num * 16 / den;
    std::vector<int> splits;
    if (den == 8 && (num == 6 || num == 9 || num == 12)) {
        if (num / 3 > 1) splits.push_back(num / 3);
        splits.push_back(3);
        splits.push_back(2);
    } else {
        if (num == 2) splits = {2};
        else if (num == 3) splits = {3};
        else if (num == 4) splits = {2, 2};
        else if (num != 1) splits = {num};
        int perBeat = 16 / den;
        while (perBeat > 1) { splits.push_back(2); perBeat /= 2; }
    }
    std::vector<int> units{n};
    for (int sp : splits) units.push_back(units.back() / sp);
    std::vector<int> out;
    for (int slot = 0; slot < n; ++slot) {
        int found = -1;
        for (std::size_t k = 0; k < units.size(); ++k) {
            if (units[k] == 0) throw std::runtime_error("metrical level table divides by zero");
            if (slot % units[k] == 0) { found = static_cast<int>(k); break; }
        }
        if (found < 0) throw std::runtime_error("no metrical level for slot");
        out.push_back(found);
    }
    return out;
}

double tickMs(const Doc& d, std::int64_t tick) {
    std::vector<Tempo> ts = d.tempos;
    std::stable_sort(ts.begin(), ts.end(), [](const Tempo& a, const Tempo& b) { return a.tick < b.tick; });
    if (ts.empty()) ts.push_back(Tempo{0, 500000});
    double secs = 0.0;
    std::int64_t prev = 0, micros = ts[0].micros;
    for (const auto& t : ts) {
        if (t.tick >= tick) break;
        secs += static_cast<double>(t.tick - prev) * static_cast<double>(micros) / (1e6 * static_cast<double>(d.ppq));
        prev = t.tick;
        micros = t.micros;
    }
    secs += static_cast<double>(tick - prev) * static_cast<double>(micros) / (1e6 * static_cast<double>(d.ppq));
    return secs * 1000.0;
}

// Bar of meterBars(d, tick + 1) that contains tick (the last bar starting at or before it).
MeterBar barContaining(const Doc& d, std::int64_t tick) {
    auto bars = meterBars(d, tick + 1);
    const MeterBar* found = nullptr;
    for (const auto& b : bars)
        if (b.start <= tick) found = &b;
    if (!found) throw std::runtime_error("no bar contains tick " + std::to_string(tick));
    return *found;
}

std::vector<int> sortedSet(const std::vector<int>& v) {
    std::set<int> s(v.begin(), v.end());
    return {s.begin(), s.end()};
}

}  // namespace

const std::vector<std::string> kAudioIds = {"audio.rms_dbfs", "audio.peak_dbfs", "audio.clipping_ratio",
                                            "audio.crest_factor_db", "audio.silence_fraction",
                                            "audio.transient_density", "audio.spectral_centroid_hz"};

bool isDrumRole(const std::string& role) { return role == "drums" || role == "percussion"; }

double pyRound(double x) { return std::nearbyint(x); }

std::optional<double> lookup(const Values& v, const std::string& id) {
    for (const auto& [k, val] : v)
        if (k == id) return val;
    throw std::runtime_error("metric " + id + " not computed");
}

std::vector<Note> skyline(const std::vector<Note>& notes) {
    std::map<std::int64_t, Note> top;
    for (const auto& n : notes) {
        auto it = top.find(n.start);
        if (it == top.end() || n.pitch > it->second.pitch) top[n.start] = n;
    }
    std::vector<Note> out;
    for (const auto& [k, n] : top) out.push_back(n);
    return out;
}

std::vector<MeterBar> meterBars(const Doc& d, std::int64_t until) {
    auto ms = sortedMeters(d);
    std::vector<MeterBar> out;
    std::int64_t b = 0, start = 0;
    while (start < until) {
        const Meter& m = meterAtStrict(ms, b);
        std::int64_t tpb = fdiv(d.ppq * 4, m.denominator);
        out.push_back({start, tpb, m.numerator});
        start += tpb * m.numerator;
        ++b;
        if (tpb * m.numerator <= 0) throw std::runtime_error("empty bar in meter map");
    }
    return out;
}

Doc docFromJson(const JValue& j) {
    Doc d;
    d.fixture = j.has("fixture") ? j["fixture"].s() : std::string();
    d.ticksPerBeat = j["ticks_per_beat"].i();
    d.ticksPerBar = j["ticks_per_bar"].i();
    d.ppq = j["ppq"].i();
    d.tonic = static_cast<int>(j["key"]["tonic"].i());
    d.scale = j["key"]["scale"].s();
    for (const auto& jt : j["tracks"].arr) {
        Track t;
        t.role = jt["role"].s();
        if (jt.has("channel") && jt["channel"].kind == JValue::Kind::Number) {
            t.hasChannel = true;
            t.channel = static_cast<int>(jt["channel"].i());
        }
        for (const auto& jn : jt["notes"].arr)
            t.notes.push_back({jn["start"].i(), jn["duration"].i(), static_cast<int>(jn["pitch"].i()),
                               static_cast<int>(jn["velocity"].i())});
        d.tracks.push_back(std::move(t));
    }
    for (const auto& js : j["sections"].arr)
        d.sections.push_back({js["start_tick"].i(), js["end_tick"].i(), static_cast<int>(js["start_bar"].i()),
                              static_cast<int>(js["bars"].i()), js["tension"].d()});
    for (const auto& jm : j["meters"].arr)
        d.meters.push_back({static_cast<int>(jm["bar"].i()), static_cast<int>(jm["numerator"].i()),
                            static_cast<int>(jm["denominator"].i())});
    for (const auto& jk : j["key_changes"].arr)
        d.keyChanges.push_back({static_cast<int>(jk["bar"].i()), static_cast<int>(jk["tonic"].i()), jk["scale"].s()});
    for (const auto& [k, v] : j["metadata"].obj) d.metadata.emplace_back(k, v.kind == JValue::Kind::String ? v.str : std::string());
    for (const auto& jt : j["tempos"].arr) d.tempos.push_back({jt["tick"].i(), jt["micros"].i()});
    for (const auto& jc : j["chords"].arr) {
        Chord c{jc["start"].i(), jc["duration"].i(), static_cast<int>(jc["root"].i()), {}};
        for (const auto& p : jc["pitch_classes"].arr) c.pitchClasses.push_back(static_cast<int>(p.i()));
        d.chords.push_back(std::move(c));
    }
    return d;
}

// ---------------------------------------------------------------- MG-258 pitch
Values pitchFamily(const Doc& d) {
    std::vector<const Track*> tracks;
    for (const auto& t : d.tracks)
        if (!isDrumRole(t.role)) tracks.push_back(&t);
    std::vector<Note> notes;
    for (const auto* t : tracks) notes.insert(notes.end(), t->notes.begin(), t->notes.end());
    Values out;
    if (notes.empty())
        return unknowns({"pitch.range_semitones", "pitch.class_entropy_weighted", "pitch.unique_count",
                         "pitch.class_transition_entropy", "pitch.repeated_ratio", "pitch.register_shift_jsd"});
    int lo = notes[0].pitch, hi = notes[0].pitch;
    std::set<int> uniq;
    std::map<std::int64_t, double> w;
    for (const auto& n : notes) {
        lo = std::min(lo, n.pitch);
        hi = std::max(hi, n.pitch);
        uniq.insert(n.pitch);
        w[pmod(n.pitch, 12)] += static_cast<double>(n.duration);
    }
    put(out, "pitch.range_semitones", static_cast<double>(hi - lo));
    put(out, "pitch.class_entropy_weighted", entropyOf(w));
    put(out, "pitch.unique_count", static_cast<double>(uniq.size()));
    std::vector<std::pair<int, int>> pairs;
    for (const auto* t : tracks) {
        auto line = skyline(t->notes);
        for (std::size_t k = 1; k < line.size(); ++k) pairs.emplace_back(line[k - 1].pitch, line[k].pitch);
    }
    if (!pairs.empty()) {
        std::vector<std::pair<std::int64_t, std::int64_t>> pcs;
        std::size_t same = 0;
        for (const auto& [a, b] : pairs) {
            pcs.emplace_back(pmod(a, 12), pmod(b, 12));
            if (a == b) ++same;
        }
        put(out, "pitch.class_transition_entropy", condEntropy(pcs));
        put(out, "pitch.repeated_ratio", static_cast<double>(same) / static_cast<double>(pairs.size()));
    } else {
        put(out, "pitch.class_transition_entropy", std::nullopt);
        put(out, "pitch.repeated_ratio", std::nullopt);
    }
    std::vector<std::map<int, double>> hists;
    for (const auto& s : d.sections) {
        std::map<int, double> h;
        double sum = 0;
        for (const auto& n : notes)
            if (s.startTick <= n.start && n.start < s.endTick) {
                h[static_cast<int>(fdiv(n.pitch, 12))] += static_cast<double>(n.duration);
                sum += static_cast<double>(n.duration);
            }
        if (sum > 0) hists.push_back(std::move(h));
    }
    if (hists.size() >= 2) {
        double s = 0;
        for (std::size_t k = 1; k < hists.size(); ++k) s += jsd(hists[k - 1], hists[k]);
        put(out, "pitch.register_shift_jsd", s / static_cast<double>(hists.size() - 1));
    } else {
        put(out, "pitch.register_shift_jsd", std::nullopt);
    }
    return out;
}

// ---------------------------------------------------------------- MG-259 interval
namespace {
std::size_t longestRepeat(const std::vector<int>& seq) {
    auto exists = [&](std::size_t L) {
        std::map<std::vector<int>, std::size_t> first;
        for (std::size_t i = 0; i + L <= seq.size(); ++i) {
            std::vector<int> g(seq.begin() + static_cast<std::ptrdiff_t>(i), seq.begin() + static_cast<std::ptrdiff_t>(i + L));
            auto it = first.find(g);
            if (it != first.end()) {
                if (i - it->second >= L) return true;
            } else {
                first.emplace(std::move(g), i);
            }
        }
        return false;
    };
    std::size_t lo = 0, hi = seq.size() / 2;
    while (lo < hi) {
        std::size_t mid = (lo + hi + 1) / 2;
        if (exists(mid)) lo = mid; else hi = mid - 1;
    }
    return lo;
}
}  // namespace

Values intervalFamily(const Doc& d) {
    auto line = melodyLine(d);
    std::vector<int> iv;
    for (std::size_t k = 1; k < line.size(); ++k) iv.push_back(line[k].pitch - line[k - 1].pitch);
    Values out;
    if (!iv.empty()) {
        double s = 0;
        std::size_t leaps = 0;
        for (int x : iv) { s += std::abs(x); if (std::abs(x) >= 5) ++leaps; }
        put(out, "interval.mean_abs", s / static_cast<double>(iv.size()));
        put(out, "interval.leap_ratio", static_cast<double>(leaps) / static_cast<double>(iv.size()));
    } else {
        put(out, "interval.mean_abs", std::nullopt);
        put(out, "interval.leap_ratio", std::nullopt);
    }
    std::vector<int> dir;
    for (int x : iv)
        if (x != 0) dir.push_back(x > 0 ? 1 : -1);
    if (dir.size() >= 2) {
        std::size_t rev = 0;
        for (std::size_t k = 1; k < dir.size(); ++k) if (dir[k] != dir[k - 1]) ++rev;
        put(out, "interval.contour_reversal_rate", static_cast<double>(rev) / static_cast<double>(dir.size() - 1));
    } else {
        put(out, "interval.contour_reversal_rate", std::nullopt);
    }
    if (iv.size() >= 2) {
        std::vector<int> head(iv.begin(), iv.begin() + static_cast<std::ptrdiff_t>(std::min<std::size_t>(iv.size(), 4096)));
        put(out, "interval.longest_repeat", static_cast<double>(longestRepeat(head)));
    } else {
        put(out, "interval.longest_repeat", std::nullopt);
    }
    std::size_t leaps = 0, filled = 0;
    for (std::size_t k = 0; k + 1 < iv.size(); ++k) {
        if (std::abs(iv[k]) < 5) continue;
        ++leaps;
        int s = iv[k] > 0 ? 1 : -1;
        int cum = 0;
        for (std::size_t m = k + 1; m < std::min(iv.size(), k + 4); ++m) {
            cum -= s * iv[m];
            if (2 * cum >= std::abs(iv[k])) { ++filled; break; }
        }
    }
    put(out, "interval.gap_fill", leaps ? std::optional<double>(static_cast<double>(filled) / static_cast<double>(leaps)) : std::nullopt);
    if (iv.size() >= 2) {
        std::vector<std::pair<int, int>> pairs;
        for (std::size_t k = 1; k < iv.size(); ++k)
            pairs.emplace_back(std::clamp(iv[k - 1], -12, 12), std::clamp(iv[k], -12, 12));
        put(out, "interval.transition_entropy", condEntropy(pairs));
    } else {
        put(out, "interval.transition_entropy", std::nullopt);
    }
    return out;
}

// ---------------------------------------------------------------- MG-260 harmony.ext
Values harmonicFamily(const Doc& d) {
    const char* ids[] = {"harmony.chord_tone_duration", "harmony.accented_nct_resolution", "harmony.change_rate",
                         "harmony.common_tone_retention", "harmony.progression_entropy", "harmony.cadence_coverage"};
    Values out = unknowns({ids[0], ids[1], ids[2], ids[3], ids[4], ids[5]});
    if (d.chords.empty()) return out;
    double tot = 0, ct = 0;
    for (const auto& t : d.tracks) {
        if (isDrumRole(t.role)) continue;
        for (const auto& n : t.notes)
            for (const auto& ch : d.chords) {
                std::int64_t a = std::max(n.start, ch.start), b = std::min(n.start + n.duration, ch.start + ch.duration);
                if (b > a) {
                    tot += static_cast<double>(b - a);
                    if (isChordTone(n.pitch, ch)) ct += static_cast<double>(b - a);
                }
            }
    }
    put(out, ids[0], tot > 0 ? std::optional<double>(ct / tot) : std::nullopt);

    auto line = melodyLine(d);
    std::int64_t beat = d.ticksPerBeat;
    std::size_t ncts = 0, res = 0;
    for (std::size_t k = 1; k < line.size(); ++k) {
        const Note& x = line[k - 1];
        const Note& y = line[k];
        if (pmod(x.start, beat) != 0) continue;
        const Chord* ch = chordAt(d, x.start);
        if (!ch || isChordTone(x.pitch, *ch)) continue;
        ++ncts;
        const Chord* ny = chordAt(d, y.start);
        int step = std::abs(y.pitch - x.pitch);
        if (step >= 1 && step <= 2 && ny && isChordTone(y.pitch, *ny)) ++res;
    }
    put(out, ids[1], ncts ? std::optional<double>(static_cast<double>(res) / static_cast<double>(ncts)) : std::nullopt);

    struct Merged { std::pair<std::int64_t, std::vector<int>> key; std::int64_t start, end; };
    std::vector<const Chord*> sorted;
    for (const auto& c : d.chords)
        if (c.duration > 0) sorted.push_back(&c);
    std::stable_sort(sorted.begin(), sorted.end(), [](const Chord* a, const Chord* b) { return a->start < b->start; });
    std::vector<Merged> merged;
    for (const auto* ch : sorted) {
        std::vector<int> pcs;
        for (int p : ch->pitchClasses) pcs.push_back(static_cast<int>(pmod(p, 12)));
        auto key = std::make_pair(pmod(ch->root, 12), sortedSet(pcs));
        std::int64_t end = ch->start + ch->duration;
        if (!merged.empty() && merged.back().key == key) merged.back().end = std::max(merged.back().end, end);
        else merged.push_back({key, ch->start, end});
    }
    if (merged.empty()) throw std::runtime_error("harmony: no chord with a positive duration");
    std::int64_t bar = d.ticksPerBar;
    std::int64_t first = merged[0].start, last = merged[0].end;
    for (const auto& m : merged) last = std::max(last, m.end);
    put(out, ids[2], static_cast<double>(merged.size() - 1) / (static_cast<double>(last - first) / static_cast<double>(bar)));
    if (merged.size() < 2) return out;
    std::vector<double> shares;
    std::map<std::int64_t, double> motions;
    for (std::size_t k = 1; k < merged.size(); ++k) {
        const auto& a = merged[k - 1].key.second;
        const auto& b = merged[k].key.second;
        if (!a.empty() && !b.empty()) {
            std::size_t inter = 0;
            for (int x : a) if (std::find(b.begin(), b.end(), x) != b.end()) ++inter;
            shares.push_back(static_cast<double>(inter) / static_cast<double>(std::min(a.size(), b.size())));
        }
        motions[pmod(merged[k].key.first - merged[k - 1].key.first, 12)] += 1;
    }
    if (!shares.empty()) {
        double s = 0;
        for (double x : shares) s += x;
        put(out, ids[3], s / static_cast<double>(shares.size()));
    }
    put(out, ids[4], entropyOf(motions));
    std::size_t ends = 0, cad = 0;
    for (std::int64_t t = first + 4 * bar; t <= last; t += 4 * bar) {
        std::ptrdiff_t lastBefore = -1;
        for (std::size_t i = 0; i < merged.size(); ++i)
            if (merged[i].start < t) lastBefore = static_cast<std::ptrdiff_t>(i);
        if (lastBefore > 0) {
            auto i = static_cast<std::size_t>(lastBefore);
            ++ends;
            std::int64_t d1 = pmod(merged[i - 1].key.first - d.tonic, 12), d2 = pmod(merged[i].key.first - d.tonic, 12);
            bool isCad = (d1 == 7 && d2 == 0) || (d1 == 5 && d2 == 0) || (d1 == 7 && d2 == 9) || (d1 == 7 && d2 == 8) || d2 == 7;
            if (isCad) ++cad;
        }
    }
    put(out, ids[5], ends ? std::optional<double>(static_cast<double>(cad) / static_cast<double>(ends)) : std::nullopt);
    return out;
}

// ---------------------------------------------------------------- MG-261 voice
namespace {
int pcDist(int x, int y) {
    int k = static_cast<int>(pmod(std::abs(x - y), 12));
    return std::min(k, 12 - k);
}

std::optional<double> bruteAssignment(const std::vector<int>& a0, const std::vector<int>& b0) {
    std::vector<int> a, b;
    for (int x : a0) a.push_back(static_cast<int>(pmod(x, 12)));
    for (int x : b0) b.push_back(static_cast<int>(pmod(x, 12)));
    a = sortedSet(a);
    b = sortedSet(b);
    if (a.empty() || b.empty()) return std::nullopt;
    if (a.size() > b.size()) std::swap(a, b);
    std::optional<int> best;
    std::vector<int> image;
    std::vector<bool> used(b.size(), false);
    std::function<void()> rec = [&]() {
        if (image.size() == a.size()) {
            int cost = 0;
            for (std::size_t k = 0; k < a.size(); ++k) cost += pcDist(a[k], image[k]);
            for (int y : b) {
                if (std::find(image.begin(), image.end(), y) != image.end()) continue;
                int mn = 1 << 30;
                for (int x : a) mn = std::min(mn, pcDist(x, y));
                cost += mn;
            }
            best = best ? std::min(*best, cost) : cost;
            return;
        }
        for (std::size_t k = 0; k < b.size(); ++k) {
            if (used[k]) continue;
            used[k] = true;
            image.push_back(b[k]);
            rec();
            image.pop_back();
            used[k] = false;
        }
    };
    rec();
    return static_cast<double>(*best);
}

std::vector<std::vector<int>> soundingAll(std::vector<Note> pool, const std::vector<std::int64_t>& onsets) {
    std::stable_sort(pool.begin(), pool.end(), [](const Note& a, const Note& b) { return a.start < b.start; });
    std::vector<std::vector<int>> res;
    std::vector<Note> active;
    std::size_t k = 0;
    for (std::int64_t t : onsets) {
        while (k < pool.size() && pool[k].start <= t) active.push_back(pool[k++]);
        std::vector<Note> keep;
        for (const auto& n : active)
            if (n.start + n.duration > t) keep.push_back(n);
        active = std::move(keep);
        std::vector<int> ps;
        for (const auto& n : active) ps.push_back(n.pitch);
        res.push_back(sortedSet(ps));
    }
    return res;
}

std::size_t distinctPcs(const std::vector<int>& v) {
    std::set<std::int64_t> s;
    for (int p : v) s.insert(pmod(p, 12));
    return s.size();
}
}  // namespace

Values voiceFamily(const Doc& d) {
    const char* ids[] = {"voice.assignment_cost", "voice.outer_contrary_motion", "voice.crossing_rate",
                         "voice.spacing_wide_rate", "voice.unresolved_tendency", "voice.parallel_perfect_rate"};
    Values out = unknowns({ids[0], ids[1], ids[2], ids[3], ids[4], ids[5]});
    std::vector<const Track*> tracks;
    for (const auto& t : d.tracks)
        if (!isDrumRole(t.role)) tracks.push_back(&t);
    std::vector<Note> notes;
    for (const auto* t : tracks)
        for (const auto& n : t->notes)
            if (n.duration > 0) notes.push_back(n);
    std::set<std::int64_t> onsetSet;
    for (const auto& n : notes) onsetSet.insert(n.start);
    std::vector<std::int64_t> onsets(onsetSet.begin(), onsetSet.end());
    auto sons = soundingAll(notes, onsets);
    std::vector<std::pair<std::vector<int>, std::vector<int>>> trans;
    for (std::size_t k = 1; k < sons.size(); ++k)
        if (sons[k - 1] != sons[k]) trans.emplace_back(sons[k - 1], sons[k]);
    std::vector<double> costs;
    for (const auto& [x, y] : trans)
        if (distinctPcs(x) >= 2 && distinctPcs(y) >= 2) costs.push_back(*bruteAssignment(x, y));
    if (!costs.empty()) {
        double s = 0;
        for (double c : costs) s += c;
        put(out, ids[0], s / static_cast<double>(costs.size()));
    }
    std::size_t moving = 0, contrary = 0;
    for (const auto& [x, y] : trans) {
        if (x.size() >= 2 && y.size() >= 2) {
            int db = y.front() - x.front(), ds = y.back() - x.back();
            if (db && ds) {
                ++moving;
                if ((db > 0) != (ds > 0)) ++contrary;
            }
        }
    }
    if (moving) put(out, ids[1], static_cast<double>(contrary) / static_cast<double>(moving));
    struct Part { int median; std::vector<std::vector<int>> sons; };
    std::vector<Part> parts;
    for (const auto* t : tracks) {
        std::vector<int> ps;
        std::vector<Note> pool;
        for (const auto& n : t->notes)
            if (n.duration > 0) { ps.push_back(n.pitch); pool.push_back(n); }
        if (ps.empty()) continue;
        std::sort(ps.begin(), ps.end());
        parts.push_back({ps[(ps.size() - 1) / 2], soundingAll(pool, onsets)});
    }
    std::size_t obs = 0, cross = 0;
    for (std::size_t i = 0; i < parts.size(); ++i)
        for (std::size_t j = 0; j < parts.size(); ++j) {
            if (parts[i].median >= parts[j].median) continue;
            for (std::size_t k = 0; k < parts[i].sons.size() && k < parts[j].sons.size(); ++k) {
                const auto& sl = parts[i].sons[k];
                const auto& sh = parts[j].sons[k];
                if (!sl.empty() && !sh.empty()) {
                    ++obs;
                    if (sl.back() > sh.front()) ++cross;
                }
            }
        }
    if (obs) put(out, ids[2], static_cast<double>(cross) / static_cast<double>(obs));
    std::size_t big = 0, wide = 0;
    for (const auto& s : sons) {
        if (s.size() < 3) continue;
        ++big;
        bool any = false;
        for (std::size_t k = 2; k < s.size(); ++k)
            if (s[k] - s[k - 1] > 12) any = true;
        if (any) ++wide;
    }
    if (big) put(out, ids[3], static_cast<double>(wide) / static_cast<double>(big));
    std::size_t tend = 0, unres = 0;
    for (const auto* t : tracks) {
        auto line = skyline(t->notes);
        for (std::size_t k = 1; k < line.size(); ++k) {
            const Note& x = line[k - 1];
            int step = line[k].pitch - x.pitch;
            if (pmod(x.pitch, 12) == pmod(d.tonic + 11, 12)) {
                ++tend;
                if (step != 1) ++unres;
                continue;
            }
            const Chord* ch = chordAt(d, x.start);
            if (!ch) continue;
            std::int64_t r = pmod(ch->root, 12);
            std::set<std::int64_t> pcs;
            for (int p : ch->pitchClasses) pcs.insert(pmod(p, 12));
            if (pcs.count(pmod(r + 4, 12)) && pcs.count(pmod(r + 7, 12)) && pcs.count(pmod(r + 10, 12)) &&
                pmod(x.pitch, 12) == pmod(r + 10, 12)) {
                ++tend;
                if (step != -1 && step != -2) ++unres;
            }
        }
    }
    if (tend) put(out, ids[4], static_cast<double>(unres) / static_cast<double>(tend));
    std::size_t pairs = 0, par = 0;
    for (const auto& [x, y] : trans) {
        if (x.size() != y.size() || x.size() < 2) continue;
        for (std::size_t i = 0; i < x.size(); ++i)
            for (std::size_t j = i + 1; j < x.size(); ++j) {
                int mi = y[i] - x[i], mj = y[j] - x[j];
                if (!mi || !mj) continue;
                ++pairs;
                std::int64_t ia = pmod(x[j] - x[i], 12), ib = pmod(y[j] - y[i], 12);
                if ((mi > 0) == (mj > 0) && ia == ib && (ia == 0 || ia == 7)) ++par;
            }
    }
    if (pairs) put(out, ids[5], static_cast<double>(par) / static_cast<double>(pairs));
    return out;
}

// ---------------------------------------------------------------- MG-262 tension
Values tensionFamily(const Doc& d) {
    const char* ids[] = {"tension.pc_dispersion", "tension.centroid_motion", "tension.key_distance",
                         "tension.curve_correlation", "tension.resolution_lag"};
    Values out = unknowns({ids[0], ids[1], ids[2], ids[3], ids[4]});
    auto ms = sortedMeters(d);
    auto notes = pitchedNotes(d, true);
    if (notes.empty()) return out;
    std::int64_t lastEnd = notes[0].start + notes[0].duration;
    for (const auto& n : notes) lastEnd = std::max(lastEnd, n.start + n.duration);
    auto meter = [&](std::int64_t b) -> const Meter& {
        const Meter* cur = &ms[0];
        for (const auto& m : ms)
            if (m.bar <= b) cur = &m;
        return *cur;
    };
    std::vector<KeyChange> kcs = d.keyChanges;
    std::stable_sort(kcs.begin(), kcs.end(), [](const KeyChange& a, const KeyChange& b) { return a.bar < b.bar; });
    auto keyAt = [&](std::int64_t b) {
        std::pair<int, std::string> k{d.tonic, d.scale};
        for (const auto& kc : kcs)
            if (kc.bar <= b) k = {kc.tonic, kc.scale};
        return k;
    };
    auto point = [](std::int64_t pc) {
        double a = 2 * kPi * static_cast<double>(pmod(7 * pc, 12)) / 12;
        return std::make_pair(std::cos(a), std::sin(a));
    };
    static const std::set<std::string> minorType = {"minor", "aeolian", "harmonic_minor", "melodic_minor", "dorian", "phrygian", "locrian"};
    struct Win { std::int64_t bar; double cx, cy, disp, kd, tension; };
    std::vector<Win> windows;
    std::int64_t b = 0, start = 0;
    while (start < lastEnd) {
        const Meter& m = meter(b);
        std::int64_t end = start + fdiv(d.ppq * 4, m.denominator) * m.numerator;
        std::vector<std::pair<std::int64_t, double>> w;  // insertion order
        for (const auto& n : notes) {
            std::int64_t ov = std::min(end, n.start + n.duration) - std::max(start, n.start);
            if (ov > 0) {
                std::int64_t pc = pmod(n.pitch, 12);
                auto it = std::find_if(w.begin(), w.end(), [&](const auto& e) { return e.first == pc; });
                if (it == w.end()) w.emplace_back(pc, static_cast<double>(ov));
                else it->second += static_cast<double>(ov);
            }
        }
        double tot = 0;
        for (const auto& [pc, v] : w) tot += v;
        if (tot > 0) {
            double sx = 0, sy = 0;
            for (const auto& [pc, v] : w) sx += v * point(pc).first;
            for (const auto& [pc, v] : w) sy += v * point(pc).second;
            double cx = sx / tot, cy = sy / tot;
            auto [tonic, scale] = keyAt(b);
            int third = minorType.count(scale) ? 3 : 4;
            std::pair<double, double> tri[3] = {point(pmod(tonic, 12)), point(pmod(tonic + third, 12)), point(pmod(tonic + 7, 12))};
            double kx = (tri[0].first + tri[1].first + tri[2].first) / 3;
            double ky = (tri[0].second + tri[1].second + tri[2].second) / 3;
            double disp = 1 - std::hypot(cx, cy);
            double kd = std::hypot(cx - kx, cy - ky);
            windows.push_back({b, cx, cy, disp, kd, (kd / 2 + disp) / 2});
        }
        ++b;
        if (end <= start) throw std::runtime_error("tension: empty bar in meter map");
        start = end;
    }
    double sd = 0, sk = 0;
    for (const auto& w : windows) { sd += w.disp; sk += w.kd; }
    put(out, ids[0], sd / static_cast<double>(windows.size()));
    put(out, ids[2], sk / static_cast<double>(windows.size()));
    if (windows.size() >= 2) {
        double s = 0;
        for (std::size_t k = 1; k < windows.size(); ++k)
            s += std::hypot(windows[k - 1].cx - windows[k].cx, windows[k - 1].cy - windows[k].cy);
        put(out, ids[1], s / static_cast<double>(windows.size() - 1));
    }
    std::vector<double> planned, measured, lags;
    for (const auto& sec : d.sections) {
        std::int64_t lo = sec.startBar, hi = static_cast<std::int64_t>(sec.startBar) + sec.bars;
        std::vector<const Win*> ws;
        for (const auto& w : windows)
            if (lo <= w.bar && w.bar < hi) ws.push_back(&w);
        if (ws.empty()) continue;
        planned.push_back(sec.tension);
        double s = 0;
        for (const auto* w : ws) s += w->tension;
        measured.push_back(s / static_cast<double>(ws.size()));
        if (ws.size() < 2) continue;
        std::vector<double> ts;
        for (const auto* w : ws) ts.push_back(w->tension);
        double peak = *std::max_element(ts.begin(), ts.end());
        auto p = static_cast<std::size_t>(std::find(ts.begin(), ts.end(), peak) - ts.begin());
        double mn = *std::min_element(ts.begin(), ts.end());
        if (peak - mn <= 1e-12) continue;
        double thr = peak - 0.5 * (peak - mn);
        std::optional<std::int64_t> lag;
        for (std::size_t i = p + 1; i < ws.size(); ++i)
            if (ts[i] <= thr + 1e-12) { lag = ws[i]->bar - ws[p]->bar; break; }
        lags.push_back(static_cast<double>(lag ? *lag : hi - ws[p]->bar));
    }
    if (planned.size() >= 3) {
        double mp = 0, mm = 0;
        for (double x : planned) mp += x;
        for (double x : measured) mm += x;
        mp /= static_cast<double>(planned.size());
        mm /= static_cast<double>(measured.size());
        double sxy = 0, sxx = 0, syy = 0;
        for (std::size_t k = 0; k < planned.size(); ++k) sxy += (planned[k] - mp) * (measured[k] - mm);
        for (double x : planned) sxx += (x - mp) * (x - mp);
        for (double y : measured) syy += (y - mm) * (y - mm);
        if (sxx > 1e-12 && syy > 1e-12) put(out, ids[3], sxy / std::sqrt(sxx * syy));
    }
    if (!lags.empty()) {
        double s = 0;
        for (double x : lags) s += x;
        put(out, ids[4], s / static_cast<double>(lags.size()));
    }
    return out;
}

// ---------------------------------------------------------------- MG-263 rhythm.ext
Values rhythmFamily(const Doc& d) {
    const char* ids[] = {"rhythm.onset_entropy", "rhythm.ioi_median", "rhythm.duration_entropy", "rhythm.lhl_syncopation",
                         "rhythm.pattern_similarity", "rhythm.metric_accent_alignment"};
    Values out = unknowns({ids[0], ids[1], ids[2], ids[3], ids[4], ids[5]});
    std::vector<std::vector<Note>> tracks;
    std::vector<Note> all;
    for (const auto& t : d.tracks) {
        std::vector<Note> ns;
        for (const auto& n : t.notes)
            if (n.duration > 0) ns.push_back(n);
        all.insert(all.end(), ns.begin(), ns.end());
        tracks.push_back(std::move(ns));
    }
    if (all.empty()) return out;
    Grid g(d, all);
    std::map<std::pair<int, int>, std::vector<int>> lvCache;
    auto level = [&](std::int64_t gg) {
        auto inf = g.info(gg);
        auto key = std::make_pair(inf.num, inf.den);
        auto it = lvCache.find(key);
        if (it == lvCache.end()) {
            auto tab = levelTable(inf.num, inf.den);
            if (!tab) throw std::runtime_error("rhythm: unsupported meter");
            it = lvCache.emplace(key, *tab).first;
        }
        if (inf.slot < 0 || static_cast<std::size_t>(inf.slot) >= it->second.size()) throw std::runtime_error("rhythm: slot outside bar");
        return it->second[static_cast<std::size_t>(inf.slot)];
    };
    std::map<std::int64_t, double> onsetVel;
    for (const auto& n : all) onsetVel[g.grid(n.start)] += n.velocity;
    std::vector<std::int64_t> gs;
    for (const auto& [k, v] : onsetVel) gs.push_back(k);
    std::map<std::tuple<int, int, std::int64_t>, double> hist;
    for (auto gg : gs) {
        auto inf = g.info(gg);
        hist[{inf.num, inf.den, inf.slot}] += 1;
    }
    put(out, ids[0], entropyOf(hist));
    if (gs.size() >= 2) {
        std::vector<std::int64_t> iv;
        for (std::size_t k = 1; k < gs.size(); ++k) iv.push_back(gs[k] - gs[k - 1]);
        std::sort(iv.begin(), iv.end());
        std::size_t k = iv.size();
        double med = (k % 2) ? static_cast<double>(iv[k / 2]) : static_cast<double>(iv[k / 2 - 1] + iv[k / 2]) / 2;
        put(out, ids[1], med / 4);
    }
    std::map<std::int64_t, double> durs;
    for (const auto& n : all) {
        auto q = static_cast<std::int64_t>(std::floor(static_cast<double>(n.duration) / g.unit + 0.5));
        durs[std::min<std::int64_t>(64, std::max<std::int64_t>(1, q))] += 1;
    }
    put(out, ids[2], entropyOf(durs));
    double total = 0;
    std::size_t pairs = 0;
    for (const auto& t : tracks) {
        std::set<std::int64_t> tgs;
        for (const auto& n : t) tgs.insert(g.grid(n.start));
        std::vector<std::int64_t> tg(tgs.begin(), tgs.end());
        for (std::size_t k = 1; k < tg.size(); ++k) {
            std::int64_t a = tg[k - 1], b2 = tg[k];
            ++pairs;
            std::optional<int> mx;
            if (b2 - a <= 128) {
                for (std::int64_t x = a + 1; x < b2; ++x) {
                    int v = -level(x);
                    mx = mx ? std::max(*mx, v) : v;
                }
            } else {
                mx = 0;
            }
            if (mx && *mx > -level(a)) total += *mx - (-level(a));
        }
    }
    if (pairs) put(out, ids[3], total / static_cast<double>(pairs));
    std::map<std::size_t, std::set<std::int64_t>> perBar;
    for (auto gg : gs) {
        auto inf = g.info(gg);
        perBar[inf.bar].insert(inf.slot);
    }
    std::vector<std::size_t> keep;
    for (const auto& [k, v] : perBar)
        if (keep.size() < 256) keep.push_back(k);
    std::vector<double> sims;
    for (std::size_t i = 0; i < keep.size(); ++i)
        for (std::size_t j = i + 1; j < keep.size(); ++j) {
            int ni = g.bars[keep[i]].num * 16 / g.bars[keep[i]].den;
            int nj = g.bars[keep[j]].num * 16 / g.bars[keep[j]].den;
            if (ni != nj) continue;
            const auto& A = perBar[keep[i]];
            const auto& B = perBar[keep[j]];
            std::size_t sym = 0;
            for (auto x : A) if (!B.count(x)) ++sym;
            for (auto x : B) if (!A.count(x)) ++sym;
            sims.push_back(1 - static_cast<double>(sym) / ni);
        }
    if (!sims.empty()) {
        double s = 0;
        for (double x : sims) s += x;
        put(out, ids[4], s / static_cast<double>(sims.size()));
    }
    if (gs.size() >= 3) {
        std::vector<double> acc, st;
        for (auto gg : gs) { acc.push_back(onsetVel[gg]); st.push_back(-level(gg)); }
        double ma = 0, ms2 = 0;
        for (double x : acc) ma += x;
        for (double x : st) ms2 += x;
        ma /= static_cast<double>(acc.size());
        ms2 /= static_cast<double>(st.size());
        double sxy = 0, sxx = 0, syy = 0;
        for (std::size_t k = 0; k < acc.size(); ++k) sxy += (acc[k] - ma) * (st[k] - ms2);
        for (double x : acc) sxx += (x - ma) * (x - ma);
        for (double y : st) syy += (y - ms2) * (y - ms2);
        if (sxx > 1e-12 && syy > 1e-12) put(out, ids[5], sxy / std::sqrt(sxx * syy));
    }
    return out;
}

// ---------------------------------------------------------------- MG-264 groove
Values grooveFamily(const Doc& d) {
    const char* ids[] = {"groove.kick_bass_alignment", "groove.complementary_coverage", "groove.accent_agreement",
                         "groove.onset_collision_density", "groove.timing_deviation"};
    Values out = unknowns({ids[0], ids[1], ids[2], ids[3], ids[4]});
    std::int64_t tol = fdiv(d.ppq, 8);
    std::vector<const Track*> parts;
    for (const auto& t : d.tracks)
        if (std::any_of(t.notes.begin(), t.notes.end(), [](const Note& n) { return n.duration > 0; })) parts.push_back(&t);
    if (parts.empty()) return out;
    auto isDrum = [](const Track* t) { return isDrumRole(t->role) || (t->hasChannel && t->channel == 9); };
    std::set<std::int64_t> kickSet, bassSet;
    for (const auto* t : parts)
        for (const auto& n : t->notes) {
            if (n.duration <= 0) continue;
            if (isDrum(t) && (n.pitch == 35 || n.pitch == 36)) kickSet.insert(n.start);
            if (t->role == "bass") bassSet.insert(n.start);
        }
    if (!kickSet.empty() && !bassSet.empty()) {
        std::size_t mk = 0, mb = 0;
        for (auto k : kickSet)
            if (std::any_of(bassSet.begin(), bassSet.end(), [&](std::int64_t b) { return std::llabs(k - b) <= tol; })) ++mk;
        for (auto b : bassSet)
            if (std::any_of(kickSet.begin(), kickSet.end(), [&](std::int64_t k) { return std::llabs(k - b) <= tol; })) ++mb;
        put(out, ids[0], static_cast<double>(mk + mb) / static_cast<double>(kickSet.size() + bassSet.size()));
    }
    if (parts.size() < 2) return out;
    std::vector<Note> all;
    for (const auto& t : d.tracks)
        for (const auto& n : t.notes)
            if (n.duration > 0) all.push_back(n);
    Grid g(d, all);
    std::vector<std::set<std::int64_t>> slots;
    std::set<std::int64_t> uni;
    std::size_t busiest = 0;
    for (const auto* t : parts) {
        std::set<std::int64_t> s;
        for (const auto& n : t->notes)
            if (n.duration > 0) s.insert(g.grid(n.start));
        busiest = std::max(busiest, s.size());
        uni.insert(s.begin(), s.end());
        slots.push_back(std::move(s));
    }
    std::size_t lastBar = 0;
    for (auto x : uni) lastBar = std::max(lastBar, g.info(x).bar);
    std::int64_t universe = 0;
    for (std::size_t k = 0; k <= lastBar && k < g.bars.size(); ++k) universe += g.bars[k].num * 16 / g.bars[k].den;
    if (universe - static_cast<std::int64_t>(busiest) > 0)
        put(out, ids[1], static_cast<double>(uni.size() - busiest) / static_cast<double>(universe - static_cast<std::int64_t>(busiest)));
    std::size_t coll = 0;
    for (auto x : uni) {
        std::size_t c = 0;
        for (const auto& s : slots) if (s.count(x)) ++c;
        if (c >= 2) ++coll;
    }
    put(out, ids[3], static_cast<double>(coll) / static_cast<double>(uni.size()));
    using PKey = std::tuple<int, int, std::int64_t>;
    std::vector<std::map<PKey, double>> profiles;
    for (const auto* t : parts) {
        std::map<std::int64_t, int> loud;
        for (const auto& n : t->notes)
            if (n.duration > 0) {
                auto gg = g.grid(n.start);
                auto it = loud.find(gg);
                loud[gg] = std::max(it == loud.end() ? 0 : it->second, n.velocity);
            }
        std::map<PKey, std::vector<double>> acc;
        for (const auto& [gg, v] : loud) {
            auto inf = g.info(gg);
            acc[{inf.num, inf.den, inf.slot}].push_back(v);
        }
        std::map<PKey, double> prof;
        for (const auto& [k, v] : acc) {
            double s = 0;
            for (double x : v) s += x;
            prof[k] = s / static_cast<double>(v.size());
        }
        profiles.push_back(std::move(prof));
    }
    std::vector<double> rs;
    for (std::size_t i = 0; i < profiles.size(); ++i)
        for (std::size_t j = i + 1; j < profiles.size(); ++j) {
            std::vector<double> xs, ys;
            for (const auto& [k, v] : profiles[i]) {
                auto it = profiles[j].find(k);
                if (it != profiles[j].end()) { xs.push_back(v); ys.push_back(it->second); }
            }
            if (xs.size() >= 3) {
                auto r = pearson(xs, ys);
                if (r) rs.push_back(*r);
            }
        }
    if (!rs.empty()) {
        double s = 0;
        for (double x : rs) s += x;
        put(out, ids[2], s / static_cast<double>(rs.size()));
    }
    std::vector<std::vector<std::int64_t>> ons;
    for (const auto* t : parts) {
        std::set<std::int64_t> s;
        for (const auto& n : t->notes)
            if (n.duration > 0) s.insert(n.start);
        ons.emplace_back(s.begin(), s.end());
    }
    std::vector<double> devs;
    for (std::size_t i = 0; i < ons.size(); ++i)
        for (std::size_t j = i + 1; j < ons.size(); ++j)
            for (auto a : ons[i]) {
                std::optional<std::int64_t> best;
                auto k = static_cast<std::size_t>(std::lower_bound(ons[j].begin(), ons[j].end(), a) - ons[j].begin());
                std::size_t lo = k > 0 ? k - 1 : 0;
                for (std::size_t c = lo; c < std::min(k + 1, ons[j].size()); ++c) {
                    std::int64_t b = ons[j][c];
                    if (std::llabs(b - a) <= tol && (!best || std::llabs(b - a) < std::llabs(*best - a))) best = b;
                }
                if (best) devs.push_back(std::fabs(tickMs(d, a) - tickMs(d, *best)));
            }
    if (!devs.empty()) {
        double s = 0;
        for (double x : devs) s += x;
        put(out, ids[4], s / static_cast<double>(devs.size()));
    }
    return out;
}

// ---------------------------------------------------------------- MG-265 texture
Values textureFamily(const Doc& d) {
    const char* ids[] = {"texture.polyphony_mean", "texture.polyphony_variance", "texture.empty_beat_rate",
                         "texture.sustained_overlap", "texture.register_occupancy", "texture.active_track_variance",
                         "texture.density_arc"};
    Values out = unknowns({ids[0], ids[1], ids[2], ids[3], ids[4], ids[5], ids[6]});
    std::vector<Note> pitched;
    for (const auto& n : pitchedNotes(d, true))
        if (n.pitch >= 0 && n.pitch <= 127) pitched.push_back(n);
    if (!pitched.empty()) {
        std::set<std::int64_t> cutSet;
        for (const auto& n : pitched) { cutSet.insert(n.start); cutSet.insert(n.start + n.duration); }
        std::vector<std::int64_t> cuts(cutSet.begin(), cutSet.end());
        struct Seg { double len; double count; double regs; };
        std::vector<Seg> segs;
        for (std::size_t k = 1; k < cuts.size(); ++k) {
            std::int64_t a = cuts[k - 1], b = cuts[k];
            std::set<int> ps, regs;
            for (const auto& n : pitched)
                if (n.start <= a && a < n.start + n.duration) ps.insert(n.pitch);
            for (int p : ps) regs.insert(static_cast<int>(fdiv(p, 12)));
            if (!ps.empty()) segs.push_back({static_cast<double>(b - a), static_cast<double>(ps.size()), static_cast<double>(regs.size())});
        }
        double tot = 0, sm = 0, sr = 0;
        for (const auto& s : segs) { tot += s.len; sm += s.len * s.count; sr += s.len * s.regs; }
        double mean = sm / tot;
        double var = 0;
        for (const auto& s : segs) var += s.len * (s.count - mean) * (s.count - mean);
        put(out, ids[0], mean);
        put(out, ids[1], var / tot);
        put(out, ids[4], sr / tot);
        std::set<std::int64_t> onsetSet;
        for (const auto& n : pitched) onsetSet.insert(n.start);
        if (onsetSet.size() >= 2) {
            std::size_t held = 0;
            for (auto t : onsetSet)
                if (std::any_of(pitched.begin(), pitched.end(), [&](const Note& n) { return n.start < t && t < n.start + n.duration; })) ++held;
            put(out, ids[3], static_cast<double>(held) / static_cast<double>(onsetSet.size()));
        }
    }
    std::vector<std::vector<Note>> tracks;
    std::vector<Note> alln;
    for (const auto& t : d.tracks) {
        std::vector<Note> ns;
        for (const auto& n : t.notes)
            if (n.duration > 0) ns.push_back(n);
        alln.insert(alln.end(), ns.begin(), ns.end());
        tracks.push_back(std::move(ns));
    }
    if (alln.empty()) return out;
    std::int64_t end = alln[0].start + alln[0].duration;
    for (const auto& n : alln) end = std::max(end, n.start + n.duration);
    std::vector<std::pair<std::int64_t, std::int64_t>> beats;
    for (const auto& mb : meterBars(d, end))
        for (int k = 0; k < mb.beats; ++k)
            if (mb.start + k * mb.ticksPerBeat < end) beats.emplace_back(mb.start + k * mb.ticksPerBeat, mb.start + (k + 1) * mb.ticksPerBeat);
    if (beats.size() > 65536) beats.resize(65536);
    std::vector<double> act;
    for (const auto& [s, e] : beats) {
        std::size_t c = 0;
        for (const auto& t : tracks)
            if (std::any_of(t.begin(), t.end(), [&](const Note& n) { return n.start < e && n.start + n.duration > s; })) ++c;
        act.push_back(static_cast<double>(c));
    }
    std::size_t empty = 0;
    for (double a : act) if (a == 0) ++empty;
    put(out, ids[2], static_cast<double>(empty) / static_cast<double>(beats.size()));
    if (beats.size() >= 2) {
        double m = 0;
        for (double a : act) m += a;
        m /= static_cast<double>(act.size());
        double v = 0;
        for (double a : act) v += (a - m) * (a - m);
        put(out, ids[5], v / static_cast<double>(act.size()));
    }
    std::int64_t last = alln[0].start;
    for (const auto& n : alln) last = std::max(last, n.start);
    std::vector<double> dens;
    for (const auto& mb : meterBars(d, last + 1)) {
        std::int64_t len = mb.ticksPerBeat * mb.beats;
        std::size_t c = 0;
        for (const auto& n : alln)
            if (mb.start <= n.start && n.start < mb.start + len) ++c;
        dens.push_back(static_cast<double>(c) / (static_cast<double>(len) / static_cast<double>(d.ppq)));
    }
    if (dens.size() >= 3) {
        double B = static_cast<double>(dens.size());
        std::vector<double> arc;
        for (std::size_t i = 0; i < dens.size(); ++i) arc.push_back(std::sin(kPi * (static_cast<double>(i) + 0.5) / B));
        auto r = pearson(dens, arc);
        if (r) put(out, ids[6], *r);
    }
    return out;
}

// ---------------------------------------------------------------- MG-266 form
Values formFamily(const Doc& d) {
    const char* ids[] = {"form.self_similarity_mean", "form.repeated_block_coverage", "form.section_contrast",
                         "form.motif_recurrence", "form.boundary_novelty", "form.phrase_length_entropy"};
    Values out = unknowns({ids[0], ids[1], ids[2], ids[3], ids[4], ids[5]});
    std::vector<Note> pitched;
    for (const auto& n : pitchedNotes(d, true))
        if (n.start >= 0) pitched.push_back(n);
    auto line = melodyLine(d);
    std::vector<double> phrases;
    std::optional<std::int64_t> start;
    std::int64_t end = 0;
    for (const auto& n : line) {
        if (n.duration <= 0) continue;
        if (start) {
            auto bar = barContaining(d, n.start);
            if (n.start - end >= bar.ticksPerBeat) {
                phrases.push_back(static_cast<double>(end - *start) / static_cast<double>(d.ppq));
                start.reset();
            }
        }
        if (!start) { start = n.start; end = n.start + n.duration; }
        else end = std::max(end, n.start + n.duration);
    }
    if (start) phrases.push_back(static_cast<double>(end - *start) / static_cast<double>(d.ppq));
    if (phrases.size() >= 2) {
        std::map<double, double> c;
        for (double x : phrases) c[std::floor(x + 0.5)] += 1;
        put(out, ids[5], entropyOf(c));
    }
    if (pitched.empty()) return out;
    std::int64_t last = pitched[0].start;
    for (const auto& n : pitched) last = std::max(last, n.start);
    auto bars = meterBars(d, last + 1);
    std::size_t B = std::min<std::size_t>(bars.size(), 256);
    using Cell = std::pair<std::int64_t, int>;
    std::vector<std::set<Cell>> mat(B);
    for (std::size_t bi = 0; bi < B; ++bi) {
        std::int64_t s0 = bars[bi].start, len = bars[bi].ticksPerBeat * bars[bi].beats;
        std::vector<const Note*> ons;
        for (const auto& n : pitched)
            if (s0 <= n.start && n.start < s0 + len) ons.push_back(&n);
        if (ons.empty()) continue;
        int low = ons[0]->pitch;
        for (const auto* n : ons) low = std::min(low, n->pitch);
        for (const auto* n : ons)
            mat[bi].insert({static_cast<std::int64_t>(std::floor(static_cast<double>(n->start - s0) / (static_cast<double>(d.ppq) / 4) + 0.5)), n->pitch - low});
    }
    auto S = [&](std::size_t i, std::size_t j) {
        const auto& a = mat[i];
        const auto& b = mat[j];
        if (a.empty() || b.empty()) return 0.0;
        std::size_t inter = 0;
        for (const auto& x : a) if (b.count(x)) ++inter;
        return static_cast<double>(inter) / static_cast<double>(a.size() + b.size() - inter);
    };
    std::vector<std::size_t> E;
    for (std::size_t b = 0; b < B; ++b) if (!mat[b].empty()) E.push_back(b);
    if (E.size() >= 2) {
        double s = 0;
        std::size_t np = 0;
        for (std::size_t x = 0; x < E.size(); ++x)
            for (std::size_t y = x + 1; y < E.size(); ++y) { s += S(E[x], E[y]); ++np; }
        put(out, ids[0], s / static_cast<double>(np));
        std::set<std::size_t> cov;
        for (std::size_t k = 1; k < B; ++k)
            for (std::size_t i = 0; i + k < B; ++i) {
                if (!(!mat[i].empty() && S(i, i + k) == 1.0) || (i > 0 && !mat[i - 1].empty() && S(i - 1, i - 1 + k) == 1.0)) continue;
                std::size_t r = 0;
                while (i + r + k < B && !mat[i + r].empty() && S(i + r, i + r + k) == 1.0) ++r;
                if (std::min(r, k) >= 2)
                    for (std::size_t q = 0; q < r; ++q) { cov.insert(i + q); cov.insert(i + k + q); }
            }
        std::size_t c = 0;
        for (auto b : E) if (cov.count(b)) ++c;
        put(out, ids[1], static_cast<double>(c) / static_cast<double>(E.size()));
        std::size_t rec = 0;
        for (auto a : E) {
            bool any = false;
            for (auto b : E) if (b != a && S(a, b) >= 0.75) any = true;
            if (any) ++rec;
        }
        put(out, ids[3], static_cast<double>(rec) / static_cast<double>(E.size()));
    }
    std::vector<Section> secsSorted = d.sections;
    std::stable_sort(secsSorted.begin(), secsSorted.end(), [](const Section& a, const Section& b) { return a.startBar < b.startBar; });
    std::vector<std::vector<std::size_t>> secs;
    for (const auto& s : secsSorted) {
        std::vector<std::size_t> bs;
        std::int64_t lo = std::max(0, s.startBar), hi = std::min<std::int64_t>(static_cast<std::int64_t>(B), static_cast<std::int64_t>(s.startBar) + s.bars);
        for (std::int64_t b = lo; b < hi; ++b)
            if (!mat[static_cast<std::size_t>(b)].empty()) bs.push_back(static_cast<std::size_t>(b));
        if (!bs.empty()) secs.push_back(std::move(bs));
    }
    if (secs.size() >= 2) {
        double s = 0;
        for (std::size_t k = 1; k < secs.size(); ++k) {
            double sum = 0;
            for (auto a : secs[k - 1]) for (auto b : secs[k]) sum += S(a, b);
            s += 1 - sum / static_cast<double>(secs[k - 1].size() * secs[k].size());
        }
        put(out, ids[2], s / static_cast<double>(secs.size() - 1));
    }
    std::set<std::int64_t> starts;
    for (const auto& s : d.sections)
        if (2 <= s.startBar && static_cast<std::int64_t>(s.startBar) <= static_cast<std::int64_t>(B) - 2) starts.insert(s.startBar);
    if (!starts.empty()) {
        double s = 0;
        for (auto i64 : starts) {
            auto i = static_cast<std::size_t>(i64);
            s += (S(i - 2, i - 1) + S(i, i + 1)) / 2 - (S(i - 2, i) + S(i - 2, i + 1) + S(i - 1, i) + S(i - 1, i + 1)) / 4;
        }
        put(out, ids[4], s / static_cast<double>(starts.size()));
    }
    return out;
}

// ---------------------------------------------------------------- MG-267 development
namespace {
std::size_t levenshtein(const std::vector<int>& a, const std::vector<int>& b) {
    std::vector<std::size_t> dd(b.size() + 1);
    for (std::size_t j = 0; j <= b.size(); ++j) dd[j] = j;
    for (std::size_t i = 1; i <= a.size(); ++i) {
        std::size_t prev = dd[0];
        dd[0] = i;
        for (std::size_t j = 1; j <= b.size(); ++j) {
            std::size_t cur = std::min({dd[j] + 1, dd[j - 1] + 1, prev + (a[i - 1] != b[j - 1] ? 1u : 0u)});
            prev = dd[j];
            dd[j] = cur;
        }
    }
    return dd[b.size()];
}
}  // namespace

Values developmentFamily(const Doc& d) {
    const char* ids[] = {"development.motif_edit_distance", "development.transformation_diversity",
                         "development.thematic_return_timing", "development.novelty_ratio", "development.repetition_balance"};
    Values out = unknowns({ids[0], ids[1], ids[2], ids[3], ids[4]});
    auto line = melodyLine(d);
    std::vector<int> iv;
    std::vector<std::int64_t> ioi;
    for (std::size_t k = 1; k < line.size(); ++k) {
        iv.push_back(line[k].pitch - line[k - 1].pitch);
        ioi.push_back(line[k].start - line[k - 1].start);
    }
    std::size_t n = iv.size();
    auto slice = [&](std::size_t p) { return std::vector<int>(iv.begin() + static_cast<std::ptrdiff_t>(p), iv.begin() + static_cast<std::ptrdiff_t>(std::min(p + 4, n))); };
    if (n >= 4) {
        auto m = slice(0);
        std::vector<std::int64_t> occ;
        for (std::size_t p = 0; p + 3 < n; ++p)
            if (slice(p) == m) occ.push_back(line[p].start);
        if (occ.size() >= 2) {
            double s = 0;
            for (std::size_t k = 1; k < occ.size(); ++k) s += static_cast<double>(occ[k] - occ[k - 1]) / static_cast<double>(d.ppq);
            put(out, ids[2], s / static_cast<double>(occ.size() - 1));
        }
    }
    if (n >= 5) {
        std::vector<std::vector<int>> windows;
        for (std::size_t p = 0; p + 3 < n; ++p) windows.push_back(slice(p));
        std::size_t novel = 0;
        for (std::size_t p = 1; p + 3 < n; ++p)
            if (std::find(windows.begin(), windows.begin() + static_cast<std::ptrdiff_t>(p), windows[p]) == windows.begin() + static_cast<std::ptrdiff_t>(p)) ++novel;
        put(out, ids[3], static_cast<double>(novel) / static_cast<double>(n - 4));
    }
    std::size_t cells = n / 4;
    if (cells >= 2) {
        std::vector<int> m(iv.begin(), iv.begin() + 4);
        std::vector<std::int64_t> mr(ioi.begin(), ioi.begin() + 4);
        std::vector<std::string> classes;
        std::vector<double> eds;
        for (std::size_t j = 1; j < cells; ++j) {
            std::vector<int> c(iv.begin() + static_cast<std::ptrdiff_t>(4 * j), iv.begin() + static_cast<std::ptrdiff_t>(4 * j + 4));
            std::vector<std::int64_t> r(ioi.begin() + static_cast<std::ptrdiff_t>(4 * j), ioi.begin() + static_cast<std::ptrdiff_t>(4 * j + 4));
            eds.push_back(static_cast<double>(levenshtein(c, m)));
            std::vector<int> neg, revneg, rev(m.rbegin(), m.rend());
            for (int x : m) neg.push_back(-x);
            for (int x : rev) revneg.push_back(-x);
            if (c == m) {
                bool allPos = std::all_of(mr.begin(), mr.end(), [](std::int64_t x) { return x > 0; });
                std::set<double> ratios;
                if (allPos)
                    for (std::size_t k = 0; k < 4; ++k) ratios.insert(static_cast<double>(r[k]) / static_cast<double>(mr[k]));
                if (allPos && ratios.size() == 1) {
                    double q = static_cast<double>(r[0]) / static_cast<double>(mr[0]);
                    classes.push_back(q == 1 ? "repeat" : q > 1 ? "augmentation" : "diminution");
                } else {
                    classes.push_back("variation");
                }
            } else if (c == neg) {
                classes.push_back("inversion");
            } else if (c == revneg) {
                classes.push_back("retrograde");
            } else if (c == rev) {
                classes.push_back("retrograde_inversion");
            } else if (levenshtein(c, m) <= 1) {
                classes.push_back("variation");
            } else {
                classes.push_back("other");
            }
        }
        double s = 0;
        for (double e : eds) s += e;
        put(out, ids[0], s / static_cast<double>(eds.size()));
        std::set<std::string> kinds;
        std::size_t related = 0;
        for (const auto& k : classes)
            if (k != "other") { kinds.insert(k); ++related; }
        put(out, ids[1], static_cast<double>(kinds.size()));
        double rel = static_cast<double>(related) / static_cast<double>(classes.size());
        put(out, ids[4], 4 * rel * (1 - rel));
    }
    return out;
}

// ---------------------------------------------------------------- MG-268 expressive
Values expressiveFamily(const Doc& d) {
    const char* ids[] = {"expressive.velocity_contour_correlation", "expressive.dynamic_range", "expressive.articulation_ratio",
                         "expressive.tempo_deviation", "expressive.phrase_end_lengthening", "expressive.accent_consistency"};
    Values out = unknowns({ids[0], ids[1], ids[2], ids[3], ids[4], ids[5]});
    std::vector<Note> line;
    for (const auto& n : melodyLine(d))
        if (n.duration > 0) line.push_back(n);
    if (line.size() >= 3) {
        std::vector<double> vel, pit;
        std::set<int> dv, dp;
        for (const auto& n : line) { vel.push_back(n.velocity); pit.push_back(n.pitch); dv.insert(n.velocity); dp.insert(n.pitch); }
        if (dv.size() > 1 && dp.size() > 1) put(out, ids[0], pearson(pit, vel));
    }
    std::vector<std::vector<Note>> pitchedTracks;
    std::vector<Note> pnotes;
    for (const auto& t : d.tracks) {
        if (isDrumRole(t.role)) continue;
        std::vector<Note> ns;
        for (const auto& n : t.notes)
            if (n.duration > 0) ns.push_back(n);
        pnotes.insert(pnotes.end(), ns.begin(), ns.end());
        pitchedTracks.push_back(std::move(ns));
    }
    if (!pnotes.empty()) {
        std::int64_t last = pnotes[0].start;
        for (const auto& n : pnotes) last = std::max(last, n.start);
        last = std::max<std::int64_t>(last, 0);
        auto bars = meterBars(d, last + 1);
        std::vector<std::pair<std::size_t, std::vector<double>>> byBar;  // insertion order
        std::set<int> vels;
        for (const auto& n : pnotes) {
            std::int64_t t = std::max<std::int64_t>(n.start, 0);
            std::optional<std::size_t> bi;
            for (std::size_t i = 0; i < bars.size(); ++i)
                if (bars[i].start <= t) bi = i;
            if (!bi) throw std::runtime_error("expressive: no bar for note");
            auto it = std::find_if(byBar.begin(), byBar.end(), [&](const auto& e) { return e.first == *bi; });
            if (it == byBar.end()) byBar.push_back({*bi, {static_cast<double>(n.velocity)}});
            else it->second.push_back(n.velocity);
            vels.insert(n.velocity);
        }
        if (byBar.size() >= 2 && vels.size() > 1) {
            std::vector<double> means;
            for (const auto& [b, v] : byBar) {
                double s = 0;
                for (double x : v) s += x;
                means.push_back(s / static_cast<double>(v.size()));
            }
            put(out, ids[1], *std::max_element(means.begin(), means.end()) - *std::min_element(means.begin(), means.end()));
        }
    }
    std::vector<double> ratios;
    for (const auto& t : pitchedTracks) {
        std::set<std::int64_t> onsets;
        for (const auto& n : t) onsets.insert(n.start);
        for (const auto& n : t) {
            auto it = onsets.upper_bound(n.start);
            if (it != onsets.end()) ratios.push_back(std::min(1.0, static_cast<double>(n.duration) / static_cast<double>(*it - n.start)));
        }
    }
    if (!ratios.empty()) {
        double s = 0;
        for (double x : ratios) s += x;
        put(out, ids[2], s / static_cast<double>(ratios.size()));
    }
    std::vector<Note> alln;
    for (const auto& t : d.tracks)
        for (const auto& n : t.notes)
            if (n.duration > 0) alln.push_back(n);
    if (!alln.empty()) {
        std::int64_t end = alln[0].start + alln[0].duration;
        for (const auto& n : alln) end = std::max(end, n.start + n.duration);
        if (end > 0) {
            std::vector<Tempo> ts = d.tempos;
            std::stable_sort(ts.begin(), ts.end(), [](const Tempo& a, const Tempo& b) { return a.tick < b.tick; });
            if (ts.empty()) ts.push_back(Tempo{0, 500000});
            auto bpmAt = [&](std::int64_t tick) {
                const Tempo* cur = nullptr;
                for (const auto& t : ts)
                    if (t.tick <= tick) cur = &t;
                return 60e6 / static_cast<double>((cur ? *cur : ts[0]).micros);
            };
            std::set<std::int64_t> cutSet{0, end};
            for (const auto& t : ts)
                if (0 < t.tick && t.tick < end) cutSet.insert(t.tick);
            std::vector<std::int64_t> cuts(cutSet.begin(), cutSet.end());
            std::vector<std::pair<double, double>> seg;
            for (std::size_t k = 1; k < cuts.size(); ++k) seg.emplace_back(static_cast<double>(cuts[k] - cuts[k - 1]), bpmAt(cuts[k - 1]));
            double mean = 0;
            for (const auto& [l, b] : seg) mean += l * b;
            mean /= static_cast<double>(end);
            double dev = 0;
            for (const auto& [l, b] : seg) dev += l * std::fabs(b - mean);
            put(out, ids[3], dev / static_cast<double>(end) / mean);
        }
    }
    std::vector<std::vector<Note>> phrases;
    std::vector<Note> cur;
    std::int64_t endSoFar = 0;
    for (const auto& n : line) {
        if (!cur.empty()) {
            auto bar = barContaining(d, n.start);
            if (n.start - endSoFar >= bar.ticksPerBeat) {
                phrases.push_back(cur);
                cur.clear();
            }
        }
        if (cur.empty()) endSoFar = n.start + n.duration;
        else endSoFar = std::max(endSoFar, n.start + n.duration);
        cur.push_back(n);
    }
    if (!cur.empty()) phrases.push_back(cur);
    std::vector<double> lens;
    for (const auto& p : phrases) {
        if (p.size() < 3) continue;
        double s = 0;
        for (std::size_t k = 0; k + 1 < p.size(); ++k) s += static_cast<double>(p[k].duration);
        lens.push_back(static_cast<double>(p.back().duration) / (s / static_cast<double>(p.size() - 1)));
    }
    if (!lens.empty()) {
        double s = 0;
        for (double x : lens) s += x;
        put(out, ids[4], s / static_cast<double>(lens.size()));
    }
    Grid g(d, alln);
    std::vector<std::pair<std::tuple<int, int, std::int64_t>, std::vector<double>>> pos;  // insertion order
    for (const auto& n : alln) {
        auto inf = g.info(g.grid(n.start));
        std::tuple<int, int, std::int64_t> key{inf.num, inf.den, inf.slot};
        auto it = std::find_if(pos.begin(), pos.end(), [&](const auto& e) { return e.first == key; });
        if (it == pos.end()) pos.push_back({key, {static_cast<double>(n.velocity)}});
        else it->second.push_back(n.velocity);
    }
    std::vector<const std::vector<double>*> groups;
    for (const auto& [k, v] : pos)
        if (v.size() >= 2) groups.push_back(&v);
    std::vector<double> vals;
    for (const auto* v : groups) vals.insert(vals.end(), v->begin(), v->end());
    std::set<double> distinct(vals.begin(), vals.end());
    if (!vals.empty() && distinct.size() > 1) {
        double m = 0;
        for (double x : vals) m += x;
        m /= static_cast<double>(vals.size());
        double total = 0, within = 0;
        for (double x : vals) total += (x - m) * (x - m);
        for (const auto* v : groups) {
            double gm = 0;
            for (double x : *v) gm += x;
            gm /= static_cast<double>(v->size());
            for (double x : *v) within += (x - gm) * (x - gm);
        }
        put(out, ids[5], 1 - within / total);
    }
    return out;
}

// ---------------------------------------------------------------- MG-269 audio
namespace {
std::vector<std::complex<double>> fft(std::vector<std::complex<double>> a) {
    std::size_t n = a.size();
    std::size_t j = 0;
    for (std::size_t i = 1; i < n; ++i) {
        std::size_t bit = n >> 1;
        while (j & bit) { j ^= bit; bit >>= 1; }
        j |= bit;
        if (i < j) std::swap(a[i], a[j]);
    }
    for (std::size_t size = 2; size <= n; size *= 2) {
        std::size_t half = size / 2;
        std::vector<std::complex<double>> tw;
        for (std::size_t k = 0; k < half; ++k)
            tw.emplace_back(std::cos(-2 * kPi * static_cast<double>(k) / static_cast<double>(size)),
                            std::sin(-2 * kPi * static_cast<double>(k) / static_cast<double>(size)));
        for (std::size_t start = 0; start < n; start += size)
            for (std::size_t k = 0; k < half; ++k) {
                auto u = a[start + k];
                auto x = a[start + k + half];
                // (a+bi)(c+di) written out as in the textbook (and the former Python oracle)
                std::complex<double> v(x.real() * tw[k].real() - x.imag() * tw[k].imag(), x.real() * tw[k].imag() + x.imag() * tw[k].real());
                a[start + k] = u + v;
                a[start + k + half] = u - v;
            }
    }
    return a;
}
}  // namespace

Values audioFamily(int rate, int channels, const std::vector<int>& samples) {
    Values out;
    for (const auto& id : kAudioIds) out.emplace_back(id, std::nullopt);
    if ((channels != 1 && channels != 2) || !(8000 <= rate && rate <= 192000) || samples.empty() || samples.size() % static_cast<std::size_t>(channels))
        return out;
    std::size_t n = samples.size() / static_cast<std::size_t>(channels);
    std::vector<double> mono(n);
    for (std::size_t i = 0; i < n; ++i)
        mono[i] = channels == 1 ? samples[i] / 32768.0 : (samples[2 * i] / 32768.0 + samples[2 * i + 1] / 32768.0) / 2;
    double seconds = static_cast<double>(n) / rate;
    int peakAbs = 0;
    std::size_t clipped = 0;
    for (int s : samples) {
        peakAbs = std::max(peakAbs, std::abs(s));
        if (std::abs(s) >= 32767) ++clipped;
    }
    double peak = peakAbs / 32768.0;
    put(out, "audio.peak_dbfs", peak > 0 ? 20 * std::log10(peak) : -120.0);
    put(out, "audio.clipping_ratio", static_cast<double>(clipped) / static_cast<double>(samples.size()));
    std::size_t w = static_cast<std::size_t>(rate / 100);
    std::vector<double> env;
    for (std::size_t s0 = 0; s0 < n; s0 += w) {
        std::size_t e = std::min(n, s0 + w);
        double s = 0;
        for (std::size_t k = s0; k < e; ++k) s += mono[k] * mono[k];
        env.push_back(std::sqrt(s / static_cast<double>(e - s0)));
    }
    double silentThr = std::pow(10.0, -60.0 / 20), onsetThr = std::pow(10.0, -40.0 / 20);
    std::size_t silent = 0;
    for (double e : env) if (e < silentThr) ++silent;
    put(out, "audio.silence_fraction", static_cast<double>(silent) / static_cast<double>(env.size()));
    if (silent == env.size()) return out;
    double ss = 0, mx = 0;
    for (double x : mono) { ss += x * x; mx = std::max(mx, std::fabs(x)); }
    double rms = std::sqrt(ss / static_cast<double>(n));
    put(out, "audio.rms_dbfs", 20 * std::log10(rms));
    put(out, "audio.crest_factor_db", 20 * std::log10(mx / rms));
    std::size_t count = 0;
    std::optional<std::size_t> last;
    double prev = 0.0;
    for (std::size_t k = 0; k < env.size(); ++k) {
        double e = env[k];
        if (e >= onsetThr && e >= 2 * prev && (!last || k - *last >= 5)) { ++count; last = k; }
        prev = e;
    }
    put(out, "audio.transient_density", static_cast<double>(count) / seconds);
    const std::size_t big = 1024;
    std::vector<double> win(big);
    for (std::size_t j = 0; j < big; ++j) win[j] = 0.5 - 0.5 * std::cos(2 * kPi * static_cast<double>(j) / big);
    std::vector<double> cents;
    for (std::size_t b = 0; b < n / big; ++b) {
        double s = 0;
        for (std::size_t k = 0; k < big; ++k) s += mono[b * big + k] * mono[b * big + k];
        if (std::sqrt(s / big) < silentThr) continue;
        std::vector<std::complex<double>> blk(big);
        for (std::size_t k = 0; k < big; ++k) blk[k] = {mono[b * big + k] * win[k], 0.0};
        auto spec = fft(std::move(blk));
        double tot = 0, wsum = 0;
        for (std::size_t k = 0; k <= big / 2; ++k) {
            double m = std::abs(spec[k]);
            tot += m;
            wsum += static_cast<double>(k * static_cast<std::size_t>(rate)) / big * m;
        }
        if (tot > 0) cents.push_back(wsum / tot);
    }
    if (!cents.empty()) {
        double s = 0;
        for (double c : cents) s += c;
        put(out, "audio.spectral_centroid_hz", s / static_cast<double>(cents.size()));
    }
    return out;
}

}  // namespace oracle
