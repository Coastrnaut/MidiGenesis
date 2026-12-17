// MG-226 voice-leading optimization (see voice_leading.h). Original implementation.
#include "midigenesis/generators/voice_leading.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <set>
#include <string>
#include <tuple>

#include "strategy_support.h"

namespace mg::gen::voicelead {

namespace {
constexpr double kInf = std::numeric_limits<double>::infinity();
int pcOf(int p) { return ((p % 12) + 12) % 12; }
bool contains(const std::vector<int>& v, int x) { return std::find(v.begin(), v.end(), x) != v.end(); }
}  // namespace

Result<std::vector<Voicing>> enumerateVoicings(const std::vector<int>& pcsIn, int root, int voices, int low, int high, bool rootInBass) {
    using R = Result<std::vector<Voicing>>;
    std::vector<int> pcs;
    for (int p : pcsIn) if (!contains(pcs, pcOf(p))) pcs.push_back(pcOf(p));
    if (pcs.empty() || voices < 1 || voices > 12) return R::fail("voicelead.infeasible", "a voicing needs chord tones and 1-12 voices");
    root = pcOf(root);
    const int wanted = std::min(voices, static_cast<int>(pcs.size()));
    std::vector<int> tones;
    for (int p = std::max(0, low); p <= std::min(127, high); ++p) if (contains(pcs, pcOf(p))) tones.push_back(p);
    std::vector<Voicing> out;
    Voicing cur;
    bool overflow = false;
    // Depth-first in ascending pitch order, so the result is lexicographically ordered.
    auto rec = [&](auto&& self, std::size_t from) -> void {
        if (overflow) return;
        if (static_cast<int>(cur.size()) == voices) {
            if (rootInBass && pcOf(cur.front()) != root) return;
            std::set<int> used;
            for (int p : cur) used.insert(pcOf(p));
            if (!used.count(root) || static_cast<int>(used.size()) != wanted) return;
            out.push_back(cur);
            if (out.size() > kMaxVoicings) overflow = true;
            return;
        }
        for (std::size_t i = from; i < tones.size(); ++i) {
            if (!cur.empty() && tones[i] - cur.back() > (cur.size() == 1 ? 19 : 12)) break;  // gap limit; tones ascend
            if (cur.empty() && rootInBass && pcOf(tones[i]) != root) continue;
            cur.push_back(tones[i]);
            self(self, i + 1);
            cur.pop_back();
            if (overflow) return;
        }
    };
    rec(rec, 0);
    if (overflow) return R::fail("voicelead.too_large", "more than " + std::to_string(kMaxVoicings) + " voicings for one chord; narrow the register");
    return out;
}

int movement(const Voicing& a, const Voicing& b) {
    int s = 0;
    for (std::size_t i = 0; i < a.size() && i < b.size(); ++i) s += std::abs(a[i] - b[i]);
    return s;
}

int bottleneck(const Voicing& a, const Voicing& b) {
    int m = 0;
    for (std::size_t i = 0; i < a.size() && i < b.size(); ++i) m = std::max(m, std::abs(a[i] - b[i]));
    return m;
}

double sequenceCost(const std::vector<Voicing>& seq, const Objective& o) {
    double c = 0;
    for (std::size_t k = 0; k < seq.size(); ++k) {
        c += o.nodePenalty(k, seq[k]);
        if (k > 0) c += movement(seq[k - 1], seq[k]) + o.edgePenalty(k, seq[k - 1], seq[k]);
    }
    return c;
}

Result<std::vector<Voicing>> optimise(const std::vector<std::vector<Voicing>>& cands, const Objective& o, const std::optional<Voicing>& first,
                                      const std::map<std::size_t, Voicing>& pins) {
    using R = Result<std::vector<Voicing>>;
    const std::size_t K = cands.size();
    if (K == 0) return std::vector<Voicing>{};
    // allowed[k]: candidate indices usable at chord k.
    std::vector<std::vector<std::size_t>> allowed(K);
    for (std::size_t k = 0; k < K; ++k) {
        auto pin = pins.find(k);
        if (pin != pins.end()) {
            auto it = std::find(cands[k].begin(), cands[k].end(), pin->second);
            if (it == cands[k].end() || !o.nodeOk(k, pin->second))
                return R::fail("voicelead.locked", "the locked voicing at chord " + std::to_string(k) + " breaks a voicing rule");
            allowed[k].push_back(static_cast<std::size_t>(it - cands[k].begin()));
        } else if (k == 0 && first) {
            auto it = std::find(cands[0].begin(), cands[0].end(), *first);
            if (it == cands[0].end() || !o.nodeOk(0, *first)) return R::fail("voicelead.infeasible", "the first voicing is not valid for the first chord");
            allowed[0].push_back(static_cast<std::size_t>(it - cands[0].begin()));
        } else {
            for (std::size_t j = 0; j < cands[k].size(); ++j) if (o.nodeOk(k, cands[k][j])) allowed[k].push_back(j);
        }
        if (allowed[k].empty()) return R::fail("voicelead.infeasible", "chord " + std::to_string(k) + " has no voicing satisfying the rules");
    }
    // Viterbi over the layered graph; strict improvement keeps the lowest predecessor index on ties.
    std::vector<std::vector<double>> cost(K);
    std::vector<std::vector<std::size_t>> back(K);
    for (std::size_t a : allowed[0]) cost[0].push_back(o.nodePenalty(0, cands[0][a]));
    back[0].assign(allowed[0].size(), 0);
    for (std::size_t k = 1; k < K; ++k) {
        cost[k].assign(allowed[k].size(), kInf);
        back[k].assign(allowed[k].size(), 0);
        for (std::size_t jj = 0; jj < allowed[k].size(); ++jj) {
            const Voicing& b = cands[k][allowed[k][jj]];
            double node = o.nodePenalty(k, b);
            for (std::size_t ii = 0; ii < allowed[k - 1].size(); ++ii) {
                if (cost[k - 1][ii] == kInf) continue;
                const Voicing& a = cands[k - 1][allowed[k - 1][ii]];
                if (!o.edgeOk(k, a, b)) continue;
                double c = cost[k - 1][ii] + movement(a, b) + o.edgePenalty(k, a, b) + node;
                if (c < cost[k][jj]) { cost[k][jj] = c; back[k][jj] = ii; }
            }
        }
    }
    std::size_t best = 0;
    for (std::size_t jj = 1; jj < cost[K - 1].size(); ++jj) if (cost[K - 1][jj] < cost[K - 1][best]) best = jj;
    if (cost[K - 1][best] == kInf) return R::fail("voicelead.infeasible", "no voicing sequence satisfies the rules across every chord change");
    std::vector<Voicing> seq(K);
    for (std::size_t k = K; k-- > 0;) {
        seq[k] = cands[k][allowed[k][best]];
        best = back[k][best];
    }
    return seq;
}

// ======================= strategies =======================
namespace {
using namespace mg::gen::detail;
using V = std::vector<Note>;
using RV = Result<V>;

struct ChordSlot { std::vector<int> pcs; int root; Tick start; Tick end; };

std::vector<ChordSlot> chordSlots(const StrategyInput& in) {
    Tick t0 = spanStart(in), t1 = spanEnd(in);
    std::vector<ChordSlot> v;
    for (const auto& c : in.ctx.chords) {  // chords are only read; locked chords are honoured by never editing them
        Tick s = std::max(t0, c.start), e = std::min(t1, c.start + c.duration);
        if (e > s && !c.pitchClasses.empty()) v.push_back({c.pitchClasses, c.root, s, e});
    }
    return v;
}

std::pair<int, int> effectiveRegister(int low, int high) {
    if (high - low <= kMaxRegister) return {low, high};
    int lo = low + (high - low - kMaxRegister) / 2;
    return {lo, lo + kMaxRegister};
}

double meanOf(const Voicing& v) { double s = 0; for (int p : v) s += p; return s / double(v.size()); }
int sgn(int x) { return (x > 0) - (x < 0); }

// Exact bottleneck-then-total assignment of old voices to new pitches, enumerating every matching (N <= 5: at
// most 120): the lexicographic minimum of (largest single-voice move, total move).
std::pair<int, int> assignmentCost(const Voicing& from, const Voicing& to) {
    std::vector<std::size_t> perm(to.size());
    for (std::size_t i = 0; i < perm.size(); ++i) perm[i] = i;
    std::pair<int, int> best = {std::numeric_limits<int>::max(), std::numeric_limits<int>::max()};
    do {
        int s = 0, mx = 0;
        for (std::size_t i = 0; i < from.size(); ++i) {
            int d = std::abs(from[i] - to[perm[i]]);
            s += d;
            mx = std::max(mx, d);
        }
        best = std::min(best, std::make_pair(mx, s));
    } while (std::next_permutation(perm.begin(), perm.end()));
    return best;
}

enum class Mode { Optimal, Greedy };
struct Config {
    bool rootInBass = false;
    Mode mode = Mode::Optimal;
    bool mergeHeld = false;
    bool needStrictContrary = false;
    int voices = 4;
    Objective obj;
};

RV voiceProgression(const StrategyInput& in, RandomStream& rng, const Config& cfg) {
    auto slots = chordSlots(in);
    if (slots.empty()) return RV::fail("voicelead.no_harmony", "the span holds no chord to voice");
    auto [lo, hi] = effectiveRegister(in.low, in.high);
    std::vector<std::vector<Voicing>> cands;
    for (std::size_t k = 0; k < slots.size(); ++k) {
        auto c = enumerateVoicings(slots[k].pcs, slots[k].root, cfg.voices, lo, hi, cfg.rootInBass);
        if (!c) return c.error();
        if (c.value().empty())
            return RV::fail("voicelead.infeasible", "chord " + std::to_string(k) + " has no valid " + std::to_string(cfg.voices) + "-voice voicing in the register");
        cands.push_back(std::move(c.value()));
    }
    // Seeded first voicing among the best candidates by (penalty, distance from centre, pitches).
    double centre = (lo + hi) / 2.0;
    std::vector<std::tuple<double, double, Voicing>> ranked;
    for (const auto& v : cands[0])
        if (cfg.obj.nodeOk(0, v)) ranked.emplace_back(cfg.obj.nodePenalty(0, v), std::abs(meanOf(v) - centre), v);
    if (ranked.empty()) return RV::fail("voicelead.infeasible", "no first voicing satisfies the rules");
    std::sort(ranked.begin(), ranked.end());
    std::size_t pool = std::min<std::size_t>(static_cast<std::size_t>(kFirstPool), ranked.size());
    Voicing first = std::get<2>(ranked[static_cast<std::size_t>(rng.below(pool))]);

    std::vector<Voicing> seq;
    if (cfg.mode == Mode::Greedy) {
        seq.push_back(first);
        for (std::size_t k = 1; k < cands.size(); ++k) {
            std::size_t best = 0;
            std::pair<int, int> bestCost = {std::numeric_limits<int>::max(), std::numeric_limits<int>::max()};
            for (std::size_t j = 0; j < cands[k].size(); ++j) {
                auto c = assignmentCost(seq.back(), cands[k][j]);
                if (c < bestCost) { bestCost = c; best = j; }
            }
            seq.push_back(cands[k][best]);
        }
    } else {
        auto r = optimise(cands, cfg.obj, first);
        if (!r) return r.error();
        seq = std::move(r.value());
    }
    if (cfg.needStrictContrary && seq.size() >= 2) {
        bool any = false;
        for (std::size_t k = 1; k < seq.size(); ++k)
            any = any || sgn(seq[k].front() - seq[k - 1].front()) * sgn(seq[k].back() - seq[k - 1].back()) == -1;
        if (!any) return RV::fail("voicelead.infeasible", "the smoothest admissible sequence has no strictly contrary outer motion");
    }
    // Render: one note per voice per chord; held common tones extend the previous note.
    V out;
    std::vector<std::size_t> lastNote(static_cast<std::size_t>(cfg.voices), 0);
    for (std::size_t k = 0; k < seq.size(); ++k) {
        for (std::size_t i = 0; i < seq[k].size(); ++i) {
            int vel = (i == 0 || i + 1 == seq[k].size()) ? 84 : 76;
            if (cfg.mergeHeld && k > 0 && seq[k][i] == seq[k - 1][i]) {
                Note& held = out[lastNote[i]];
                held.duration = slots[k].end - held.start;
                continue;
            }
            lastNote[i] = out.size();
            out.push_back({0, slots[k].start, slots[k].end - slots[k].start, seq[k][i], vel});
        }
    }
    std::stable_sort(out.begin(), out.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
    return out;
}

Config commonTone(const StrategyInput& in, const std::vector<ChordSlot>& slots) {
    Config c;
    c.mergeHeld = true;
    c.voices = static_cast<int>(in.param("voices"));
    c.obj.edgeOk = [slots](std::size_t k, const Voicing& a, const Voicing& b) {
        for (std::size_t i = 0; i < a.size(); ++i)
            if (contains(slots[k].pcs, pcOf(a[i])) && b[i] != a[i]) return false;  // shared pitch class: same pitch, same voice
        return true;
    };
    return c;
}
}  // namespace

void registerVoiceLeadingStrategies(GeneratorRegistry& r) {
    const std::vector<TrackRole> roles = {TrackRole::Piano, TrackRole::Chords, TrackRole::Pad, TrackRole::Strings};
    const ParamSpec voicesParam{"voices", 3, 5, 4, "number of voices per chord", true};
    auto add = [&](const char* id, const char* name, const char* desc, const char* prov, ParamSpec param, std::function<Config(const StrategyInput&)> make) {
        addStrategy(r, makeInfo(id, name, "voice_leading", roles, desc, prov, {param}),
                    [make](const StrategyInput& in, RandomStream& rng) -> RV { return voiceProgression(in, rng, make(in)); });
    };
    add("vl_shortest_path", "Voice-leading: shortest-path voicing",
        "Root-position voicings for every chord: after a seeded first voicing, exact dynamic programming minimises the total semitone movement of all voices over the span.",
        "Shortest paths by dynamic programming (Bellman 1957) over voice-leading distance (Tymoczko 2011); original implementation", voicesParam,
        [](const StrategyInput& in) { Config c; c.rootInBass = true; c.voices = static_cast<int>(in.param("voices")); return c; });
    add("vl_assignment_motion", "Voice-leading: assignment-based motion",
        "Free-inversion voicings; each chord change takes the next voicing whose optimal voice assignment (all matchings enumerated) has the smallest largest single-voice move, then the smallest total.",
        "Assignment and bottleneck assignment problems (Kuhn 1955; Gross 1959) applied to voice-leading distance; original implementation", voicesParam,
        [](const StrategyInput& in) { Config c; c.mode = Mode::Greedy; c.voices = static_cast<int>(in.param("voices")); return c; });
    add("vl_common_tone", "Voice-leading: common-tone retention",
        "Every pitch class shared by consecutive chords is held in the same voice as one tied note; the other voices move as little as possible overall.",
        "Common-tone rule of four-part-writing pedagogy; exact dynamic programming; original implementation", voicesParam,
        [](const StrategyInput& in) { return commonTone(in, chordSlots(in)); });
    add("vl_contrary_outer", "Voice-leading: contrary outer voices",
        "Smoothest voicings in which bass and soprano never move in the same direction, oblique motion is penalised and at least one change is strictly contrary.",
        "Contrary outer-voice motion (Fux 1725; four-part-writing pedagogy) with original penalties; original implementation", voicesParam,
        [](const StrategyInput& in) {
            Config c;
            c.voices = static_cast<int>(in.param("voices"));
            c.needStrictContrary = true;
            c.obj.edgeOk = [](std::size_t, const Voicing& a, const Voicing& b) {
                int l = sgn(b.front() - a.front()), h = sgn(b.back() - a.back());
                return !(l != 0 && l == h);
            };
            c.obj.edgePenalty = [](std::size_t, const Voicing& a, const Voicing& b) { return (b.front() != a.front()) != (b.back() != a.back()) ? 3.0 : 0.0; };
            return c;
        });
    add("vl_register_aware", "Voice-leading: register-aware voicing",
        "Four-voice voicings whose mean pitch stays within 4 semitones of a register target, with a low-interval limit (gaps of at least 7 below MIDI 52), smoothly connected.",
        "Low-interval limits and register balance (orchestration pedagogy) with original thresholds; original implementation",
        {"register", 0.2, 0.8, 0.3, "target mean pitch as a fraction of the register"},
        [](const StrategyInput& in) {
            Config c;
            auto [lo, hi] = effectiveRegister(in.low, in.high);
            double T = lo + in.param("register") * (hi - lo);
            c.obj.nodeOk = [T](std::size_t, const Voicing& v) {
                if (std::abs(meanOf(v) - T) > 4.0) return false;
                for (std::size_t i = 1; i < v.size(); ++i) if (v[i - 1] < kLowIntervalPitch && v[i] - v[i - 1] < kLowIntervalMin) return false;
                return true;
            };
            c.obj.nodePenalty = [T](std::size_t, const Voicing& v) { return 2.0 * std::abs(meanOf(v) - T); };
            return c;
        });
    add("vl_spacing_targets", "Voice-leading: spacing targets",
        "Four-voice voicings whose outer span stays within 2 semitones of a target set by the spacing parameter (close to open), smoothly connected.",
        "Open and close spacing (keyboard-harmony pedagogy) with an original span formula; original implementation",
        {"spacing", 0.0, 1.0, 0.7, "0 = close (4 semitones per gap), 1 = open (7 per gap)"},
        [](const StrategyInput& in) {
            Config c;
            int S = static_cast<int>(std::lround((c.voices - 1) * (4.0 + 3.0 * in.param("spacing"))));
            c.obj.nodeOk = [S](std::size_t, const Voicing& v) { return std::abs(v.back() - v.front() - S) <= 2; };
            c.obj.nodePenalty = [S](std::size_t, const Voicing& v) { return 2.0 * std::abs(v.back() - v.front() - S); };
            return c;
        });
}

}  // namespace mg::gen::voicelead
