// MG-233 percussion composition (see percussion_composition.h). Original implementation.
#include "midigenesis/generators/percussion_composition.h"

#include <algorithm>
#include <map>
#include <set>

#include "../strategy_support.h"

namespace mg::gen::perc {

namespace {
using namespace mg::gen::detail;
using V = std::vector<Note>;
using RV = Result<V>;

// Kit keys (shared ones from gm::).
constexpr int Kick = gm::Kick, Snare = gm::Snare, ClosedHat = gm::ClosedHat, PedalHat = gm::PedalHat, OpenHat = gm::OpenHat,
              Crash = gm::Crash, Ride = gm::Ride, LowFloorTom = 41, HighFloorTom = 43, LowTom = gm::LowTom, LowMidTom = gm::MidTom,
              HiMidTom = 48, HighTom = gm::HighTom, Cowbell = 56, HighWood = 76, LowWood = 77;
const int kTomsHighToLow[6] = {HighTom, HiMidTom, LowMidTom, LowTom, HighFloorTom, LowFloorTom};

struct Grid {
    const StrategyInput& in;
    Tick t0 = 0, step = 0;
    int N = 0, beats = 0, spb = 0;  // steps per bar, beats per bar, steps per beat
};
// (global step, key) -> velocity; at most one hit per key per step by construction.
using Hits = std::map<std::pair<int, int>, int>;

struct Builder {
    const Grid& g;
    Hits h;
    void add(int bar, int s, int key, int vel) { h[{bar * g.N + s, key}] = std::clamp(vel, 1, 127); }
    void remove(int bar, int s, int key) { h.erase({bar * g.N + s, key}); }
    bool has(int bar, int s, int key) const { return h.count({bar * g.N + s, key}) > 0; }
};

Result<Grid> makeGrid(const StrategyInput& in) {
    using R = Result<Grid>;
    if (in.bars < kMinBars) return R::fail("percussion.infeasible", "percussion composition needs at least two bars");
    if (in.low > kLowestKey || in.high < kHighestKey) return R::fail("percussion.infeasible", "the register must contain GM percussion keys 35..81");
    Grid g{in};
    g.t0 = in.ctx.barTick(in.startBar);
    g.beats = in.ctx.timeMap.meterAtBar(in.startBar).numerator;
    Tick beat = in.ctx.timeMap.ticksPerBeat(in.startBar);
    g.step = beat / (g.beats == 6 ? 2 : 4);
    g.N = static_cast<int>((in.ctx.barTick(in.startBar + 1) - g.t0) / g.step);
    g.spb = static_cast<int>(beat / g.step);
    return g;
}

int pick(RandomStream& rng, int n) { return static_cast<int>(rng.below(static_cast<std::uint64_t>(n))); }

void hatsOnBeats(Builder& b, int bar) { for (int s = 0; s < b.g.N; s += b.g.spb) b.add(bar, s, ClosedHat, 70); }

// ---------------- call and response ----------------
void callResponse(Builder& b, RandomStream& rng) {
    const Grid& g = b.g;
    for (int bar = 0; bar < g.in.bars; bar += 2) {
        int count = 4 + pick(rng, 4);
        std::vector<int> steps;
        for (int s = 1; s < g.N; ++s) steps.push_back(s);
        rng.shuffle(steps);
        steps.resize(static_cast<std::size_t>(std::min(count - 1, g.N - 1)));
        steps.push_back(0);
        std::sort(steps.begin(), steps.end());
        int snares = 0;
        for (int s : steps) {
            bool kick = s == 0 || rng.chance(0.5);
            b.add(bar, s, kick ? Kick : Snare, kick ? 105 : 100);
            if (bar + 1 < g.in.bars) b.add(bar + 1, s, kick ? LowFloorTom : (snares++ % 2 ? LowMidTom : HighTom), 100);
        }
        hatsOnBeats(b, bar);
        if (bar + 1 < g.in.bars) hatsOnBeats(b, bar + 1);
    }
}

// first half of a bar: kick on step 0, snare on the second beat, closed hi-hat every two steps
void halfGroove(Builder& b, int bar) {
    const Grid& g = b.g;
    b.add(bar, 0, Kick, 105);
    if (g.spb < g.N / 2) b.add(bar, g.spb, Snare, 100);
    for (int s = 0; s < g.N / 2; s += 2) b.add(bar, s, ClosedHat, 70);
}

// ---------------- orchestrated tom fills ----------------
void tomFill(Builder& b, RandomStream& rng) {
    const Grid& g = b.g;
    for (int bar = 0; bar < g.in.bars; ++bar) {
        halfGroove(b, bar);
        if (bar >= 1) b.add(bar, 0, Crash, 110);
        int k = 3 + pick(rng, 4);
        std::vector<int> idx = {0, 1, 2, 3, 4, 5};
        rng.shuffle(idx);
        idx.resize(static_cast<std::size_t>(k));
        std::sort(idx.begin(), idx.end());  // high to low
        int M = g.N - g.N / 2;
        for (int j = 0; j < M; ++j) {
            int tom = kTomsHighToLow[idx[static_cast<std::size_t>(j * k / M)]];
            b.add(bar, g.N / 2 + j, tom, 90 + 25 * j / std::max(1, M - 1));
        }
    }
}

// ---------------- brush-inspired accents ----------------
void brushAccents(Builder& b, RandomStream& rng) {
    const Grid& g = b.g;
    for (int bar = 0; bar < g.in.bars; ++bar)
        for (int beat = 0; beat < g.beats; ++beat) {
            int s0 = beat * g.spb;
            b.add(bar, s0, Ride, 60 + pick(rng, 11));
            bool accent = beat % 2 == 1;
            int v = 20 + pick(rng, 6);
            for (int s = s0; s < s0 + g.spb; ++s) {
                if (accent && s == s0) { b.add(bar, s, Snare, 96 + pick(rng, 15)); b.add(bar, s, PedalHat, 60); continue; }
                b.add(bar, s, Snare, v);
                v += 4 + pick(rng, 5);
            }
        }
}

// ---------------- breakbeat variation ----------------
using BarSet = std::map<std::pair<int, int>, int>;  // (step, key) -> velocity within one bar
BarSet baseBar(const Grid& g) {
    BarSet s;
    for (int k : {0, 3 * g.N / 8, 5 * g.N / 8}) s[{k, Kick}] = 110;
    for (int k : {g.N / 4, 3 * g.N / 4}) s[{k, Snare}] = 105;
    for (int k = 0; k < g.N; k += 2) s[{k, ClosedHat}] = 75;
    return s;
}
std::set<std::pair<int, int>> keysOf(const BarSet& s) { std::set<std::pair<int, int>> k; for (const auto& [x, v] : s) k.insert(x); return k; }
bool edit(const Grid& g, BarSet& s, RandomStream& rng) {
    switch (pick(rng, 4)) {
        case 0: {  // move a non-downbeat kick by one step
            std::vector<int> kicks;
            for (const auto& [k, v] : s) if (k.second == Kick && k.first != 0) kicks.push_back(k.first);
            if (kicks.empty()) return false;
            int from = kicks[static_cast<std::size_t>(pick(rng, static_cast<int>(kicks.size())))], to = from + (rng.chance(0.5) ? 1 : -1);
            if (to <= 0 || to >= g.N || s.count({to, Kick})) return false;
            s.erase({from, Kick});
            s[{to, Kick}] = 110;
            return true;
        }
        case 1: {  // ghost snare on an odd step
            std::vector<int> c;
            for (int k = 1; k < g.N; k += 2) if (!s.count({k, Snare})) c.push_back(k);
            if (c.empty()) return false;
            s[{c[static_cast<std::size_t>(pick(rng, static_cast<int>(c.size())))], Snare}] = 30 + pick(rng, 11);
            return true;
        }
        case 2: {  // open one closed hi-hat
            std::vector<int> c;
            for (const auto& [k, v] : s) if (k.second == ClosedHat) c.push_back(k.first);
            if (c.empty()) return false;
            int at = c[static_cast<std::size_t>(pick(rng, static_cast<int>(c.size())))];
            s.erase({at, ClosedHat});
            s[{at, OpenHat}] = 80;
            return true;
        }
        default: {  // add a kick on an empty even step
            std::vector<int> c;
            for (int k = 2; k < g.N; k += 2) if (!s.count({k, Kick})) c.push_back(k);
            if (c.empty()) return false;
            s[{c[static_cast<std::size_t>(pick(rng, static_cast<int>(c.size())))], Kick}] = 100;
            return true;
        }
    }
}
void breakbeatVariation(Builder& b, RandomStream& rng) {
    const Grid& g = b.g;
    const BarSet base = baseBar(g);
    BarSet prev;
    for (int bar = 0; bar < g.in.bars; ++bar) {
        BarSet cur = base;
        if (bar % 4 != 0) {
            for (int t = 0; t < 64; ++t) {
                BarSet c = base;
                int edits = 1 + pick(rng, 2), done = 0;
                for (int e = 0; e < 8 && done < edits; ++e) done += edit(g, c, rng) ? 1 : 0;
                auto kc = keysOf(c), kb = keysOf(base), kp = keysOf(prev);
                if (done >= 1 && kc != kb && kc != kp) { cur = c; break; }
            }
        }
        for (const auto& [k, v] : cur) b.add(bar, k.first, k.second, v);
        prev = cur;
    }
}

// ---------------- ostinato development ----------------
void ostinatoDevelopment(Builder& b, RandomStream& rng) {
    const Grid& g = b.g;
    int count = 3 + pick(rng, 4);
    std::vector<int> steps;
    for (int s = 1; s < g.N; ++s) steps.push_back(s);
    rng.shuffle(steps);
    steps.resize(static_cast<std::size_t>(std::min(count - 1, g.N - 1)));
    steps.push_back(0);
    const int inst[3] = {HighWood, LowWood, Cowbell};
    std::vector<std::pair<int, int>> figure;
    for (int s : steps) figure.push_back({s, inst[pick(rng, 3)]});
    for (int bar = 0; bar < g.in.bars; ++bar) {
        for (auto [s, k] : figure) b.add(bar, s, k, s == 0 ? 100 : 88);
        int stage = 4 * bar / g.in.bars;
        if (stage >= 1) { b.add(bar, 0, Kick, 105); b.add(bar, g.N / 2, Kick, 100); }
        if (stage >= 2) { b.add(bar, g.N / 4, Snare, 100); b.add(bar, 3 * g.N / 4, Snare, 100); }
        if (stage >= 3) for (int s = 0; s < g.N; s += 2) b.add(bar, s, ClosedHat, 70);
    }
}

// ---------------- phrase-boundary fills ----------------
void boundaryFills(Builder& b, RandomStream& rng) {
    const Grid& g = b.g;
    int L = g.in.bars >= 4 ? 4 : 2;
    const int fill[7] = {Snare, HighTom, HiMidTom, LowMidTom, LowTom, HighFloorTom, LowFloorTom};
    for (int bar = 0; bar < g.in.bars; ++bar) {
        bool final = (bar + 1) % L == 0 || bar == g.in.bars - 1;
        if (bar % L == 0 && bar >= 1) b.add(bar, 0, Crash, 110);
        b.add(bar, 0, Kick, 105);
        b.add(bar, g.N / 4, Snare, 100);
        for (int s = 0; s < g.N / 2; s += 2) b.add(bar, s, ClosedHat, 70);
        if (!final) {
            b.add(bar, g.N / 2, Kick, 100);
            b.add(bar, 3 * g.N / 4, Snare, 100);
            for (int s = g.N / 2; s < g.N; s += 2) b.add(bar, s, ClosedHat, 70);
            continue;
        }
        int M = g.N - g.N / 2;
        std::vector<int> keys;
        for (int j = 0; j < M; ++j) keys.push_back(fill[pick(rng, 7)]);
        if (std::all_of(keys.begin(), keys.end(), [&](int k) { return k == keys.front(); })) keys.back() = keys.front() == Snare ? LowFloorTom : Snare;
        for (int j = 0; j < M; ++j) b.add(bar, g.N / 2 + j, keys[static_cast<std::size_t>(j)], 70 + 45 * j / std::max(1, M - 1));
    }
}

using Fn = void (*)(Builder&, RandomStream&);
const std::map<std::string, Fn>& builders() {
    static const std::map<std::string, Fn> m = {
        {"pc_call_response", callResponse},           {"pc_tom_fill", tomFill},
        {"pc_brush_accents", brushAccents},           {"pc_breakbeat_variation", breakbeatVariation},
        {"pc_ostinato_development", ostinatoDevelopment}, {"pc_phrase_boundary_fills", boundaryFills},
    };
    return m;
}
}  // namespace

const std::vector<KitEntry>& kitMap() {
    static const std::vector<KitEntry> k = {
        {"kick", Kick, 0},           {"side stick", 37, 0},          {"snare", Snare, 0},        {"low floor tom", LowFloorTom, 1},
        {"closed hi-hat", ClosedHat, 0}, {"high floor tom", HighFloorTom, 2}, {"pedal hi-hat", PedalHat, 0}, {"low tom", LowTom, 3},
        {"open hi-hat", OpenHat, 0}, {"low-mid tom", LowMidTom, 4},  {"hi-mid tom", HiMidTom, 5}, {"crash", Crash, 0},
        {"high tom", HighTom, 6},    {"ride", Ride, 0},              {"cowbell", Cowbell, 0},     {"high wood block", HighWood, 0},
        {"low wood block", LowWood, 0}};
    return k;
}

RV percussionHits(const std::string& id, const StrategyInput& in, RandomStream& rng) {
    auto it = builders().find(id);
    if (it == builders().end()) return RV::fail("percussion.unknown_strategy", "no percussion strategy '" + id + "'");
    auto g = makeGrid(in);
    if (!g) return g.error();
    Builder b{g.value(), {}};
    it->second(b, rng);
    V out;
    for (const auto& [k, v] : b.h) out.push_back({0, g.value().t0 + k.first * g.value().step, g.value().step / 2, k.second, v});
    return out;  // ordered by (start, key)
}

void registerPercussionCompositionStrategies(GeneratorRegistry& r) {
    const std::vector<TrackRole> roles = {TrackRole::Drums, TrackRole::Percussion};
    struct Def { const char* id; const char* name; const char* desc; };
    const Def defs[] = {
        {"pc_call_response", "Percussion: call and response",
         "Two-bar units: a kick/snare call answered by the same rhythm on toms, over hi-hat beats (GM keys)."},
        {"pc_tom_fill", "Percussion: orchestrated tom fills",
         "Half-bar groove then a tom run across three to six toms from high to low, crash on each following bar."},
        {"pc_brush_accents", "Percussion: brush-inspired accents",
         "Soft snare strokes on every step swelling within each beat, accented odd beats with pedal hi-hat, ride on beats."},
        {"pc_breakbeat_variation", "Percussion: breakbeat variation",
         "An original base bar restated every four bars and varied in between by one or two small edits."},
        {"pc_ostinato_development", "Percussion: ostinato development",
         "A fixed wood-block/cowbell ostinato while kick, snare and hi-hat enter in stages."},
        {"pc_phrase_boundary_fills", "Percussion: phrase-boundary fills",
         "Groove inside four-bar phrases, snare/tom fills only in each phrase's last half bar, crash on the next phrase."},
    };
    for (const auto& d : defs) {
        std::string id = d.id;
        addStrategy(r, makeInfo(d.id, d.name, "drums", roles, d.desc,
                                "Drumming practice (general concepts); General MIDI percussion keys (S086, table not document-verified); original implementation"),
                    [id](const StrategyInput& in, RandomStream& rng) -> RV { return percussionHits(id, in, rng); });
    }
}

}  // namespace mg::gen::perc
