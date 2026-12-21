// MG-225 melodic expectation (see melodic_expectation.h). Original implementation.
#include "midigenesis/generators/melodic_expectation.h"
#include "midigenesis/core/portable_math.h"  // MG-1246

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <memory>
#include <set>
#include <tuple>

#include "strategy_support.h"

namespace mg::gen::expect {

ExpectancyBreakdown breakdown(int p2, int p1, int c) { return breakdown(ExpectancyInputs{p2, p1, c}); }

ExpectancyBreakdown breakdown(const ExpectancyInputs& in) {
    const int p2 = in.pitchBeforePrevious, p1 = in.previousPitch, c = in.pitch;
    ExpectancyBreakdown b;
    int i2 = c - p1;
    b.proximity = std::max(0.0, 1.0 - std::abs(i2) / 12.0);
    if (p2 < 0) { b.total = b.proximity; return b; }
    int i1 = p1 - p2;
    auto sgn = [](int x) { return (x > 0) - (x < 0); };
    bool large = std::abs(i1) >= kLargeInterval;
    if (i1 == 0) b.registralDirection = 0.5;
    else if (large) b.registralDirection = (i2 == 0 || sgn(i2) != sgn(i1)) ? 1.0 : 0.0;
    else b.registralDirection = i2 == 0 ? 0.5 : (sgn(i2) == sgn(i1) ? 1.0 : 0.0);
    if (large) b.intervallicDifference = std::abs(i2) < std::abs(i1) ? 1.0 : 0.0;
    else b.intervallicDifference = std::abs(std::abs(i2) - std::abs(i1)) <= 2 ? 1.0 : 0.0;
    b.registralReturn = std::abs(c - p2) <= 2 ? 1.0 : 0.0;
    b.total = 0.4 * b.proximity + 0.25 * b.registralDirection + 0.2 * b.intervallicDifference + 0.15 * b.registralReturn;
    return b;
}

double expectancy(int p2, int p1, int c) { return breakdown(p2, p1, c).total; }

std::vector<double> lineExpectancy(const std::vector<int>& p) {
    std::vector<double> e(p.size(), 1.0);
    for (std::size_t i = 1; i < p.size(); ++i) e[i] = expectancy(i >= 2 ? p[i - 2] : -1, p[i - 1], p[i]);
    return e;
}

// ======================= generator =======================
namespace {
using namespace mg::gen::detail;
using V = std::vector<Note>;
using R = Result<V>;

struct Slot { Tick start; Tick duration; bool strong; int phrase; int indexInPhrase; int phraseLen; };

std::vector<Slot> rhythmGrid(const StrategyInput& in, RandomStream& rng) {
    std::vector<Slot> v;
    for (const auto& b : beatGrid(in)) {
        if (rng.chance(0.45)) {
            v.push_back({b.start, b.duration / 2, b.strong, 0, 0, 0});
            v.push_back({b.start + b.duration / 2, b.duration - b.duration / 2, false, 0, 0, 0});
        } else {
            v.push_back({b.start, b.duration, b.strong, 0, 0, 0});
        }
    }
    std::vector<int> counts;
    for (auto& s : v) {
        s.phrase = (in.ctx.timeMap.tickToBar(s.start).bar - in.startBar) / 2;
        if (static_cast<int>(counts.size()) <= s.phrase) counts.resize(static_cast<std::size_t>(s.phrase) + 1, 0);
        s.indexInPhrase = counts[static_cast<std::size_t>(s.phrase)]++;
    }
    for (auto& s : v) s.phraseLen = counts[static_cast<std::size_t>(s.phrase)];
    return v;
}

// Context handed to a variant for each slot.
struct Step {
    const StrategyInput& in;
    const std::vector<Slot>& slots;
    std::size_t i;
    const std::vector<int>& line;  // pitches chosen so far (size i)
    double score(int c) const { return line.empty() ? 1.0 : expectancy(line.size() >= 2 ? line[line.size() - 2] : -1, line.back(), c); }
};

// A variant filters candidates (hard rules) and may add a log-weight bias; it may also update its state.
struct Variant {
    double temperature = 0.1;
    std::function<void(const StrategyInput&, const std::vector<Slot>&, RandomStream&)> prepare = [](auto&, auto&, auto&) {};
    std::function<bool(const Step&, int)> admissible = [](const Step&, int) { return true; };
    std::function<double(const Step&, int)> bias = [](const Step&, int) { return 0.0; };
    std::function<void(const Step&, int)> commit = [](const Step&, int) {};
    std::function<bool(const Step&)> replan = [](const Step&) { return false; };  // true: plan changed, retry this note
    // Final check of the variant rule on the whole line; a violation is a typed failure, never a silent result.
    std::function<Status(const std::vector<Slot>&, const std::vector<int>&)> verify = [](const std::vector<Slot>&, const std::vector<int>&) { return okStatus(); };
};

R generate(const StrategyInput& in, RandomStream& rng, Variant& var) {
    auto cands = scalePitches(in);
    auto tonics = withPc(cands, in.ctx.key.tonic);
    if (tonics.empty()) return R::fail("expect.infeasible", "the register holds no tonic for the closing note");
    auto slots = rhythmGrid(in, rng);
    if (slots.size() < 2) return R::fail("expect.infeasible", "the span holds fewer than two notes");
    var.prepare(in, slots, rng);
    std::vector<int> line;
    std::size_t n = slots.size();
    for (std::size_t i = 0; i < n; ++i) {
        Step st{in, slots, i, line};
        auto chord = chordPcs(in, slots[i].start);
        std::vector<int> pool;
        for (int c : cands) {
            if (!line.empty() && std::abs(c - line.back()) > 12) continue;
            if (line.empty() && std::abs(c - (in.low + in.high) / 2) > 7) continue;
            if (i + 1 == n && theory::pc(c) != in.ctx.key.tonic) continue;                       // tonic close
            if (i + 2 == n) {                                                                    // stepwise approach to a tonic
                bool nearTonic = false;
                for (int t : tonics) nearTonic = nearTonic || (std::abs(c - t) <= 2 && c != t);
                if (!nearTonic) continue;
            }
            if (i + 1 == n && std::abs(c - line.back()) > 2) continue;
            if (i + 2 < n) {  // the stepwise close stays reachable in steps of at most 4 semitones
                int r = static_cast<int>(n - 2 - i), best = 1000;
                for (int t : tonics) for (int a : {t - 2, t - 1, t + 1, t + 2}) if (a >= in.low && a <= in.high && theory::inScale(a, in.ctx.key.tonic, in.ctx.scale())) best = std::min(best, std::abs(c - a));
                if (best > 4 * r) continue;
            }
            pool.push_back(c);
        }
        std::vector<int> ok;
        for (int attempt = 0; attempt < 2; ++attempt) {
            ok.clear();
            for (int c : pool) if (var.admissible(st, c)) ok.push_back(c);
            if (!ok.empty() || !var.replan(st)) break;
        }
        if (ok.empty() && i + 2 >= n) ok = pool;  // the tonic close is exempt from variant rules
        if (ok.empty()) return R::fail("expect.infeasible", "no admissible candidate at note " + std::to_string(i));
        std::vector<double> w;
        for (int c : ok) {
            double s = st.score(c) / var.temperature + var.bias(st, c);
            if (slots[i].strong && hasPc(chord, c)) s += pmath::log(1.5);
            w.push_back(s);
        }
        double mx = *std::max_element(w.begin(), w.end());
        for (auto& x : w) x = pmath::exp(x - mx);
        int pick = ok[static_cast<std::size_t>(rng.weighted(w))];
        var.commit(st, pick);
        line.push_back(pick);
    }
    if (auto st = var.verify(slots, line); !st) return st.error();
    V out;
    for (std::size_t i = 0; i < n; ++i) out.push_back({0, slots[i].start, slots[i].duration, line[i], slots[i].strong ? 94 : 80});
    return out;
}

bool isClose(const Step& s) { return s.i + 2 >= s.slots.size(); }

Variant implicationRealization(const StrategyInput& in) {
    Variant v;
    v.temperature = in.param("temperature");
    v.admissible = [](const Step& s, int c) {
        if (s.line.empty() || isClose(s)) return true;
        std::size_t k = s.line.size();
        if (k >= 2 && s.line[k - 1] == c && s.line[k - 2] == c) return false;  // no three equal pitches in a row
        return s.score(c) >= kRealizationThreshold;
    };
    return v;
}

struct LeapState { int pendingDir = 0; int leap = 0; int recovered = 0; int notesLeft = 0; std::vector<char> leapInPhrase; bool forceLeap = false; };

Variant leapCompensation(const StrategyInput& in) {
    auto st = std::make_shared<LeapState>();
    double rate = in.param("leap_rate");
    auto rngDecisions = std::make_shared<std::vector<char>>();
    Variant v;
    v.temperature = 0.15;
    v.prepare = [st, rate, rngDecisions](const StrategyInput&, const std::vector<Slot>& slots, RandomStream& rng) {
        st->leapInPhrase.assign(slots.empty() ? 0 : static_cast<std::size_t>(slots.back().phrase) + 1, 0);
        rngDecisions->clear();
        for (std::size_t i = 0; i < slots.size(); ++i) rngDecisions->push_back(rng.chance(rate) ? 1 : 0);
    };
    auto wantsLeap = [st, rngDecisions](const Step& s) {
        if (s.line.empty() || st->pendingDir != 0 || s.i + 6 >= s.slots.size()) return false;
        const auto& sl = s.slots[s.i];
        bool overdue = !st->leapInPhrase[static_cast<std::size_t>(sl.phrase)] && sl.indexInPhrase >= sl.phraseLen / 2;
        return (*rngDecisions)[s.i] || overdue;
    };
    v.admissible = [st, wantsLeap](const Step& s, int c) {
        if (s.line.empty()) return true;
        int iv = c - s.line.back(), half = (st->leap + 1) / 2;
        if (st->pendingDir != 0) {  // compensate: contrary steps of 2-4 semitones
            if (iv == 0 || (iv > 0) == (st->pendingDir > 0) || std::abs(iv) < 2 || std::abs(iv) > 4) return false;
            if (st->notesLeft == 1 && st->recovered + std::abs(iv) < half) return false;
            return true;
        }
        if (wantsLeap(s)) {
            int L = std::abs(iv), need = (L + 1) / 2;
            if (L < 5 || L > 9) return false;
            return iv > 0 ? c - need - 1 >= s.in.low : c + need + 1 <= s.in.high;  // room to compensate
        }
        return std::abs(iv) <= 4;
    };
    v.verify = [](const std::vector<Slot>&, const std::vector<int>& p) {
        int leaps = 0;
        for (std::size_t i = 1; i < p.size(); ++i) {
            int L = p[i] - p[i - 1];
            if (std::abs(L) < 5) continue;
            ++leaps;
            int rec = 0;
            for (std::size_t j = i + 1; j < p.size() && j <= i + 3; ++j) {
                int iv = p[j] - p[j - 1];
                if (iv == 0 || (iv > 0) == (L > 0)) break;
                rec += std::abs(iv);
            }
            if (2 * rec < std::abs(L)) return Status::fail("expect.infeasible", "a leap could not be compensated within three notes");
        }
        return leaps >= 2 ? okStatus() : Status::fail("expect.infeasible", "fewer than two compensated leaps fit the span");
    };
    v.commit = [st](const Step& s, int c) {
        if (s.line.empty()) return;
        int iv = c - s.line.back();
        if (st->pendingDir != 0) {
            st->recovered += std::abs(iv);
            --st->notesLeft;
            if (2 * st->recovered >= st->leap) st->pendingDir = 0;
        } else if (std::abs(iv) >= 5) {
            st->pendingDir = iv > 0 ? 1 : -1;
            st->leap = std::abs(iv);
            st->recovered = 0;
            st->notesLeft = 3;
            st->leapInPhrase[static_cast<std::size_t>(s.slots[s.i].phrase)] = 1;
        }
    };
    return v;
}

struct ArchState { std::vector<int> focal; std::vector<std::size_t> focalSlot; std::vector<std::size_t> start; };

Variant phraseArch(const StrategyInput& in) {
    auto st = std::make_shared<ArchState>();
    double pos = in.param("focal_position");
    Variant v;
    v.temperature = 0.2;
    v.prepare = [st, pos](const StrategyInput& inp, const std::vector<Slot>& slots, RandomStream& rng) {
        int phrases = slots.empty() ? 0 : slots.back().phrase + 1;
        st->focal.assign(static_cast<std::size_t>(phrases), 0);
        st->focalSlot.assign(static_cast<std::size_t>(phrases), 0);
        st->start.assign(static_cast<std::size_t>(phrases), 0);
        auto cands = scalePitches(inp);
        std::vector<int> top;
        for (int c : cands) if (c >= inp.low + (inp.high - inp.low) * 6 / 10) top.push_back(c);
        for (std::size_t i = 0; i < slots.size(); ++i) if (slots[i].indexInPhrase == 0) st->start[static_cast<std::size_t>(slots[i].phrase)] = i;
        for (int p = 0; p < phrases; ++p) {
            auto ps = static_cast<std::size_t>(p);
            int len = slots[st->start[ps]].phraseLen;
            int f = static_cast<int>(std::lround(pos * (len - 1)));
            bool last = p + 1 == phrases;  // keep the focal note clear of the stepwise tonic close
            f = std::clamp(f, 1, std::max(1, len - (last ? 3 : 2)));
            st->focalSlot[ps] = st->start[ps] + static_cast<std::size_t>(f);
            st->focal[ps] = top.empty() ? inp.high : top[rng.below(top.size())];
        }
    };
    v.admissible = [st](const Step& s, int c) {
        auto ps = static_cast<std::size_t>(s.slots[s.i].phrase);
        int F = st->focal[ps];
        std::size_t f = st->focalSlot[ps];
        if (s.slots[s.i].phraseLen < 4) return true;
        if (s.i == f) return c == F;
        if (c >= F) return false;
        if (s.i < f) return c >= F - 7 * static_cast<int>(f - s.i);  // the focal note stays reachable
        return true;
    };
    v.verify = [st](const std::vector<Slot>& slots, const std::vector<int>& p) {
        for (std::size_t ph = 0; ph < st->focal.size(); ++ph) {
            if (slots[st->start[ph]].phraseLen < 4) continue;
            std::size_t b = st->start[ph], e = b + static_cast<std::size_t>(slots[b].phraseLen);
            for (std::size_t i = b; i < e; ++i)
                if ((i == st->focalSlot[ph]) != (p[i] == st->focal[ph]) || p[i] > st->focal[ph])
                    return Status::fail("expect.infeasible", "phrase " + std::to_string(ph) + " has no unique focal high note");
        }
        return okStatus();
    };
    v.bias = [st](const Step& s, int c) {  // pull toward a rising then falling target line
        auto ps = static_cast<std::size_t>(s.slots[s.i].phrase);
        int F = st->focal[ps];
        std::size_t f = st->focalSlot[ps], b = st->start[ps];
        std::size_t e = b + static_cast<std::size_t>(s.slots[s.i].phraseLen);
        double target;
        if (s.i <= f) target = F - 7.0 * double(f - s.i) / double(std::max<std::size_t>(1, f - b));
        else target = F - 7.0 * double(s.i - f) / double(std::max<std::size_t>(1, e - 1 - f));
        return -std::abs(c - target) / 2.0;
    };
    return v;
}

struct SurpriseState { std::set<std::size_t> surpriseSlots; bool resolveNext = false; };

Variant controlledSurprise(const StrategyInput& in) {
    auto st = std::make_shared<SurpriseState>();
    int k = static_cast<int>(in.param("surprises"));
    Variant v;
    v.temperature = 0.1;
    v.prepare = [st, k](const StrategyInput&, const std::vector<Slot>& slots, RandomStream& rng) {
        st->surpriseSlots.clear();
        st->resolveNext = false;
        int phrases = slots.empty() ? 0 : slots.back().phrase + 1;
        for (int p = 0; p < phrases; ++p) {
            std::vector<std::size_t> eligible;
            for (std::size_t i = 0; i < slots.size(); ++i)
                if (slots[i].phrase == p && slots[i].indexInPhrase >= 1 && slots[i].indexInPhrase + 2 <= slots[i].phraseLen && i >= 2 && i + 4 <= slots.size())
                    eligible.push_back(i);
            rng.shuffle(eligible);
            int placed = 0;
            for (std::size_t c : eligible) {
                if (placed == k) break;
                bool clash = false;
                for (std::size_t s : st->surpriseSlots) clash = clash || (c + 2 > s && s + 2 > c);  // keep a resolution note between
                if (clash) continue;
                st->surpriseSlots.insert(c);
                ++placed;
            }
        }
    };
    v.admissible = [st](const Step& s, int c) {
        if (s.line.empty()) return true;
        double sc = s.score(c);
        if (st->surpriseSlots.count(s.i)) {
            if (sc >= kSurpriseThreshold) return false;
            for (int d : scalePitches(s.in))  // a resolution must exist from the surprising note
                if (std::abs(d - c) <= 12 && expectancy(s.line.back(), c, d) >= kRealizationThreshold) return true;
            return false;
        }
        if (isClose(s)) return true;
        if (s.i > 0 && st->surpriseSlots.count(s.i - 1)) return sc >= kRealizationThreshold;
        return sc >= kSurpriseThreshold;
    };
    v.replan = [st](const Step& s) {  // no resolvable surprise here: defer it to the next eligible note of the phrase
        if (!st->surpriseSlots.count(s.i)) return false;
        st->surpriseSlots.erase(s.i);
        std::size_t nx = s.i + 1;
        const auto& sl = s.slots;
        if (nx + 4 <= sl.size() && sl[nx].phrase == sl[s.i].phrase && sl[nx].indexInPhrase + 2 <= sl[nx].phraseLen && !st->surpriseSlots.count(nx + 1))
            st->surpriseSlots.insert(nx);
        return true;
    };
    v.verify = [k](const std::vector<Slot>& slots, const std::vector<int>& p) {
        auto e = lineExpectancy(p);
        int phrases = slots.back().phrase + 1;
        for (int ph = 0; ph < phrases; ++ph) {
            int len = 0, low = 0;
            for (std::size_t i = 0; i < slots.size(); ++i) {
                if (slots[i].phrase != ph) continue;
                ++len;
                if (i >= 1 && i + 2 < slots.size() && e[i] < kSurpriseThreshold) ++low;
            }
            if (len >= 6 && low != k) return Status::fail("expect.infeasible", "phrase " + std::to_string(ph) + " cannot hold exactly the requested surprises");
        }
        return okStatus();
    };
    v.bias = [st](const Step& s, int c) {  // at a surprise slot, prefer the more surprising candidates
        return st->surpriseSlots.count(s.i) ? -2.0 * s.score(c) / 0.1 : 0.0;
    };
    return v;
}

Variant repetitionAvoidance(const StrategyInput& in) {
    std::size_t window = static_cast<std::size_t>(in.param("window"));
    Variant v;
    v.temperature = 0.1;
    v.admissible = [window](const Step& s, int c) {
        if (isClose(s)) return true;
        const auto& p = s.line;
        std::size_t i = p.size();
        for (std::size_t k = 1; k <= 3 && k <= i; ++k) if (p[i - k] == c) return false;
        if (i >= 3) {
            auto t = std::make_tuple(p[i - 2] - p[i - 3], p[i - 1] - p[i - 2], c - p[i - 1]);
            for (std::size_t j = 3; j < i; ++j) {
                if (i - j >= window) continue;
                if (std::make_tuple(p[j - 2] - p[j - 3], p[j - 1] - p[j - 2], p[j] - p[j - 1]) == t) return false;
            }
        }
        return true;
    };
    return v;
}
}  // namespace

void registerMelodicExpectationStrategies(GeneratorRegistry& r) {
    const std::vector<TrackRole> lead = {TrackRole::Lead};
    const char* prov = "Implication-realization concepts (Narmour 1990; Schellenberg 1997) with original weights; original implementation";
    struct Def { const char* id; const char* name; const char* desc; const char* prov; ParamSpec param; std::function<Variant(const StrategyInput&)> make; };
    const Def defs[] = {
        {"expect_implication_realization", "Expectation: implication-realization",
         "Chooses every note among candidates whose original implication-realization-style expectancy score is at least 0.6 (proximity, direction, interval size, return), never three equal pitches.",
         prov, {"temperature", 0.05, 0.5, 0.1, "softmax temperature over expectancy scores"}, implicationRealization},
        {"expect_leap_compensation", "Expectation: leap compensation",
         "Expectancy-weighted line with deliberate leaps of 5-9 semitones, each recovered by contrary 2-4 semitone steps covering at least half the leap within three notes.",
         "Gap-fill (Meyer 1956) with an original expectancy score; original implementation", {"leap_rate", 0.1, 0.6, 0.3, "probability of a planned leap at an eligible note"}, leapCompensation},
        {"expect_phrase_arch", "Expectation: phrase arch with focal note",
         "Every two-bar phrase rises to one unique highest focal note at a set position and falls away, with expectancy-weighted choices along the arch.",
         "Arch contour and focal point (Huron 1996 contour typology) with an original expectancy score; original implementation",
         {"focal_position", 0.4, 0.8, 0.65, "relative position of the focal high note in each phrase"}, phraseArch},
        {"expect_controlled_surprise", "Expectation: controlled surprise",
         "High-expectancy line with exactly the requested number of surprising notes (score below 0.35) per phrase, each resolved by a note scoring at least 0.6.",
         "Expectation and surprise (Huron 2006, Sweet Anticipation) with an original expectancy score; original implementation",
         {"surprises", 0, 2, 1, "surprising notes per two-bar phrase", true}, controlledSurprise},
        {"expect_repetition_avoidance", "Expectation: repetition avoidance",
         "Expectancy-weighted line that never repeats an interval trigram within the window and never reuses a pitch among the previous three notes.",
         "Original repetition-avoidance rules over an original expectancy score; original implementation", {"window", 8, 32, 32, "notes within which an interval trigram may not recur", true}, repetitionAvoidance},
    };
    for (const auto& d : defs) {
        auto make = d.make;
        addStrategy(r, makeInfo(d.id, d.name, "expectation", lead, d.desc, d.prov, {d.param}),
                    [make](const StrategyInput& in, RandomStream& rng) -> R {
                        Variant v = make(in);
                        return generate(in, rng, v);
                    });
    }
}

}  // namespace mg::gen::expect
