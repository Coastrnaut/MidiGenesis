// MG-038..MG-048, MG-050: Euclidean rhythm, groove, polyrhythm, drums, bass, arpeggiator, accompaniment,
// pads, orchestration, section grammar, transitions and humanization.
#include <algorithm>
#include <cctype>
#include <cmath>
#include <map>
#include <set>
#include <sstream>

#include "midigenesis/generators/generators.h"
#include "midigenesis/generators/performance_edit.h"
#include "midigenesis/core/portable_math.h"  // MG-1246

namespace mg::gen {

using theory::pc;

// ---------------- MG-038 ----------------
std::vector<bool> euclidean(int k, int n, int rotation) {
    std::vector<bool> p(static_cast<std::size_t>(std::max(0, n)), false);
    if (n <= 0) return p;
    for (int i = 0; i < n; ++i) p[static_cast<std::size_t>(i)] = k > 0 && ((static_cast<long long>(i) * k) % n) < std::min(k, n);
    if (k >= n) std::fill(p.begin(), p.end(), true);
    std::vector<bool> r(p.size());
    int rot = ((rotation % n) + n) % n;
    for (int i = 0; i < n; ++i) r[static_cast<std::size_t>((i + rot) % n)] = p[static_cast<std::size_t>(i)];
    return r;
}

std::string patternString(const std::vector<bool>& p) {
    std::string s;
    for (bool b : p) s += b ? 'x' : '.';
    return s;
}

// ---------------- MG-039 ----------------
const std::vector<GrooveTemplate>& grooveTemplates() {
    static const std::vector<GrooveTemplate> g = {
        {"straight", {0.0, 0.0}, {1.0, 1.0}, 2},
        {"swing_8th", {0.0, 1.0 / 3.0}, {1.0, 0.9}, 2},
        {"shuffle", {0.0, 0.5}, {1.1, 0.85}, 2},
        {"swing_16th", {0.0, 1.0 / 3.0, 0.0, 1.0 / 3.0}, {1.0, 0.85, 0.95, 0.85}, 4},
        {"mpc_58", {0.0, 0.16, 0.0, 0.16}, {1.0, 0.9, 0.95, 0.9}, 4},
        {"pushed", {0.0, -0.12, 0.0, -0.12}, {1.05, 0.95, 1.0, 0.95}, 4},
        {"laid_back", {0.08, 0.12, 0.08, 0.12}, {1.0, 0.9, 0.95, 0.9}, 4},
    };
    return g;
}

Result<GrooveTemplate> findGroove(const std::string& name) {
    for (const auto& g : grooveTemplates())
        if (g.name == name) return g;
    return Result<GrooveTemplate>::fail("gen.unknown_groove", "unknown groove '" + name + "'");
}

std::vector<Note> applyGroove(const std::vector<Note>& notes, const GrooveTemplate& g, double amount, const Context& ctx) {
    std::vector<Note> out = notes;
    if (amount == 0.0) return out;
    for (auto& n : out) {
        auto pos = ctx.timeMap.tickToBar(n.start);
        Tick barStart = n.start - pos.tickInBar, barEnd = barStart + ctx.timeMap.ticksPerBar(pos.bar);
        Tick step = ctx.timeMap.ticksPerBeat(pos.bar) / g.stepsPerBeat;
        if (step <= 0 || pos.tickInBar % step != 0) continue;
        std::size_t idx = static_cast<std::size_t>((pos.tickInBar / step) % g.stepsPerBeat);
        Tick shift = static_cast<Tick>(std::lround(g.offsets[idx] * amount * double(step)));
        n.start = std::clamp<Tick>(n.start + shift, barStart, barEnd - 1);
        if (n.end() > barEnd) n.duration = std::max<Tick>(1, barEnd - n.start);
        double accent = 1.0 + (g.accents[idx] - 1.0) * amount;
        n.velocity = std::clamp(static_cast<int>(std::lround(n.velocity * accent)), 1, 127);
    }
    return out;
}

// ---------------- MG-040 ----------------
Result<std::vector<PolyLayer>> polyrhythm(const std::vector<int>& ratios, Tick cycle) {
    std::vector<PolyLayer> out;
    if (ratios.empty() || cycle <= 0) return Result<std::vector<PolyLayer>>::fail("gen.bad_poly", "ratios and a positive cycle are required");
    for (int r : ratios) {
        if (r <= 0) return Result<std::vector<PolyLayer>>::fail("gen.bad_poly", "ratio must be positive");
        if (cycle % r != 0) return Result<std::vector<PolyLayer>>::fail("gen.inexact_poly", "cycle of " + std::to_string(cycle) + " ticks is not divisible by " + std::to_string(r));
        PolyLayer l{r, {}};
        for (int i = 0; i < r; ++i) l.onsets.push_back(i * (cycle / r));
        out.push_back(l);
    }
    return out;
}

Result<std::vector<Tick>> additiveMeter(const std::vector<int>& groups, Tick unit) {
    std::vector<Tick> out;
    Tick t = 0;
    for (int g : groups) {
        if (g <= 0) return Result<std::vector<Tick>>::fail("gen.bad_meter", "additive groups must be positive");
        out.push_back(t);
        t += g * unit;
    }
    return out;
}

// ---------------- MG-041 ----------------
std::vector<std::string> drumStyles() { return {"four_on_floor", "breakbeat", "half_time", "rock", "broken_beat", "ambient_pulse"}; }

template<class Sink>
static Status drumAccents(const DrumSpec& s, const Context& ctx, RandomStream& rng, Sink emitHit) {
    auto styles = drumStyles();
    if (std::find(styles.begin(), styles.end(), s.style) == styles.end()) return Status::fail("gen.unknown_style", "unknown drum style '" + s.style + "'");
    if (s.bars <= 0) return Status::fail("gen.bad_spec", "bars must be positive");
    // MG-653 (R6-015): no energy dead zone. Besides the pattern thresholds below, energy scales every hit velocity
    // continuously around the default 0.7 (factor exactly 1 there, so default outputs are unchanged); velocityScale
    // is the explicit loudness parameter. The random draws are unchanged, so onsets and keys depend only on the thresholds.
    const double gain = (s.energyVelocity ? 1.0 + 0.5 * (s.energy - 0.7) : 1.0) * s.velocityScale;
    auto hit = [&](Tick t, int pitch, int vel) {
        const int v = gain == 1.0 ? vel : static_cast<int>(std::lround(vel * gain));
        emitHit(t, pitch, std::clamp(v, 1, 127));
    };
    for (int b = s.startBar; b < s.startBar + s.bars; ++b) {
        Tick t0 = ctx.barTick(b);
        // MG-1645: steps are sixteenths in a compound bar too: B = 6 of them make a dotted beat, otherwise B = 4.
        const bool compound = ctx.compound(b);
        const int B = compound ? 6 : 4;
        Tick step = ctx.timeMap.ticksPerBeat(b) / (compound ? 2 : 4);
        int steps = static_cast<int>(ctx.timeMap.ticksPerBar(b) / step);
        bool fillBar = s.fillAtEnd && b == s.startBar + s.bars - 1;
        const int beats = steps / B;
        int lastNormal = !fillBar ? steps : compound ? (beats - beats / 2) * B : steps / 2;  // the fill takes whole dotted beats
        auto st = [&](int i) { return t0 + i * step; };
        if (b == s.startBar && s.energy > 0.5) hit(st(0), gm::Crash, 100);
        std::vector<bool> kick(static_cast<std::size_t>(steps)), snare(static_cast<std::size_t>(steps)), hat(static_cast<std::size_t>(steps));
        std::vector<bool> open(static_cast<std::size_t>(steps)), ride(static_cast<std::size_t>(steps));
        for (int i = 0; i < steps; ++i) {
            std::size_t u = static_cast<std::size_t>(i);
            if (compound && s.style != "ambient_pulse") {
                // The same patterns on dotted beats: backbeat on every second beat, hats on the eighths.
                const bool backbeat = i % (2 * B) == B;
                snare[u] = backbeat;
                hat[u] = i % 2 == 0;
                if (s.style == "four_on_floor") {
                    kick[u] = i % B == 0;
                    hat[u] = (i % 2 == 0 && i % B != 0) || (s.energy > 0.8 && i % 2 == 1);
                    open[u] = s.energy > 0.6 && i % (2 * B) == B + 4;
                } else if (s.style == "breakbeat") {
                    kick[u] = i == 0 || i == 2 * B + 4 || (i == B + 4 && s.energy > 0.6);
                } else if (s.style == "half_time") {
                    kick[u] = i == 0 || (i == 4 && s.energy > 0.5);
                    snare[u] = i == (beats + 1) / 2 * B;
                } else if (s.style == "rock") {
                    kick[u] = i % (2 * B) == 0 || (i == 2 * B + 4 && s.energy > 0.6);
                } else {  // broken_beat
                    kick[u] = euclidean(5, steps)[u];
                    hat[u] = euclidean(7, steps, 2)[u];
                }
            } else if (s.style == "four_on_floor") {
                kick[u] = i % 4 == 0;
                snare[u] = i % 8 == 4;
                hat[u] = i % 4 == 2 || (s.energy > 0.8 && i % 2 == 1);
                open[u] = s.energy > 0.6 && i % 8 == 6;
            } else if (s.style == "breakbeat") {
                kick[u] = i == 0 || i == 10 || (i == 7 && s.energy > 0.6);
                snare[u] = i == 4 || i == 12;
                hat[u] = i % 2 == 0;
            } else if (s.style == "half_time") {
                kick[u] = i == 0 || (i == 6 && s.energy > 0.5);
                snare[u] = i == 8;
                hat[u] = i % 2 == 0;
            } else if (s.style == "rock") {
                kick[u] = i == 0 || i == 8 || (i == 10 && s.energy > 0.6);
                snare[u] = i == 4 || i == 12;
                hat[u] = i % 2 == 0;
            } else if (s.style == "broken_beat") {
                kick[u] = euclidean(5, steps)[u];
                snare[u] = i == 4 || i == 12;
                hat[u] = euclidean(7, steps, 2)[u];
            } else {  // ambient_pulse
                kick[u] = i == 0;
                ride[u] = i % B == 0;
            }
        }
        // Rules 2 (MG-1550): the open hat replaces the closed hat on its step (one hi-hat, one sound at a time).
        // Rules 2 (MG-1493): below energy 0.5 the pattern thins, stepwise and the same way in every style:
        //   under 0.5:  no closed hat between the eighth notes (the 2nd and 4th sixteenth of each beat);
        //   under 0.35: closed hats and kicks only on the beats (so four_on_floor, whose hats are off the beats, has
        //               none), no open hats, ride on beats 1 and 3;
        //   under 0.2:  closed hats on beats 1 and 3, one kick per bar (the downbeat), only the bar's last snare
        //               (beat 4 in 4/4), the ride only on beat 1.
        // In whole 4/4 bars energy 0, 0.25 and 0.5 differ in hit count, fewer at lower energy, in every style. They
        // can be equal in short metres or parts: ambient_pulse at 0 and 0.25 in 2/4 or in a one-bar part with a
        // closing fill, and every style in a one-bar 2/4 part with a fill.
        if (s.rules >= 2) {
            int lastSnare = -1;
            for (int i = 0; i < steps; ++i)
                if (snare[static_cast<std::size_t>(i)]) lastSnare = i;
            for (int i = 0; i < steps; ++i) {
                std::size_t u = static_cast<std::size_t>(i);
                if (open[u]) hat[u] = false;
                if (s.energy < 0.5 && i % 2 == 1) hat[u] = false;
                if (s.energy < 0.35) {
                    if (i % B != 0) hat[u] = kick[u] = false;
                    open[u] = false;
                    if (i % (2 * B) != 0) ride[u] = false;
                }
                if (s.energy < 0.2) {
                    if (i % (2 * B) != 0) hat[u] = false;
                    if (i != 0) kick[u] = ride[u] = false;
                    if (i != lastSnare) snare[u] = false;
                }
            }
        }
        for (int i = 0; i < lastNormal; ++i) {
            std::size_t u = static_cast<std::size_t>(i);
            bool beat = i % B == 0;
            if (kick[u]) hit(st(i), gm::Kick, (beat ? 110 : 95) + rng.range(-5, 5));
            if (snare[u]) hit(st(i), s.style == "four_on_floor" ? gm::Clap : gm::Snare, 105 + rng.range(-6, 6));
            if (hat[u]) hit(st(i), gm::ClosedHat, (i % 2 == 0 ? 80 : 65) + rng.range(-8, 8));
            if (open[u]) hit(st(i), gm::OpenHat, 75 + rng.range(-5, 5));
            if (ride[u]) hit(st(i), gm::Ride, 60 + rng.range(-5, 5));
            // Rules 2: the ghost-note chance scales with energy below 0.5 and is 0 under 0.2. Rules 1 keeps the exact
            // expression and evaluation order of before (the same random draws), so stored songs are unchanged.
            const double ghost = s.rules >= 2 && s.energy < 0.5 ? (s.energy < 0.2 ? 0.0 : s.ghostNotes * s.energy / 0.5) : s.ghostNotes;
            if (!snare[u] && !kick[u] && i % 2 == 1 && rng.chance(ghost) && s.style != "ambient_pulse") hit(st(i), gm::Snare, 30 + rng.range(0, 12));
        }
        if (fillBar) {
            if (kick[0] || true) {}
            const int toms[] = {gm::HighTom, gm::HighTom, gm::MidTom, gm::MidTom, gm::LowTom, gm::LowTom, gm::Snare, gm::Snare};
            for (int i = lastNormal; i < steps; ++i) {
                int k = (i - lastNormal) * 8 / std::max(1, steps - lastNormal);
                hit(st(i), toms[std::clamp(k, 0, 7)], 80 + (i - lastNormal) * 4);
            }
        }
    }
    return okStatus();
}

// Both modes visit the identical style rules and consume the same RNG stream.
// The edit sink cannot emit notes. It only records the style's accent at a grid position.
Result<std::vector<Note>> generateDrums(const DrumSpec& s, const Context& ctx, RandomStream& rng) {
    std::vector<Note> out;
    const auto st = drumAccents(s, ctx, rng, [&](Tick t, int pitch, int velocity) {
        out.push_back({0, t, 60, pitch, velocity});
    });
    if (!st) return st.error();
    std::stable_sort(out.begin(), out.end(), [](const Note& a, const Note& b) { return a.start < b.start; });
    return out;
}

Result<std::vector<Note>> editDrumPerformance(const DrumSpec& s, const Context& ctx,
                                              const std::vector<Note>& supplied, RandomStream& rng) {
    using Key = std::pair<int, Tick>;
    std::map<Key, std::size_t> target;
    std::set<Key> ambiguous;
    for (std::size_t i = 0; i < supplied.size(); ++i) {
        const auto& n = supplied[i];
        const auto pos = ctx.timeMap.tickToBar(n.start);
        const auto step = ctx.timeMap.ticksPerBeat(pos.bar) / (ctx.compound(pos.bar) ? 2 : 4);
        if (step < 1) return Result<std::vector<Note>>::fail("edit.grid","Invalid drum grid");
        const Tick grid = ((pos.tickInBar + step / 2) / step) * step;
        if (grid >= ctx.timeMap.ticksPerBar(pos.bar) || std::abs(pos.tickInBar - grid) > step / 8) continue;
        const Key key{n.pitch, ctx.barTick(pos.bar) + grid};
        if (!target.emplace(key, i).second) ambiguous.insert(key);
    }
    auto out = supplied;
    const auto st = drumAccents(s, ctx, rng, [&](Tick t, int pitch, int velocity) {
        const Key key{pitch, t};
        auto match = target.find(key);
        if (match != target.end() && !ambiguous.count(key)) out[match->second].velocity = velocity;
    });
    if (!st) return st.error();
    return out;
}

// ---------------- MG-042 ----------------
std::vector<std::string> bassStyles() { return {"root_fifth", "walking", "pedal", "syncopated", "arpeggiated", "octave"}; }

namespace {
int nearestPitchWithPc(int target, int pclass, int low, int high) {
    int best = -1;
    for (int p = low; p <= high; ++p)
        if (pc(p) == pc(pclass) && (best < 0 || std::abs(p - target) < std::abs(best - target))) best = p;
    return best;
}
std::vector<const ChordEvent*> chordsInBars(const Context& ctx, int startBar, int bars, std::vector<ChordEvent>& synthetic) {
    std::vector<const ChordEvent*> out;
    for (int b = startBar; b < startBar + bars; ++b) {
        const ChordEvent* ch = ctx.chordAt(ctx.barTick(b));
        if (!ch) {
            auto tonic = theory::romanToChord(theory::pc(ctx.key.tonic) >= 0 && (ctx.key.scale == "minor" || ctx.key.scale == "aeolian") ? "i" : "I", ctx.key);
            ChordEvent e;
            e.start = ctx.barTick(b);
            e.duration = ctx.timeMap.ticksPerBar(b);
            e.root = tonic.value().root;
            e.pitchClasses = tonic.value().pitchClasses();
            synthetic.push_back(e);
            out.push_back(nullptr);
        } else {
            out.push_back(ch);
        }
    }
    return out;
}
}  // namespace

// The same beat position chooses the gate and accent in both modes.
// An unmatched input onset in Edit mode has no corresponding style rule.
struct BassArticulation { Tick duration; int velocity; };
static std::optional<BassArticulation> bassArticulation(const std::string& style, Tick t, Tick bar, Tick beat,
                                                       bool compound, RandomStream& rng) {
    const Tick eighth = compound ? beat : beat / 2;
    if (compound) beat *= 3;
    if (beat < 4 || eighth < 1) return std::nullopt;
    if (style == "root_fifth") {
        const Tick first = compound ? (bar / beat + 1) / 2 * beat : bar / 2;
        if (t == 0) return BassArticulation{first - 20, 100};
        if (t == first) return BassArticulation{(compound ? bar - first : bar / 2) - 20, 90};
    } else if (style == "walking") {
        if (t % beat == 0) return BassArticulation{beat - 10, t == 0 ? 100 : 85 + rng.range(-5, 5)};
    } else if (style == "syncopated") {
        if (compound) {
            if (t % beat == 0) return BassArticulation{2 * eighth - 10, t == 0 ? 105 : 90};
            if (t % beat == 2 * eighth) return BassArticulation{eighth - 10, 80};
        } else {
            const Tick step = beat / 4;
            for (int k : {0, 3, 6, 10, 12, 14})
                if (t == k * step) return BassArticulation{2 * step - 10, t == 0 ? 105 : 85};
        }
    } else if (t % eighth == 0) {
        if (style == "pedal") return BassArticulation{eighth - 15, 85 + rng.range(-6, 6)};
        if (style == "arpeggiated") return BassArticulation{eighth - 15, t == 0 ? 100 : 80};
        if (style == "octave") return BassArticulation{eighth - 15, (t / eighth) % (compound ? 3 : 2) ? 80 : 100};
    }
    return std::nullopt;
}

Result<std::vector<Note>> editBassPerformance(const std::string& style, const Context& ctx,
                                              const std::vector<Note>& supplied, RandomStream& rng) {
    auto out = supplied;
    for (auto& n : out) {
        const auto p = ctx.timeMap.tickToBar(n.start);
        const Tick beat = ctx.timeMap.ticksPerBeat(p.bar);
        const Tick step = beat / (ctx.compound(p.bar) ? 2 : 4);
        if (step < 1) return Result<std::vector<Note>>::fail("edit.grid", "Invalid bass grid");
        const Tick snapped = (p.tickInBar + step / 2) / step * step;
        const Tick length = ctx.timeMap.ticksPerBar(p.bar);
        if (std::abs(snapped - p.tickInBar) > step / 8 || snapped >= length) continue;
        auto slot = bassArticulation(style, snapped, length, beat, ctx.compound(p.bar), rng);
        if (slot && slot->duration > 0) {
            n.duration = std::min(n.duration, slot->duration);
            n.velocity = slot->velocity;
        }
    }
    return out;
}

Result<std::vector<Note>> generateBass(const BassSpec& s, const Context& ctx, RandomStream& rng) {
    auto styles = bassStyles();
    if (std::find(styles.begin(), styles.end(), s.style) == styles.end()) return Result<std::vector<Note>>::fail("gen.unknown_style", "unknown bass style '" + s.style + "'");
    if (s.high - s.low < 12) return Result<std::vector<Note>>::fail("gen.bad_range", "bass range must span at least an octave");
    std::vector<Note> out;
    int prev = s.low + 7;
    std::vector<ChordEvent> synthetic;
    synthetic.reserve(static_cast<std::size_t>(s.bars));
    auto chords = chordsInBars(ctx, s.startBar, s.bars, synthetic);
    std::size_t synthIdx = 0;
    auto add = [&](Tick t, int p, int barNumber) {
        auto slot = bassArticulation(s.style, t - ctx.barTick(barNumber), ctx.timeMap.ticksPerBar(barNumber),
                                     ctx.timeMap.ticksPerBeat(barNumber), ctx.compound(barNumber), rng);
        if (!slot) return;
        if (!out.empty() && std::abs(p - out.back().pitch) > s.maxLeap) p = nearestPitchWithPc(out.back().pitch, p, s.low, s.high);
        out.push_back({0, t, slot->duration, std::clamp(p, s.low, s.high), std::clamp(slot->velocity, 1, 127)});
    };
    for (int i = 0; i < s.bars; ++i) {
        int b = s.startBar + i;
        const ChordEvent* ch = chords[static_cast<std::size_t>(i)] ? chords[static_cast<std::size_t>(i)] : &synthetic[synthIdx++];
        Tick t0 = ctx.barTick(b), bar = ctx.timeMap.ticksPerBar(b), beat = ctx.timeMap.ticksPerBeat(b);
        Tick eighth = beat / 2;
        const bool compound = ctx.compound(b);
        if (compound) {  // MG-1645: a beat is three eighths
            eighth = beat;
            beat *= 3;
        }
        int beats = static_cast<int>(bar / beat);
        int root = nearestPitchWithPc(out.empty() ? prev : out.back().pitch, ch->root, s.low, s.high - (s.style == "octave" ? 12 : 0));
        if (root < 0) root = nearestPitchWithPc(prev, ch->root, s.low, s.high);
        int fifth = root + 7 <= s.high ? root + 7 : root - 5;
        const ChordEvent* next = (i + 1 < s.bars) ? (chords[static_cast<std::size_t>(i + 1)] ? chords[static_cast<std::size_t>(i + 1)] : nullptr) : nullptr;
        if (s.style == "root_fifth") {
            const Tick first = compound ? (beats + 1) / 2 * beat : bar / 2;
            add(t0, root, b);
            add(t0 + first, fifth, b);
        } else if (s.style == "walking") {
            int target = next ? nearestPitchWithPc(root, next->root, s.low, s.high) : root;
            add(t0, root, b);
            for (int k = 1; k < beats; ++k) {
                int p;
                if (k == beats - 1) p = target + (target > root ? -1 : 1);  // chromatic approach
                else {
                    int tone = ch->pitchClasses[static_cast<std::size_t>(k % ch->pitchClasses.size())];
                    p = nearestPitchWithPc(root + (target >= root ? 3 * k : -3 * k), tone, s.low, s.high);
                }
                add(t0 + k * beat, std::clamp(p, s.low, s.high), b);
            }
        } else if (s.style == "pedal") {
            int tonic = nearestPitchWithPc(s.low + 6, ctx.key.tonic, s.low, s.high);
            for (Tick t = t0; t < t0 + bar; t += eighth) add(t, tonic, b);
        } else if (s.style == "syncopated" && compound) {
            for (int k = 0; k < beats; ++k) {  // on the beat and on its third eighth
                const int high = root + 12 <= s.high ? root + 12 : fifth;
                add(t0 + k * beat, k % 2 ? fifth : root, b);
                add(t0 + k * beat + 2 * eighth, k % 2 ? high : root, b);
            }
        } else if (s.style == "syncopated") {
            const int stepsOn[] = {0, 3, 6, 10, 12, 14};
            Tick st = beat / 4;
            for (int k : stepsOn) {
                if (k * st >= bar) break;
                int p = (k == 6 || k == 14) ? root + 12 <= s.high ? root + 12 : fifth : (k == 10 ? fifth : root);
                add(t0 + k * st, p, b);
            }
        } else if (s.style == "arpeggiated") {
            int idx = 0;
            for (Tick t = t0; t < t0 + bar; t += eighth, ++idx) {
                int tone = ch->pitchClasses[static_cast<std::size_t>(idx % ch->pitchClasses.size())];
                int p = idx == 0 ? root : nearestPitchWithPc(root + 4 * (idx % 3), tone, s.low, s.high);
                add(t, p, b);
            }
        } else {  // octave
            int idx = 0;
            const int group = compound ? 3 : 2;  // the low root on the first eighth of every beat
            for (Tick t = t0; t < t0 + bar; t += eighth, ++idx) add(t, idx % group ? root + 12 : root, b);
        }
        prev = root;
    }
    return out;
}

// ---------------- MG-043 ----------------
std::vector<std::string> arpPatterns() { return {"up", "down", "updown", "downup", "converge", "diverge", "random", "evolving"}; }

static int arpSteps(const ArpSpec& s, const Context& ctx, int bar) {
    const int n = s.notesPerBeat;
    return ctx.compound(bar) && n > 1 && n % 3 != 0 ? (n + 1) / 2 * 3 : n;
}

static Tick arpStep(const ArpSpec& s, const Context& ctx, int bar) {
    return ctx.beatTicks(bar) * (ctx.compound(bar) ? 3 : 1) / arpSteps(s, ctx, bar);
}

static Tick arpGate(Tick step, double gate) {
    return std::max<Tick>(1, static_cast<Tick>(std::lround(double(step) * gate)));
}

static int arpPosition(const ArpSpec& s, std::string& pattern, int& lastBar, int bar,
                       int idx, int n, RandomStream& rng) {
    if (s.pattern == "evolving" && bar != lastBar) {
        const char* choices[] = {"up", "down", "updown", "converge"};
        pattern = choices[rng.below(4)];
    }
    lastBar = bar;
    int pos = 0;
    if (pattern == "up") pos = idx % n;
    else if (pattern == "down") pos = n - 1 - idx % n;
    else if (pattern == "updown" || pattern == "downup") {
        int cyc = std::max(1, 2 * n - 2);
        int k = idx % cyc;
        pos = k < n ? k : cyc - k;
        if (pattern == "downup") pos = n - 1 - pos;
    } else if (pattern == "converge" || pattern == "diverge") {
        std::vector<int> order;
        for (int lo = 0, hi = n - 1; lo <= hi; ++lo, --hi) { order.push_back(lo); if (lo != hi) order.push_back(hi); }
        if (pattern == "diverge") std::reverse(order.begin(), order.end());
        pos = order[static_cast<std::size_t>(idx % n)];
    } else {
        pos = static_cast<int>(rng.below(static_cast<std::uint64_t>(n)));
    }
    return pos;
}

int arpFallbackThird(const Context& ctx) {
    if (ctx.arpMajorThird) return 4;
    const Scale scale = ctx.scale();
    const auto has = [&](int interval) { return std::find(scale.intervals.begin(), scale.intervals.end(), interval) != scale.intervals.end(); };
    return has(3) && !has(4) ? 3 : 4;
}

Result<std::vector<Note>> generateArpeggio(const ArpSpec& s, const Context& ctx, RandomStream& rng) {
    auto pats = arpPatterns();
    if (std::find(pats.begin(), pats.end(), s.pattern) == pats.end()) return Result<std::vector<Note>>::fail("gen.unknown_pattern", "unknown arpeggio pattern '" + s.pattern + "'");
    if (!(s.gate > 0.0 && s.gate <= 1.0) || s.notesPerBeat < 1 || s.octaves < 1) return Result<std::vector<Note>>::fail("gen.bad_spec", "gate must be in (0,1], notesPerBeat and octaves >= 1");
    std::vector<Note> out;
    Tick t0 = ctx.barTick(s.startBar), t1 = ctx.barTick(s.startBar + s.bars);
    const int notesPerBeat = arpSteps(s, ctx, s.startBar);
    const Tick step = arpStep(s, ctx, s.startBar);
    std::string pattern = s.pattern;
    int idx = 0, lastBar = -1;
    const std::vector<int> tonicTriad{ctx.key.tonic, pc(ctx.key.tonic + arpFallbackThird(ctx)), pc(ctx.key.tonic + 7)};
    for (Tick t = t0; t < t1; t += step, ++idx) {
        const ChordEvent* ch = ctx.chordAt(t);
        std::vector<int> pcs = ch ? ch->pitchClasses : tonicTriad;
        int root = ch ? ch->root : ctx.key.tonic;
        std::vector<int> tones;
        int rootPitch = s.basePitch + pc(root - s.basePitch);
        for (int o = 0; o < s.octaves; ++o)
            for (int p : pcs) tones.push_back(rootPitch + 12 * o + pc(p - root));
        std::sort(tones.begin(), tones.end());
        int n = static_cast<int>(tones.size());
        int bar = ctx.timeMap.tickToBar(t).bar;
        const int pos = arpPosition(s, pattern, lastBar, bar, idx, n, rng);
        Tick dur = arpGate(step, s.gate);
        out.push_back({0, t, std::min(dur, t1 - t), tones[static_cast<std::size_t>(pos)], idx % notesPerBeat == 0 ? 95 : 78});
    }
    return out;
}

// Follow the existing pattern through the sounding voices. At each attack the
// pattern picks a voice to emphasize. No new voice, pitch or onset is produced.
Result<std::vector<Note>> editArpPerformance(const ArpSpec& s, const Context& ctx,
                                             const std::vector<Note>& supplied, RandomStream& rng) {
    auto out = supplied;
    std::map<Tick, std::vector<std::size_t>> groups;
    for (std::size_t i = 0; i < supplied.size(); ++i) groups[supplied[i].start].push_back(i);
    int idx = 0, lastBar = -1;
    std::string pattern = s.pattern;
    for (auto& [tick, voices] : groups) {
        std::stable_sort(voices.begin(), voices.end(), [&](auto a, auto b) { return out[a].pitch < out[b].pitch; });
        const int bar = ctx.timeMap.tickToBar(tick).bar;
        const auto slot = arpStep(s, ctx, bar);
        const int pos = arpPosition(s, pattern, lastBar, bar, idx++, static_cast<int>(voices.size()), rng);
        if (voices.size() < 2) continue;
        const int accentPitch = out[voices[static_cast<std::size_t>(pos)]].pitch;
        for (auto i : voices) {
            auto& note = out[i];
            if (note.pitch == accentPitch) note.velocity = std::max(note.velocity, 95);
            else {
                note.velocity = std::min(note.velocity, 78);
                note.duration = std::min(note.duration, arpGate(slot, s.gate));
            }
        }
    }
    return out;
}

// ---------------- MG-044 ----------------
std::vector<std::string> compStyles() { return {"block", "broken", "ostinato", "comping", "alberti"}; }

namespace {
std::vector<int> voicingInRange(const ChordEvent& ch, int low, int high) {
    std::vector<int> v;
    int base = (low + high) / 2 - 6;
    int rootPitch = base + pc(ch.root - base);
    for (int p : ch.pitchClasses) {
        int x = rootPitch + pc(p - ch.root);
        while (x > high) x -= 12;
        while (x < low) x += 12;
        if (x >= low && x <= high) v.push_back(x);
    }
    std::sort(v.begin(), v.end());
    v.erase(std::unique(v.begin(), v.end()), v.end());
    return v;
}
}  // namespace

template<class Sink>
static void chordArticulation(const CompSpec& s, Tick cs, Tick ce, Tick beat, bool compound,
                              const std::vector<int>& v, RandomStream& rng, Sink emitEvent) {
    const Tick eighth = compound ? beat : beat / 2, chordLength = compound ? 3 * beat : 2 * beat;
    if (s.style == "block") {
        for (Tick t = cs; t < ce; t += chordLength)
            for (int p : v) emitEvent(t, chordLength - 30, p, 80 + rng.range(-5, 5));
    } else if (s.style == "broken") {
        int k = 0;
        for (Tick t = cs; t < ce; t += eighth, ++k)
            emitEvent(t, eighth - 10, v[static_cast<std::size_t>(compound ? k % 6 : k) % v.size()], 75);
    } else if (s.style == "ostinato") {
        const bool fig[8] = {true, false, true, true, false, true, false, true};
        int top = v.back(), second = v.size() > 1 ? v[v.size() - 2] : v.back();
        int k = 0;
        for (Tick t = cs; t < ce; t += eighth, ++k) {
            if (compound && k % 3 != 1) emitEvent(t, eighth - 20, k % 3 ? second : top, 78);
            if (!compound && fig[k % 8]) emitEvent(t, eighth - 20, k % 2 ? second : top, 78);
        }
    } else if (s.style == "comping" && compound) {
        // Three of the six eighths of two beats; every choice marks at least one of the two dotted beats.
        static const int choices[4][3] = {{0, 2, 3}, {0, 3, 5}, {0, 2, 5}, {2, 3, 5}};
        const auto& on = choices[rng.range(0, 3)];
        int k = 0;
        for (Tick t = cs; t < ce; t += eighth, ++k)
            if (std::find(std::begin(on), std::end(on), k % 6) != std::end(on))
                for (int p : v) emitEvent(t, eighth - 20, p, 72 + rng.range(-8, 8));
    } else if (s.style == "comping") {
        auto rhythm = euclidean(5, 16, rng.range(0, 3));
        Tick st = beat / 4;
        for (Tick t = cs; t < ce; t += st) {
            std::size_t k = static_cast<std::size_t>(((t - cs) / st) % 16);
            if (rhythm[k]) for (int p : v) emitEvent(t, st + st / 2, p, 72 + rng.range(-8, 8));
        }
    } else {  // alberti: low, high, mid, high (compound: low, high, mid)
        std::vector<int> fig = {v.front(), v.back(), v[v.size() / 2], v.back()};
        const int size = compound ? 3 : 4;
        int k = 0;
        for (Tick t = cs; t < ce; t += eighth, ++k) emitEvent(t, eighth - 10, fig[static_cast<std::size_t>(k % size)], k % size == 0 ? 82 : 70);
    }
}

Result<std::vector<Note>> generateAccompaniment(const CompSpec& s, const Context& ctx, RandomStream& rng) {
    auto styles = compStyles();
    if (std::find(styles.begin(), styles.end(), s.style) == styles.end()) return Result<std::vector<Note>>::fail("gen.unknown_style", "unknown accompaniment style '" + s.style + "'");
    if (s.high - s.low < 12) return Result<std::vector<Note>>::fail("gen.bad_range", "accompaniment range must span an octave");
    std::vector<Note> out;
    std::vector<ChordEvent> synthetic;
    synthetic.reserve(static_cast<std::size_t>(s.bars));
    auto chords = chordsInBars(ctx, s.startBar, s.bars, synthetic);
    std::size_t si = 0;
    const ChordEvent* last = nullptr;
    for (int i = 0; i < s.bars; ++i) {
        const ChordEvent* ch = chords[static_cast<std::size_t>(i)] ? chords[static_cast<std::size_t>(i)] : &synthetic[si++];
        if (ch == last) continue;  // a chord spanning several bars is handled once
        last = ch;
        Tick cs = std::max(ch->start, ctx.barTick(s.startBar)), ce = std::min(ch->start + ch->duration, ctx.barTick(s.startBar + s.bars));
        Tick beat = ctx.beatTicks(0);
        const bool compound = ctx.compound(s.startBar + i);  // MG-1645: figures of three eighths
        auto v = voicingInRange(*ch, s.low, s.high);
        if (v.empty()) continue;
        auto emitNote = [&](Tick t, Tick d, int p, int vel) {
            if (t >= ce) return;
            out.push_back({0, t, std::max<Tick>(1, std::min(d, ce - t)), p, std::clamp(vel, 1, 127)});
        };
        chordArticulation(s, cs, ce, beat, compound, v, rng, emitNote);
    }
    return out;
}

Result<std::vector<Note>> editChordPerformance(const CompSpec& s, const Context& ctx,
                                               const std::vector<Note>& supplied, RandomStream& rng) {
    // Never infer a replacement chord. Match the pattern's own accents against
    // voices actually present in each bar, leaving unmatched events untouched.
    std::map<int, std::vector<std::size_t>> bars;
    for (std::size_t i = 0; i < supplied.size(); ++i) bars[ctx.timeMap.tickToBar(supplied[i].start).bar].push_back(i);
    auto out = supplied;
    for (const auto& [bar, indices] : bars) {
        const auto begin = ctx.barTick(bar), end = ctx.barTick(bar + 1);
        const Tick beat = ctx.beatTicks(bar);
        if (beat < 4) return Result<std::vector<Note>>::fail("edit.grid", "Invalid chord grid");
        std::vector<int> voices;
        std::map<std::pair<Tick,int>,std::size_t> targets;
        const Tick step = ctx.compound(bar) ? beat : beat / 4;
        for (const auto i : indices) {
            const auto& n = supplied[i];
            voices.push_back(n.pitch);
            const Tick nearest = begin + (n.start - begin + step / 2) / step * step;
            if (nearest >= end || std::abs(n.start - nearest) > step / 8) continue;
            auto [it, inserted] = targets.emplace(std::make_pair(nearest, n.pitch), i);
            if (!inserted) it->second = supplied.size();
        }
        std::stable_sort(voices.begin(), voices.end());
        voices.erase(std::unique(voices.begin(), voices.end()), voices.end());
        chordArticulation(s, begin, end, beat, ctx.compound(bar), voices, rng,
            [&](Tick t, Tick gate, int pitch, int level) {
                const auto it = targets.find({t,pitch});
                if (it == targets.end() || it->second == supplied.size()) return;
                auto& note = out[it->second];
                note.duration = std::min(note.duration, std::max<Tick>(1,gate));
                note.velocity = level;
            });
    }
    return out;
}

// ---------------- MG-045 ----------------
Result<std::vector<Note>> generatePad(const PadSpec& s, const Context& ctx, RandomStream& rng) {
    if (s.voices < 2 || s.voices > 6) return Result<std::vector<Note>>::fail("gen.bad_spec", "pad voices must be 2..6");
    if (s.high - s.low < 12) return Result<std::vector<Note>>::fail("gen.bad_range", "pad range must span an octave");
    std::vector<ChordEvent> synthetic;
    synthetic.reserve(static_cast<std::size_t>(s.bars));
    auto chordPtrs = chordsInBars(ctx, s.startBar, s.bars, synthetic);
    std::vector<ChordEvent> spans;
    std::size_t si = 0;
    for (int i = 0; i < s.bars; ++i) {
        const ChordEvent* ch = chordPtrs[static_cast<std::size_t>(i)] ? chordPtrs[static_cast<std::size_t>(i)] : &synthetic[si++];
        ChordEvent e = *ch;
        e.start = std::max(e.start, ctx.barTick(s.startBar));
        Tick end = std::min(ch->start + ch->duration, ctx.barTick(s.startBar + s.bars));
        e.duration = end - e.start;
        if (!spans.empty() && spans.back().start + spans.back().duration > e.start) continue;
        spans.push_back(e);
    }
    std::vector<theory::Chord> chords;
    for (const auto& e : spans) {
        theory::Chord c;
        c.root = e.root;
        c.quality.intervals.clear();
        for (int p : e.pitchClasses) c.quality.intervals.push_back(pc(p - e.root));
        chords.push_back(c);
    }
    theory::VoiceLeadingOptions opt;
    opt.voices.clear();
    int span = s.high - s.low;
    for (int v = 0; v < s.voices; ++v) {
        int lo = s.low + span * v / (s.voices + 1);
        int hi = s.low + span * (v + 2) / (s.voices + 1);
        opt.voices.push_back({lo, std::min(hi, s.high)});
    }
    opt.maxSpacing = 12;
    auto vl = theory::voiceLead(chords, opt);
    std::vector<Note> out;
    for (std::size_t i = 0; i < spans.size(); ++i) {
        std::vector<int> voicing;
        if (vl) voicing = vl.value()[i];
        else voicing = voicingInRange(spans[i], s.low, s.high);
        if (s.evolve > 0 && rng.chance(s.evolve) && !voicing.empty() && voicing.back() + 12 <= s.high) voicing.back() += 12;  // register evolution
        for (int p : voicing) out.push_back({0, spans[i].start, spans[i].duration, p, 60 + rng.range(-6, 6)});
        if (s.sparseLayer > 0 && rng.chance(s.sparseLayer) && static_cast<int>(voicing.size()) < s.maxSimultaneous) {
            int top = std::min(s.high, voicing.empty() ? s.high : voicing.back() + 12);
            int p = top - pc(top - spans[i].pitchClasses.front()) ;
            if (p >= s.low && p <= s.high) out.push_back({0, spans[i].start + spans[i].duration / 2, spans[i].duration / 2, p, 45});
        }
    }
    return out;
}

// ---------------- MG-046 ----------------
std::vector<Lane> defaultLanes() {
    return {{TrackRole::Bass, 28, 55, 4}, {TrackRole::Piano, 48, 84, 6}, {TrackRole::Lead, 67, 91, 4}, {TrackRole::Pad, 48, 72, 6},
            {TrackRole::Strings, 55, 84, 6}, {TrackRole::Arpeggio, 60, 88, 4}, {TrackRole::Guitar, 45, 76, 6}, {TrackRole::Winds, 60, 91, 2},
            {TrackRole::Brass, 48, 79, 4}, {TrackRole::Chords, 48, 76, 6}, {TrackRole::Other, 48, 84, 4}};
}

ClashReport findClashes(const std::vector<Track>& tracks) {
    ClashReport r{0, {}};
    for (std::size_t a = 0; a < tracks.size(); ++a)
        for (std::size_t b = a + 1; b < tracks.size(); ++b) {
            if (tracks[a].role == TrackRole::Drums || tracks[b].role == TrackRole::Drums) continue;
            for (const auto& x : tracks[a].notes)
                for (const auto& y : tracks[b].notes)
                    if (x.pitch == y.pitch && x.start < y.end() && y.start < x.end()) {
                        ++r.clashes;
                        if (r.details.size() < 50) r.details.push_back(roleName(tracks[a].role) + "/" + roleName(tracks[b].role) + " pitch " + std::to_string(x.pitch) + " @" + std::to_string(x.start));
                    }
        }
    return r;
}

int orchestrate(std::vector<Track>& tracks, const std::vector<Lane>& lanes, const TimeMap& tm) {
    int changes = 0;
    auto laneFor = [&](TrackRole r) -> const Lane* {
        for (const auto& l : lanes) if (l.role == r) return &l;
        return nullptr;
    };
    for (auto& t : tracks) {
        const Lane* l = laneFor(t.role);
        if (!l || t.role == TrackRole::Drums) continue;
        for (auto& n : t.notes) {
            if (n.locked || (n.pitch >= l->low && n.pitch <= l->high)) continue;
            int x = n.pitch;
            while (x < l->low) x += 12;
            while (x > l->high) x -= 12;
            if (x >= l->low && x <= l->high) { n.pitch = x; ++changes; }
        }
        // density budget per beat
        Tick beat = tm.ticksPerBeat(0);
        std::map<Tick, std::vector<std::size_t>> perBeat;
        for (std::size_t i = 0; i < t.notes.size(); ++i) perBeat[t.notes[i].start / beat].push_back(i);
        std::set<std::size_t> remove;
        for (auto& [bt, idx] : perBeat) {
            if (static_cast<double>(idx.size()) <= l->density) continue;
            std::vector<std::size_t> cand;
            for (auto i : idx) if (!t.notes[i].locked) cand.push_back(i);
            std::stable_sort(cand.begin(), cand.end(), [&](std::size_t a, std::size_t b) { return t.notes[a].velocity < t.notes[b].velocity; });
            std::size_t excess = idx.size() - static_cast<std::size_t>(l->density);
            for (std::size_t k = 0; k < std::min(excess, cand.size()); ++k) remove.insert(cand[k]);
        }
        if (!remove.empty()) {
            std::vector<Note> kept;
            for (std::size_t i = 0; i < t.notes.size(); ++i) if (!remove.count(i)) kept.push_back(t.notes[i]);
            changes += static_cast<int>(remove.size());
            t.notes = std::move(kept);
        }
    }
    // clash resolution: lower-priority tracks move by octave within their lane
    static const std::vector<TrackRole> priority = {TrackRole::Lead, TrackRole::Bass, TrackRole::Arpeggio, TrackRole::Piano, TrackRole::Strings,
                                                    TrackRole::Brass, TrackRole::Winds, TrackRole::Guitar, TrackRole::Pad, TrackRole::Chords, TrackRole::Other};
    auto rank = [&](TrackRole r) { auto it = std::find(priority.begin(), priority.end(), r); return static_cast<int>(it - priority.begin()); };
    for (std::size_t a = 0; a < tracks.size(); ++a)
        for (std::size_t b = 0; b < tracks.size(); ++b) {
            if (a == b || rank(tracks[a].role) >= rank(tracks[b].role) || tracks[b].role == TrackRole::Drums || tracks[a].role == TrackRole::Drums) continue;
            const Lane* lb = laneFor(tracks[b].role);
            for (auto& y : tracks[b].notes) {
                if (y.locked) continue;
                bool clash = std::any_of(tracks[a].notes.begin(), tracks[a].notes.end(), [&](const Note& x) { return x.pitch == y.pitch && x.start < y.end() && y.start < x.end(); });
                if (!clash) continue;
                for (int d : {-12, 12}) {
                    int p = y.pitch + d;
                    if (lb && (p < lb->low || p > lb->high)) continue;
                    if (p < 0 || p > 127) continue;
                    y.pitch = p;
                    ++changes;
                    break;
                }
            }
        }
    return changes;
}

Track doubleTrack(const Track& src, int octaveShift, TrackRole role, StableId newId, Composition& ids) {
    Track t = src;
    t.id = newId;
    t.role = role;
    t.name = roleName(role) + " (doubling " + (src.name.empty() ? roleName(src.role) : src.name) + ")";
    for (auto& n : t.notes) {
        n.id = ids.allocateId();
        n.pitch = std::clamp(n.pitch + 12 * octaveShift, 0, 127);
        n.locked = false;
    }
    return t;
}

// ---------------- MG-047 ----------------
namespace {
double energyFor(const std::string& type) {
    static const std::map<std::string, double> e = {{"intro", .3}, {"verse", .5}, {"build", .6}, {"chorus", .8}, {"theme", .8}, {"drop", .95},
                                                   {"breakdown", .35}, {"bridge", .55}, {"climax", 1.0}, {"solo", .85}, {"outro", .25},
                                                   {"a", .5}, {"b", .65}, {"emerge", .2}, {"drift", .35}, {"bloom", .6}, {"dissolve", .2},
                                                   {"opening", .3}, {"rise", .6}, {"resolution", .35}};
    auto it = e.find(type);
    return it == e.end() ? 0.5 : it->second;
}
std::string baseType(const std::string& label) {
    std::string t = label;
    while (!t.empty() && std::isdigit(static_cast<unsigned char>(t.back()))) t.pop_back();
    return t.empty() ? label : t;
}
}  // namespace

std::vector<std::string> formTemplates() { return {"progressive_trance", "pop", "edm_short", "classical_aba", "ambient_arc", "jazz_aaba", "rock", "cinematic"}; }

Result<std::vector<FormSection>> formTemplate(const std::string& name) {
    static const std::map<std::string, std::string> t = {
        {"progressive_trance", "intro:16,build:32,theme:32,breakdown:16,climax:48,outro:16"},
        {"pop", "intro:8,verse1:16,chorus1:16,verse2:16,chorus2:16,bridge:8,chorus3:16,outro:8"},
        {"edm_short", "intro:8,build1:8,drop1:16,breakdown:8,build2:8,drop2:16,outro:8"},
        {"classical_aba", "a1:16,b:16,a2:16"},
        {"ambient_arc", "emerge:16,drift:32,bloom:24,dissolve:16"},
        {"jazz_aaba", "a1:8,a2:8,b:8,a3:8"},
        {"rock", "intro:8,verse1:16,chorus1:16,verse2:16,chorus2:16,solo:16,chorus3:16,outro:8"},
        {"cinematic", "opening:16,rise:24,climax:16,resolution:16"}};
    // MG-290: an inline "label:bars,..." list (as declared by MG-250 genre profiles) resolves like the song engine
    // resolves it; template names never contain ':' so named lookups are unchanged.
    if (name.find(':') != std::string::npos) return parseForm(name);
    auto it = t.find(name);
    if (it == t.end()) return Result<std::vector<FormSection>>::fail("gen.unknown_form", "unknown form template '" + name + "'");
    return parseForm(it->second);
}

Result<std::vector<FormSection>> parseForm(const std::string& spec) {
    std::vector<FormSection> out;
    std::stringstream ss(spec);
    std::string item;
    while (std::getline(ss, item, ',')) {
        auto colon = item.find(':');
        if (colon == std::string::npos || colon == 0) return Result<std::vector<FormSection>>::fail("gen.bad_form", "form item '" + item + "' must be label:bars");
        int bars = 0;
        try { bars = std::stoi(item.substr(colon + 1)); } catch (...) { bars = 0; }
        if (bars <= 0 || bars > 2048) return Result<std::vector<FormSection>>::fail("gen.bad_form", "section '" + item + "' needs 1..2048 bars");
        std::string label = item.substr(0, colon);
        std::string type = baseType(label);
        out.push_back({label, type, bars, energyFor(type)});
    }
    if (out.empty()) return Result<std::vector<FormSection>>::fail("gen.bad_form", "empty form");
    return out;
}

Status planSections(Composition& c, const std::vector<FormSection>& form) {
    std::vector<Section> result;
    int bar = 0;
    for (std::size_t i = 0; i < form.size(); ++i) {
        if (i < c.sections.size() && c.sections[i].locked) {
            Section s = c.sections[i];
            s.startBar = bar;
            result.push_back(s);
            bar += s.bars;
            continue;
        }
        Section s;
        s.label = form[i].label;
        s.type = form[i].type;
        s.startBar = bar;
        s.bars = form[i].bars;
        s.energy = form[i].energy;
        // research mismatch item 14: a declared section tension is the planned tension; else derived from energy
        s.tension = form[i].tension ? std::clamp(*form[i].tension, 0.0, 1.0) : std::clamp(form[i].energy * 0.8 + 0.1, 0.0, 1.0);
        result.push_back(s);
        bar += s.bars;
    }
    c.sections = std::move(result);
    return okStatus();
}

// ---------------- MG-048 ----------------
Result<std::vector<Note>> generateTransition(const TransitionSpec& s, const Context& ctx, const KeySignature& nextKey, RandomStream& rng) {
    Tick beat = ctx.beatTicks(std::max(0, s.boundaryBar - 1));
    Tick w1 = ctx.barTick(s.boundaryBar), w0 = w1 - s.windowBeats * beat;
    if (s.windowBeats <= 0 || w0 < 0) return Result<std::vector<Note>>::fail("gen.bad_window", "transition window must be positive and after tick 0");
    std::vector<Note> out;
    Scale sc = ctx.scale();
    if (s.kind == "fill") {
        const int toms[] = {gm::Snare, gm::HighTom, gm::MidTom, gm::LowTom};
        int k = 0;
        for (Tick t = w0; t < w1; t += beat / 4, ++k) out.push_back({0, t, 60, toms[(k / 4) % 4], 70 + k * 2});
    } else if (s.kind == "pickup") {
        int target = theory::degreeToPitch(7, 60 + pc(nextKey.tonic - 60), theory::findScale(nextKey.scale) ? theory::findScale(nextKey.scale).value() : sc);
        int n = 4;
        Tick st = beat / 2;
        Tick t = w1 - n * st;
        if (t < w0) { st = (w1 - w0) / n; t = w1 - n * st; }
        for (int i = 0; i < n; ++i) {
            int p = theory::snapToScale(target - (n - i) * 2, ctx.key.tonic, sc);
            out.push_back({0, t + i * st, st - 10, p, 80 + i * 5});
        }
    } else if (s.kind == "riser") {
        int base = 60 + pc(ctx.key.tonic - 60);
        int k = 0;
        for (Tick t = w0; t < w1; ++k) {
            Tick st = (t - w0) < (w1 - w0) / 2 ? beat / 2 : beat / 4;
            Tick d = std::min(st, w1 - t);
            out.push_back({0, t, d, std::min(127, theory::degreeToPitch(k, base, sc)), std::min(127, 50 + k * 4)});
            t += st;
        }
    } else if (s.kind == "bridge") {
        auto v7 = theory::romanToChord("V7", nextKey);
        if (!v7) return v7.error();
        for (int p : theory::realizeChord(v7.value(), 55)) out.push_back({0, w0, w1 - w0, p, 75});
    } else {
        return Result<std::vector<Note>>::fail("gen.unknown_transition", "unknown transition kind '" + s.kind + "'");
    }
    (void)rng;
    return out;
}

// ---------------- MG-050 ----------------
std::vector<Note> humanize(const std::vector<Note>& notes, const HumanizeOptions& opt, const TimeMap& tm, RandomStream& rng) {
    std::vector<Note> out = notes;
    if (opt.timing == 0 && opt.velocity == 0 && opt.gate == 0 && opt.phraseArc == 0) return out;
    double offset = 0.0;
    double sigma = opt.timing * opt.maxOffsetTicks * 0.5;
    Tick phrase = tm.ticksPerBar(0) * 4;
    for (std::size_t i = 0; i < out.size(); ++i) {
        auto& n = out[i];
        if (n.locked) continue;
        offset = 0.7 * offset + rng.gaussian(0.0, sigma);
        offset = std::clamp(offset, -double(opt.maxOffsetTicks), double(opt.maxOffsetTicks));
        Tick shifted = std::max<Tick>(0, notes[i].start + static_cast<Tick>(std::lround(offset)));
        if (i && shifted < out[i - 1].start) shifted = out[i - 1].start;  // never reorder
        Tick endOrig = notes[i].end();
        n.start = shifted;
        double shape = pmath::sin(3.141592653589793 * (double(notes[i].start % phrase) / double(phrase)));
        // MG-2116: the arc of the note's section (the earliest span that holds it): it rises from the section start, and from
        // the middle on it never falls below its value at the end of the first bar, so the section is softest in its first bar.
        const auto span = std::find_if(opt.sectionSpans.begin(), opt.sectionSpans.end(),
                                       [&](const ArcSpan& s) { return notes[i].start >= s.start && notes[i].start < s.end; });
        if (span != opt.sectionSpans.end()) {
            const double length = double(span->end - span->start);
            const double x = double(notes[i].start - span->start) / length;
            const double xf = std::min(double(span->firstBarEnd - span->start) / length, 0.5);
            shape = pmath::sin(3.141592653589793 * x);
            if (x > 0.5) shape = std::max(shape, pmath::sin(3.141592653589793 * xf));
        }
        double arc = 1.0 + opt.phraseArc * 0.15 * shape - opt.phraseArc * 0.05;
        double v = notes[i].velocity * arc + rng.gaussian(0.0, opt.velocity * 6.0);
        n.velocity = std::clamp(static_cast<int>(std::lround(v)), 1, 127);
        double g = 1.0 + rng.gaussian(0.0, opt.gate * 0.08);
        Tick dur = static_cast<Tick>(std::lround(double(endOrig - notes[i].start) * std::clamp(g, 0.6, 1.2)));
        n.duration = std::max<Tick>(1, dur);
    }
    return out;
}

}  // namespace mg::gen
