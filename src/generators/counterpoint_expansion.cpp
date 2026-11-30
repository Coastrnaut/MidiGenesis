// MG-229 counterpoint expansion (see counterpoint_expansion.h). Original implementation.
#include "midigenesis/generators/counterpoint_expansion.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <map>

#include "strategy_support.h"

namespace mg::gen::cpx {

namespace {
using namespace mg::gen::detail;
using V = std::vector<Note>;
using RV = Result<V>;
using RT = Result<TwoVoices>;

int sgn(int x) { return (x > 0) - (x < 0); }
int ic(int v) { return ((v % 12) + 12) % 12; }
bool consonant(int v) { int c = ic(v); return v >= 0 && (c == 0 || c == 3 || c == 4 || c == 7 || c == 8 || c == 9); }
bool perfect(int v) { int c = ic(v); return c == 0 || c == 7; }
bool melodicOk(int d) { int a = std::abs(d); return a != 0 && a != 6 && (a <= 8 || a == 12); }

struct Setup {
    const StrategyInput& in;
    std::vector<int> sp;  // scale pitches in the register
    int lowerLo = 0, lowerHi = 0, upperLo = 0, upperHi = 0, tonic = 0;
    Tick bar(int k) const { return in.ctx.barTick(in.startBar + k); }
    int index(int p) const { auto it = std::find(sp.begin(), sp.end(), p); return it == sp.end() ? -1 : static_cast<int>(it - sp.begin()); }
};

Result<Setup> makeSetup(const StrategyInput& in, bool close) {  // close: invertible voices stay within a ninth, so the ranges overlap more
    using R = Result<Setup>;
    if (in.bars < 4) return R::fail("counterpoint.infeasible", "two-voice counterpoint needs at least four bars");
    if (in.high - in.low < kMinRegister) return R::fail("counterpoint.infeasible", "the register is narrower than two playable voice ranges (24 semitones)");
    Setup s{in, scalePitches(in)};
    int mid = (in.low + in.high) / 2;
    int overlap = close ? 5 : 2;
    s.lowerLo = in.low; s.lowerHi = mid + overlap; s.upperLo = mid - overlap; s.upperHi = in.high;
    int best = -1;
    double centre = close ? mid - 2.0 : mid - 5.0;  // below the register middle so the voices sit a sixth to an octave apart
    for (int p : s.sp)
        if (pc(p) == pc(in.ctx.key.tonic) && p >= s.lowerLo + 2 && p + 2 <= s.lowerHi && (best < 0 || std::abs(p - centre) <= std::abs(best - centre))) best = p;
    if (best < 0 || s.index(best) + 1 >= static_cast<int>(s.sp.size())) return R::fail("counterpoint.infeasible", "the lower range holds no usable tonic");
    s.tonic = best;
    return s;
}

// Lower line (cantus firmus or leader): from the tonic to the tonic, last approached from the supertonic,
// moves of 1..maxSteps scale steps, playable ambitus.
Result<std::vector<int>> lowerLine(const Setup& s, int count, int maxSteps, RandomStream& rng) {
    using R = Result<std::vector<int>>;
    int T = s.tonic, sup = s.sp[static_cast<std::size_t>(s.index(T) + 1)];
    std::vector<int> line(static_cast<std::size_t>(count), 0);
    line[0] = T;
    long nodes = 0;
    std::function<bool(int)> rec = [&](int i) -> bool {
        if (++nodes > kSearchBound) return false;
        if (i == count) return true;
        std::vector<std::pair<double, int>> cands;
        auto prev = line[static_cast<std::size_t>(i - 1)];
        if (i == count - 1) cands.push_back({0, T});
        else if (i == count - 2) cands.push_back({0, sup});
        else
            for (int c : s.sp) {
                if (c < s.lowerLo || c > s.lowerHi) continue;
                int dist = std::abs(s.index(c) - s.index(prev));
                if (dist < 1 || dist > maxSteps) continue;
                if (std::abs(s.index(c) - s.index(sup)) > maxSteps * (count - 2 - i)) continue;  // the close stays reachable
                cands.push_back({rng.uniform() + 0.3 * dist, c});
            }
        std::sort(cands.begin(), cands.end());
        for (auto [w, c] : cands) {
            (void)w;
            if (!melodicOk(c - prev)) continue;
            if (i >= 2 && c == line[static_cast<std::size_t>(i - 2)] && count > 6) continue;  // no immediate oscillation
            int lo = c, hi = c;
            for (int k = 0; k < i; ++k) { lo = std::min(lo, line[static_cast<std::size_t>(k)]); hi = std::max(hi, line[static_cast<std::size_t>(k)]); }
            if (hi - lo > kMaxAmbitus - 2) continue;
            line[static_cast<std::size_t>(i)] = c;
            if (rec(i + 1)) return true;
        }
        return false;
    };
    if (!rec(1)) return R::fail("counterpoint.infeasible", "no lower line satisfies the range and step rules");
    return line;
}

// Upper-voice events.
struct Event {
    Tick start = 0;
    Tick dur = 0;
    bool consonantRequired = true;  // half-bar points and structural notes
    bool structural = false;        // takes part in parallel and similar-motion checks
    Tick tie = -1;                  // fourth species: downbeat the note is tied over
};
struct Mode { bool contrary = false; bool invertible = false; bool fourth = false; bool imitation = false; };

// Rhythm patterns in quarter-bar units.
const std::vector<std::vector<int>> kPatterns = {{4}, {2, 2}, {1, 1, 1, 1}, {2, 1, 1}, {1, 1, 2}};

void addPattern(const Setup& s, int barIndex, const std::vector<int>& pat, std::vector<Event>& ev, bool halfPointsConsonant) {
    Tick b0 = s.bar(barIndex), len = s.bar(barIndex + 1) - b0, q = len / 4, at = 0;
    for (std::size_t j = 0; j < pat.size(); ++j) {
        Tick d = j + 1 == pat.size() ? len - at : q * pat[j];
        bool half = at == 0 || at == 2 * q;
        ev.push_back({b0 + at, d, at == 0 || (halfPointsConsonant && half), at == 0, -1});
        at += d;
    }
}

struct LowerNote { Tick start; Tick dur; int pitch; };
int lowerAt(const std::vector<LowerNote>& low, Tick t) {
    for (const auto& n : low) if (n.start <= t && t < n.start + n.dur) return n.pitch;
    return low.back().pitch;
}

Result<std::vector<int>> upperSearch(const Setup& s, const std::vector<Event>& ev, const std::vector<LowerNote>& low, Mode mode, RandomStream& rng) {
    using R = Result<std::vector<int>>;
    const std::size_t n = ev.size();
    std::vector<int> up(n, 0), run(n, 0);
    std::vector<char> diss(n, 0), susp(n, 0);
    long nodes = 0;
    bool exhausted = false;
    auto halfPoint = [&](Tick t) {
        for (int k = 0; k < s.in.bars; ++k) { Tick b = s.bar(k), len = s.bar(k + 1) - b; if (t == b || t == b + len / 2) return true; }
        return false;
    };
    auto check = [&](std::size_t i, int c) -> bool {
        const Event& e = ev[i];
        bool last = i + 1 == n;
        if (c < s.upperLo || c > s.upperHi) return false;
        int lo = c, hi = c;
        for (std::size_t k = 0; k < i; ++k) { lo = std::min(lo, up[k]); hi = std::max(hi, up[k]); }
        if (hi - lo > kMaxAmbitus) return false;
        int d = i > 0 ? c - up[i - 1] : 0;
        if (i > 0 && !melodicOk(d)) return false;
        int L = lowerAt(low, e.start), v = c - L;
        if (v < 0 || v > kMaxVertical) return false;
        if (v == 0 && !(i == 0 || last)) return false;
        if (i == 0 && (!perfect(v) || (mode.invertible && v != 12 && v != 0))) return false;
        if (last && (ic(v) != 0 || std::abs(d) > 2)) return false;
        if (mode.invertible && i > 0 && !last && !(v == 3 || v == 4 || v == 8 || v == 9)) return false;
        if (mode.invertible && c - 12 < s.in.low) return false;
        if (mode.invertible && last && v != 12 && v != 0) return false;
        if (mode.invertible && last && v == 12 && i > 0 && up[0] == lowerAt(low, ev[0].start)) return false;  // no parallel octaves into the inversion
        if (mode.contrary && i > 0) {
            int dl = L - lowerAt(low, ev[i - 1].start);
            if (dl == 0 || sgn(d) != -sgn(dl)) return false;
        }
        // lower-voice attacks inside this note: no crossing, playable distance; half-bar consonance in imitation
        for (const auto& ln : low) {
            if (ln.start <= e.start || ln.start >= e.start + e.dur || ln.start == e.tie) continue;
            int v2 = c - ln.pitch;
            if (v2 <= 0 || v2 > kMaxVertical) return false;
            if (mode.imitation && halfPoint(ln.start) && !consonant(v2)) return false;
        }
        if (mode.imitation && i > 0 && !halfPoint(e.start) && std::abs(d) > 2) return false;  // off the half-bar grid: steps only
        bool cons = consonant(v);
        if (i > 0 && diss[i - 1] && (std::abs(d) > 2 || !cons)) return false;  // a dissonance is left by step to a consonance
        if (i > 0 && susp[i - 1] && (!(d == -1 || d == -2) || !cons)) return false;  // a suspension resolves down by step
        bool dissonant = false;
        if (!cons) {
            if (e.consonantRequired || i == 0 || std::abs(d) > 2) return false;  // weak passing or neighbour tone only
            dissonant = true;
        }
        bool suspension = false;
        if (e.tie >= 0) {
            int v2 = c - lowerAt(low, e.tie);
            if (v2 <= 0 || v2 > kMaxVertical) return false;
            if (!consonant(v2)) {
                if (ic(v2) == 6) return false;  // no tritone suspension
                suspension = true;
            }
        }
        int r = 0;
        if (e.structural) {
            std::size_t j = i;
            while (j > 0 && !ev[j - 1].structural) --j;
            if (j > 0) {
                --j;
                int Lj = lowerAt(low, ev[j].start), vj = up[j] - Lj, dc = c - up[j], dl = L - Lj;
                if (perfect(v) && perfect(vj) && ic(v) == ic(vj) && dc != 0 && dl != 0) return false;  // parallel perfects
                bool similar = dc != 0 && dl != 0 && sgn(dc) == sgn(dl);
                r = similar ? run[j] + 1 : 0;
                if (r > kMaxSimilarRun) return false;
            }
        }
        up[i] = c; diss[i] = dissonant ? 1 : 0; susp[i] = suspension ? 1 : 0; run[i] = r;
        return true;
    };
    std::function<bool(std::size_t)> rec = [&](std::size_t i) -> bool {
        if (++nodes > kSearchBound) { exhausted = true; return false; }
        if (i == n) {
            if (mode.fourth) { int k = 0; for (char x : susp) k += x; return k >= 1; }
            return true;
        }
        int L = lowerAt(low, ev[i].start);
        std::vector<std::pair<double, int>> cands;
        for (int c : s.sp) {
            if (c < s.upperLo || c > s.upperHi) continue;
            double w = (i == 0 ? std::abs(c - (L + 12)) : std::abs(c - up[i - 1])) + 4.0 * rng.uniform();
            if (mode.invertible && i == 0) w = 16.0 * rng.uniform();  // unison or octave start, seeded
            if (mode.fourth && ev[i].tie >= 0 && !consonant(c - lowerAt(low, ev[i].tie))) w -= 3.0;  // favour suspensions
            cands.push_back({w, c});
        }
        std::sort(cands.begin(), cands.end());
        for (auto [w, c] : cands) {
            (void)w;
            if (!check(i, c)) continue;
            if (rec(i + 1)) return true;
            if (exhausted) return false;
        }
        return false;
    };
    if (!rec(0)) return R::fail("counterpoint.infeasible", exhausted ? "the counterpoint search bound was reached" : "no counterpoint satisfies the rules over this line");
    return up;
}

std::vector<LowerNote> wholeNotes(const Setup& s, const std::vector<int>& line, int fromBar = 0) {
    std::vector<LowerNote> v;
    for (std::size_t k = 0; k < line.size(); ++k) {
        int b = fromBar + static_cast<int>(k);
        v.push_back({s.bar(b), s.bar(b + 1) - s.bar(b), line[k]});
    }
    return v;
}

TwoVoices assemble(const std::vector<LowerNote>& low, const std::vector<Event>& ev, const std::vector<int>& up) {
    TwoVoices t;
    for (const auto& l : low) t.lower.push_back({l.start, l.dur, l.pitch});
    for (std::size_t i = 0; i < ev.size(); ++i) t.upper.push_back({ev[i].start, ev[i].dur, up[i]});
    return t;
}

using Plan = std::function<RT(const Setup&, RandomStream&)>;

// Species over a whole-note cantus firmus; `events` builds the upper-voice rhythm.
RT overCantus(const Setup& s, RandomStream& rng, Mode mode, const std::function<std::vector<Event>(const Setup&, RandomStream&)>& events) {
    std::string why;
    for (int attempt = 0; attempt < kAttempts; ++attempt) {
        auto cf = lowerLine(s, s.in.bars, 3, rng);
        if (!cf) return cf.error();
        auto low = wholeNotes(s, cf.value());
        auto ev = events(s, rng);
        auto up = upperSearch(s, ev, low, mode, rng);
        if (up) return assemble(low, ev, up.value());
        why = up.error().message;
    }
    return RT::fail("counterpoint.infeasible", why);
}

std::vector<Event> perBar(const Setup& s, const std::vector<int>& pat) {
    std::vector<Event> ev;
    for (int k = 0; k + 1 < s.in.bars; ++k) addPattern(s, k, pat, ev, false);
    addPattern(s, s.in.bars - 1, {4}, ev, false);
    return ev;
}

RT secondSpecies(const Setup& s, RandomStream& rng) { return overCantus(s, rng, {}, [](const Setup& x, RandomStream&) { return perBar(x, {2, 2}); }); }
RT thirdSpecies(const Setup& s, RandomStream& rng) { return overCantus(s, rng, {}, [](const Setup& x, RandomStream&) { return perBar(x, {1, 1, 1, 1}); }); }

RT fourthSpecies(const Setup& s, RandomStream& rng) {
    Mode m; m.fourth = true;
    return overCantus(s, rng, m, [](const Setup& x, RandomStream&) {
        std::vector<Event> ev;
        int n = x.in.bars;
        for (int k = 0; k + 1 < n; ++k) {
            Tick b = x.bar(k), len = x.bar(k + 1) - b, start = b + len / 2;
            if (k + 2 < n) {
                Tick nb = x.bar(k + 1), nlen = x.bar(k + 2) - nb;
                ev.push_back({start, nb + nlen / 2 - start, true, true, nb});
            } else {
                ev.push_back({start, x.bar(k + 1) - start, true, true, -1});
            }
        }
        ev.push_back({x.bar(n - 1), x.bar(n) - x.bar(n - 1), true, true, -1});
        return ev;
    });
}

RT florid(const Setup& s, RandomStream& rng) {
    return overCantus(s, rng, {}, [](const Setup& x, RandomStream& r) {
        std::vector<std::size_t> order = {0, 1, 2, 3, 4};
        r.shuffle(order);
        std::vector<Event> ev;
        for (int k = 0; k + 1 < x.in.bars; ++k) {
            std::size_t p = k < 5 ? order[static_cast<std::size_t>(k)] : static_cast<std::size_t>(r.below(kPatterns.size()));
            addPattern(x, k, kPatterns[p], ev, false);
        }
        addPattern(x, x.in.bars - 1, {4}, ev, false);
        return ev;
    });
}

RT contraryMotion(const Setup& s, RandomStream& rng) {
    Mode m; m.contrary = true;
    return overCantus(s, rng, m, [](const Setup& x, RandomStream&) { return perBar(x, {4}); });
}

RT invertible(const Setup& s, RandomStream& rng) {
    int n = s.in.bars, half = n / 2;
    if (n < 6) return RT::fail("counterpoint.infeasible", "invertible counterpoint needs at least six bars (two statements of three)");
    Mode m; m.invertible = true;
    std::string why;
    for (int attempt = 0; attempt < kAttempts; ++attempt) {
        auto cf = lowerLine(s, half, 4, rng);
        if (!cf) return cf.error();
        auto low = wholeNotes(s, cf.value());
        std::vector<Event> ev;
        for (int k = 0; k < half; ++k) addPattern(s, k, {4}, ev, false);
        auto up = upperSearch(s, ev, low, m, rng);
        if (!up) { why = up.error().message; continue; }
        TwoVoices t = assemble(low, ev, up.value());
        // the same pair inverted at the octave: counterpoint an octave lower, or cantus an octave higher (seeded)
        bool cantusUp = rng.chance(0.5) && *std::max_element(cf.value().begin(), cf.value().end()) + 12 <= s.in.high;
        for (int k = 0; k < half; ++k) {
            Tick b = s.bar(half + k), len = s.bar(half + k + 1) - b;
            int cp = up.value()[static_cast<std::size_t>(k)], cfp = cf.value()[static_cast<std::size_t>(k)];
            t.lower.push_back({b, len, cantusUp ? cp : cp - 12});
            t.upper.push_back({b, len, cantusUp ? cfp + 12 : cfp});
        }
        if (n % 2) {  // odd span: a closing octave on the tonic
            Tick b = s.bar(n - 1), len = s.bar(n) - b;
            t.lower.push_back({b, len, s.tonic});
            t.upper.push_back({b, len, s.tonic + 12});
        }
        return t;
    }
    return RT::fail("counterpoint.infeasible", why);
}

RT rhythmicImitation(const Setup& s, RandomStream& rng) {
    int n = s.in.bars;
    Mode m; m.imitation = true;
    std::string why;
    for (int attempt = 0; attempt < kAttempts; ++attempt) {
        std::vector<std::size_t> pats;
        std::vector<std::size_t> order = {1, 2, 3, 4};
        rng.shuffle(order);
        for (int k = 0; k + 1 < n; ++k) pats.push_back(k < 2 ? order[static_cast<std::size_t>(k)] : static_cast<std::size_t>(rng.below(kPatterns.size())));
        // leader rhythm (lower voice)
        std::vector<Event> lev;
        for (int k = 0; k + 1 < n; ++k) addPattern(s, k, kPatterns[pats[static_cast<std::size_t>(k)]], lev, false);
        addPattern(s, n - 1, {4}, lev, false);
        auto line = lowerLine(s, static_cast<int>(lev.size()), 2, rng);
        if (!line) { why = line.error().message; continue; }
        std::vector<LowerNote> low;
        for (std::size_t i = 0; i < lev.size(); ++i) low.push_back({lev[i].start, lev[i].dur, line.value()[i]});
        // follower: bar 0 whole, then the leader's rhythm one bar later
        std::vector<Event> ev;
        addPattern(s, 0, {4}, ev, true);
        for (int k = 1; k + 1 < n; ++k) addPattern(s, k, kPatterns[pats[static_cast<std::size_t>(k - 1)]], ev, true);
        addPattern(s, n - 1, {4}, ev, true);
        auto up = upperSearch(s, ev, low, m, rng);
        if (!up) { why = up.error().message; continue; }
        return assemble(low, ev, up.value());
    }
    return RT::fail("counterpoint.infeasible", why);
}

const std::map<std::string, Plan>& plans() {
    static const std::map<std::string, Plan> p = {
        {"cpx_second_species", secondSpecies},     {"cpx_third_species", thirdSpecies},     {"cpx_fourth_species", fourthSpecies},
        {"cpx_florid", florid},                    {"cpx_invertible_octave", invertible},   {"cpx_contrary_motion", contraryMotion},
        {"cpx_rhythmic_imitation", rhythmicImitation},
    };
    return p;
}
}  // namespace

RT counterpointVoices(const std::string& id, const StrategyInput& in, RandomStream& rng) {
    auto it = plans().find(id);
    if (it == plans().end()) return RT::fail("counterpoint.unknown_strategy", "no counterpoint strategy '" + id + "'");
    auto s = makeSetup(in, id == "cpx_invertible_octave");
    if (!s) return s.error();
    return it->second(s.value(), rng);
}

void registerCounterpointExpansionStrategies(GeneratorRegistry& r) {
    const std::vector<TrackRole> roles = {TrackRole::Strings, TrackRole::Piano};
    const char* fux = "Species counterpoint (Fux 1725; Jeppesen; Salzer & Schachter)";
    struct Def { const char* id; const char* name; const char* desc; std::string prov; };
    const Def defs[] = {
        {"cpx_second_species", "Counterpoint: second species",
         "Two half notes against each whole-note cantus: consonant downbeats, weak passing or neighbour dissonances by step, no parallel perfects.",
         std::string(fux) + "; bounded seeded search; original implementation"},
        {"cpx_third_species", "Counterpoint: third species",
         "Four quarter notes against each cantus note: consonant downbeats, stepwise passing and neighbour dissonances, playable ranges.",
         std::string(fux) + "; bounded seeded search; original implementation"},
        {"cpx_fourth_species", "Counterpoint: fourth species (suspensions)",
         "Syncopated counterpoint tied over each barline; downbeat dissonances are prepared suspensions resolving down by step (at least one).",
         std::string(fux) + "; bounded seeded search; original implementation"},
        {"cpx_florid", "Counterpoint: florid",
         "Mixed rhythms (at least three bar patterns) over a cantus with consonant downbeats and stepwise dissonance handling.",
         std::string(fux) + " fifth species; bounded seeded search; original implementation"},
        {"cpx_invertible_octave", "Counterpoint: invertible at the octave",
         "First-species pair using only thirds and sixths inside, then restated with the voices exchanged at the octave; both statements valid.",
         "Invertible counterpoint at the octave (counterpoint pedagogy); bounded seeded search; original implementation"},
        {"cpx_contrary_motion", "Counterpoint: strict contrary motion",
         "Note-against-note counterpoint in which the voices move in opposite directions at every change, with consonant intervals.",
         std::string(fux) + " first species with an original strict contrary-motion rule; original implementation"},
        {"cpx_rhythmic_imitation", "Counterpoint: rhythmic imitation",
         "The upper voice repeats the lower voice's rhythm one bar later, consonant at downbeats and half bars, stepwise elsewhere.",
         "Imitative counterpoint (counterpoint pedagogy); bounded seeded search; original implementation"},
    };
    for (const auto& d : defs) {
        std::string id = d.id;
        addStrategy(r, makeInfo(d.id, d.name, "counterpoint", roles, d.desc, d.prov),
                    [id](const StrategyInput& in, RandomStream& rng) -> RV {
                        auto t = counterpointVoices(id, in, rng);
                        if (!t) return t.error();
                        V out;
                        for (const auto& x : t.value().lower) out.push_back({0, x.start, x.duration, x.pitch, 70});
                        for (const auto& x : t.value().upper) out.push_back({0, x.start, x.duration, x.pitch, 82});
                        std::stable_sort(out.begin(), out.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
                        return out;
                    });
    }
}

}  // namespace mg::gen::cpx
