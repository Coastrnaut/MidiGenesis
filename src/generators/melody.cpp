// MG-031..MG-037, MG-049: contour phrases, motifs, transformations, phrase pairs, variation, constrained search,
// Markov melody and theme recurrence.
#include "performance_curves.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <map>
#include <numeric>

#include "midigenesis/generators/generators.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/core/portable_math.h"  // MG-1246

namespace mg::gen {

using theory::pc;

Scale Context::scale() const {
    auto s = theory::findScale(key.scale);
    return s ? s.value() : theory::findScale("major").value();
}

const ChordEvent* Context::chordAt(Tick t) const {
    const ChordEvent* best = nullptr;
    for (const auto& c : chords)
        if (c.start <= t && t < c.start + c.duration) best = &c;
    return best;
}

namespace {
std::vector<int> scalePitchesInRange(const Context& ctx, int low, int high) {
    std::vector<int> out;
    Scale s = ctx.scale();
    for (int p = std::max(0, low); p <= std::min(127, high); ++p)
        if (theory::inScale(p, ctx.key.tonic, s)) out.push_back(p);
    return out;
}
bool isChordTone(const ChordEvent* ch, int pitch) {
    return ch && std::find(ch->pitchClasses.begin(), ch->pitchClasses.end(), pc(pitch)) != ch->pitchClasses.end();
}
int tonicNear(const Context& ctx, int pitch) { return pitch - pc(pitch - ctx.key.tonic); }
}  // namespace

double performanceContour(Contour c, double x, double climax) {
    climax = std::clamp(climax, 0.05, 0.95);
    switch (c) {
        case Contour::Ascending: return x;
        case Contour::Descending: return 1.0 - x;
        case Contour::Arch: return x <= climax ? x / climax : (1.0 - x) / (1.0 - climax);
        case Contour::InvertedArch: return 1.0 - (x <= climax ? x / climax : (1.0 - x) / (1.0 - climax));
        case Contour::Wave: return 0.5 + 0.5 * pmath::sin(6.283185307179586 * 2.0 * x);
        case Contour::Flat: return 0.5;
    }
    return 0.5;
}

// ---------------- MG-621 strong-beat chord snap ----------------
ParamSpec chordSnapParam() {
    return {"chord_snap", 0.0, 1.0, 0.0, "1 = move notes on strong beats to the nearest chord tone in the register (0 = off)", true, true};
}

bool isStrongBeat(const Context& ctx, Tick t) {
    const int bar = ctx.timeMap.tickToBar(t).bar;
    const Tick pos = t - ctx.barTick(bar), beat = ctx.beatTicks(bar);
    if (pos < 0 || beat <= 0 || pos % beat != 0) return false;
    const Tick k = pos / beat;
    const int num = ctx.timeMap.meterAtBar(bar).numerator;
    return k == 0 || (num == 4 && k == 2) || (num == 6 && k == 3);
}

void snapStrongBeatsToChordTones(std::vector<Note>& notes, const Context& ctx, int low, int high, const std::vector<bool>* frozen) {
    if (notes.empty() || ctx.chords.empty()) return;
    low = std::clamp(low, 0, 127);
    high = std::clamp(high, 0, 127);
    std::vector<std::size_t> order(notes.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return notes[a].start < notes[b].start; });
    // Each strong-beat note that is not a chord tone moves to a chord tone within a fourth, inside the register. Among
    // the candidates the snap prefers the one whose incoming interval pattern (the last four intervals) and outgoing
    // interval already occurred earlier in the snapped line, so material repeated over the same harmony is snapped the
    // same way and keeps recurring; then the nearest; then the one nearer the previous note; then the lower one.
    std::map<std::vector<int>, int> grams;  // interval 4-grams of the output so far
    std::vector<int> out;                   // output pitches in time order
    auto gramEndingWith = [&](int pitch) {
        std::vector<int> g;
        if (out.size() < 4) return g;
        for (std::size_t j = out.size() - 3; j < out.size(); ++j) g.push_back(out[j] - out[j - 1]);
        g.push_back(pitch - out.back());
        return g;
    };
    for (std::size_t pos = 0; pos < order.size(); ++pos) {
        Note& n = notes[order[pos]];
        const ChordEvent* ch = ctx.chordAt(n.start);
        const bool keep = frozen && order[pos] < frozen->size() && (*frozen)[order[pos]];  // statement notes placed by the engine
        if (!keep && isStrongBeat(ctx, n.start) && ch && !ch->pitchClasses.empty() && !isChordTone(ch, n.pitch)) {
            const int next = pos + 1 < order.size() ? notes[order[pos + 1]].pitch : -1;
            int best = -1;
            long bestScore = 0;
            for (int d = -5; d <= 5; ++d) {
                const int q = n.pitch + d;
                if (d == 0 || q < low || q > high || !isChordTone(ch, q)) continue;
                long score = 0;
                if (auto g = gramEndingWith(q); !g.empty() && grams.count(g)) score += 1000;
                if (next >= 0 && out.size() >= 3) {
                    std::vector<int> g2 = {out[out.size() - 2] - out[out.size() - 3], out.back() - out[out.size() - 2], q - out.back(), next - q};
                    if (grams.count(g2)) score += 500;
                }
                score -= 10L * std::abs(d);
                if (!out.empty()) score -= std::abs(q - out.back()) > std::abs(n.pitch - out.back()) ? 1 : 0;
                if (best < 0 || score > bestScore || (score == bestScore && q < best)) { best = q; bestScore = score; }
            }
            if (best >= 0) n.pitch = best;
        }
        if (auto g = gramEndingWith(n.pitch); !g.empty()) ++grams[g];
        out.push_back(n.pitch);
    }
}

std::vector<Note> chooseChordStatement(const std::function<std::vector<Note>(int)>& place, const Context& ctx, int low, int high, Tick end,
                                       std::map<std::vector<int>, int>& used) {
    auto pattern = [&](const std::vector<Note>& v) {
        std::vector<int> iv;
        for (std::size_t i = 1; i < v.size(); ++i)
            if (v[i].start < end) iv.push_back(v[i].pitch - v[i - 1].pitch);
        return iv;
    };
    auto inRange = [&](const std::vector<Note>& v) {
        for (const auto& n : v) if (n.start < end && (n.pitch < low || n.pitch > high)) return false;
        return true;
    };
    auto chordTones = [&](const std::vector<Note>& v) {
        int k = 0;
        for (const auto& n : v)
            if (n.start < end && isStrongBeat(ctx, n.start) && isChordTone(ctx.chordAt(n.start), n.pitch)) ++k;
        return k;
    };
    std::vector<Note> best = place(0);
    if (ctx.chords.empty()) return best;  // nothing to fit: the statement stays as the engine wrote it
    const bool needRange = inRange(best);
    int bestCt = chordTones(best);
    bool bestUsed = used.count(pattern(best)) > 0;
    for (int m = 1; m <= 3; ++m)
        for (int k : {-m, m}) {
            std::vector<Note> v = place(k);
            if (needRange && !inRange(v)) continue;
            const int ct = chordTones(v);
            const bool u = used.count(pattern(v)) > 0;
            if (ct > bestCt || (ct == bestCt && u && !bestUsed)) { best = std::move(v); bestCt = ct; bestUsed = u; }
        }
    ++used[pattern(best)];
    return best;
}

StrategyFn withChordSnap(StrategyFn fn) {
    return [fn = std::move(fn)](const StrategyInput& in, RandomStream& rng) -> Result<std::vector<Note>> {
        auto out = fn(in, rng);
        if (!out || in.param("chord_snap") < 0.5) return out;
        std::vector<Note> notes = std::move(out).value();
        snapStrongBeatsToChordTones(notes, in.ctx, in.low, in.high);
        return notes;
    };
}

// MG-1539: chord-following mode for any registered strategy (no engine is changed).
bool isLeadEngine(const StrategyInfo& s) { return std::find(s.roles.begin(), s.roles.end(), TrackRole::Lead) != s.roles.end(); }

Result<std::vector<Note>> runFollowingChords(const GeneratorRegistry& reg, const std::string& id, StrategyInput input,
                                             const RandomStream& seedStream) {
    auto info = reg.info(id);
    if (!info) return info.error();
    const auto& params = info.value().params;
    if (std::any_of(params.begin(), params.end(), [](const ParamSpec& p) { return p.name == "chord_snap"; }))
        input.params["chord_snap"] = 1.0;
    auto out = reg.run(id, input, seedStream);
    if (!out) return out;
    std::vector<Note> notes = std::move(out).value();
    snapStrongBeatsToChordTones(notes, input.ctx, input.low, input.high);
    return notes;
}

// ---------------- MG-031 ----------------
Result<std::vector<Note>> generatePhrase(const PhraseSpec& s, const Context& ctx, RandomStream& rng) {
    using R = Result<std::vector<Note>>;
    if (s.low >= s.high) return R::fail("gen.bad_range", "phrase range low must be below high");
    if (s.bars <= 0 || s.notesPerBeat < 1 || s.notesPerBeat > 4) return R::fail("gen.bad_spec", "bars > 0 and notesPerBeat 1..4 required");
    auto cand = scalePitchesInRange(ctx, s.low, s.high);
    if (cand.size() < 2) return R::fail("gen.bad_range", "fewer than two scale pitches in range");
    if (s.spanDegrees > 0) {
        // MG-621: draw the contour over a centred window of span + 1 scale pitches (at least 3) instead of the whole range.
        const std::size_t w = static_cast<std::size_t>(std::max(2, s.spanDegrees)) + 1;
        if (w < cand.size()) {
            const std::size_t first = (cand.size() - w) / 2;
            cand = std::vector<int>(cand.begin() + static_cast<std::ptrdiff_t>(first), cand.begin() + static_cast<std::ptrdiff_t>(first + w));
        }
    }
    if (!(s.densityLevel <= 1.0)) return R::fail("gen.bad_spec", "densityLevel at most 1 required");  // also not a number
    const Tick beat = ctx.beatTicks(s.startBar);
    Tick step = beat / s.notesPerBeat;
    Tick t0 = ctx.barTick(s.startBar), t1 = ctx.barTick(s.startBar + s.bars);
    // Grid: start tick and length of every position. Without a density level the grid is uniform (notesPerBeat per
    // beat, unchanged); with one (MG-1263) beat j gets k or k + 1 steps (see PhraseSpec::densityLevel).
    std::vector<std::pair<Tick, Tick>> grid;
    if (s.densityLevel >= 0.0) {
        const double n = 1.0 + 3.0 * s.densityLevel;
        const int whole = static_cast<int>(std::floor(n));
        const double frac = n - whole;
        const int beats = static_cast<int>((t1 - t0) / beat);
        for (int j = 0; j < beats; ++j) {
            const bool extra = std::floor((j + 1) * frac) > std::floor(j * frac);
            const int steps = std::min(4, whole + (extra ? 1 : 0));
            const Tick len = beat / steps;
            for (int q = 0; q < steps; ++q) grid.push_back({t0 + j * beat + q * len, len});
        }
    } else {
        const int count = static_cast<int>((t1 - t0) / step);
        for (int k = 0; k < count; ++k) grid.push_back({t0 + k * step, step});
    }
    std::vector<Note> out;
    int positions = static_cast<int>(grid.size());
    for (int k = 0; k < positions; ++k) {
        Tick t = grid[static_cast<std::size_t>(k)].first;
        step = grid[static_cast<std::size_t>(k)].second;
        bool edge = k == 0 || k == positions - 1;
        if (!edge && rng.chance(s.restProbability)) continue;
        double x = positions > 1 ? double(k) / double(positions - 1) : 0.0;
        int idx = static_cast<int>(std::lround(performanceContour(s.contour, x, s.climaxPosition) * double(cand.size() - 1)));
        if (!edge && rng.chance(0.3)) idx += rng.range(-1, 1);
        idx = std::clamp(idx, 0, static_cast<int>(cand.size()) - 1);
        bool strong = (t - t0) % ctx.beatTicks(s.startBar) == 0;
        const ChordEvent* ch = ctx.chordAt(t);
        if (strong && ch && !isChordTone(ch, cand[static_cast<std::size_t>(idx)])) {
            for (int d : {1, -1, 2, -2}) {
                int j = idx + d;
                if (j >= 0 && j < static_cast<int>(cand.size()) && isChordTone(ch, cand[static_cast<std::size_t>(j)])) { idx = j; break; }
            }
        }
        Tick dur = step;
        if (!edge && k + 1 < positions - 1 && rng.chance(0.2)) { dur = step + grid[static_cast<std::size_t>(k + 1)].second; ++k; }
        dur = std::min(dur, t1 - t);
        out.push_back({0, t, dur, cand[static_cast<std::size_t>(idx)], 70 + rng.range(0, 30)});
    }
    return out;
}

double contourCorrelation(const std::vector<Note>& notes) {
    if (notes.size() < 2) return 0.0;
    double n = double(notes.size()), sx = 0, sy = 0, sxx = 0, syy = 0, sxy = 0;
    for (const auto& x : notes) {
        double a = double(x.start), b = double(x.pitch);
        sx += a; sy += b; sxx += a * a; syy += b * b; sxy += a * b;
    }
    double cov = sxy - sx * sy / n, vx = sxx - sx * sx / n, vy = syy - sy * sy / n;
    if (vx <= 0 || vy <= 0) return 0.0;
    return cov / pmath::sqrt(vx * vy);
}

// ---------------- MG-032 / MG-033 ----------------
Motif makeMotif(RandomStream& rng, int length, Tick beat, const std::string& idPrefix) {
    Motif m;
    int deg = 0;
    const std::vector<int> steps = {-3, -2, -1, 0, 1, 2, 3};
    const std::vector<double> stepW = {0.5, 1.5, 3.0, 0.7, 3.0, 1.5, 0.6};
    const std::vector<Tick> durs = {beat / 2, beat, beat + beat / 2, beat * 2};
    const std::vector<double> durW = {3.0, 4.0, 1.0, 1.0};
    for (int i = 0; i < std::max(1, length); ++i) {
        if (i) deg += steps[static_cast<std::size_t>(rng.weighted(stepW))];
        m.degrees.push_back(deg);
        m.durations.push_back(durs[static_cast<std::size_t>(rng.weighted(durW))]);
        m.velocities.push_back(80 + rng.range(0, 30));
    }
    std::string key;
    for (std::size_t i = 0; i < m.degrees.size(); ++i) key += std::to_string(m.degrees[i]) + ":" + std::to_string(m.durations[i]) + ";";
    char buf[16];
    std::snprintf(buf, sizeof buf, "%08x", static_cast<unsigned>(fnv1a64(key) & 0xffffffffu));
    m.id = idPrefix + "-" + buf;
    return m;
}

std::vector<Note> placeMotif(const Motif& m, Tick start, const Context& ctx, int tonicPitch) {
    std::vector<Note> out;
    Scale s = ctx.scale();
    int tonic = tonicNear(ctx, tonicPitch);
    Tick t = start;
    for (std::size_t i = 0; i < m.degrees.size(); ++i) {
        Note n;
        n.start = t;
        n.duration = m.durations[i];
        n.pitch = std::clamp(theory::degreeToPitch(m.degrees[i], tonic, s), 0, 127);
        n.velocity = i < m.velocities.size() ? m.velocities[i] : 90;
        n.motifId = m.id;
        out.push_back(n);
        t += m.durations[i];
    }
    return out;
}

std::vector<int> motifIntervals(const Motif& m) {
    std::vector<int> iv;
    for (std::size_t i = 1; i < m.degrees.size(); ++i) iv.push_back(m.degrees[i] - m.degrees[i - 1]);
    return iv;
}
Motif invert(const Motif& m) {
    Motif r = m;
    for (auto& d : r.degrees) d = 2 * m.degrees.front() - d;
    return r;
}
Motif retrograde(const Motif& m) {
    Motif r = m;
    std::reverse(r.degrees.begin(), r.degrees.end());
    std::reverse(r.durations.begin(), r.durations.end());
    std::reverse(r.velocities.begin(), r.velocities.end());
    return r;
}
Motif augment(const Motif& m, int factor) {
    Motif r = m;
    for (auto& d : r.durations) d *= std::max(1, factor);
    return r;
}
Result<Motif> diminish(const Motif& m, int factor) {
    if (factor < 1) return Result<Motif>::fail("gen.bad_factor", "diminution factor must be >= 1");
    Motif r = m;
    for (auto& d : r.durations) {
        if (d % factor != 0) return Result<Motif>::fail("gen.inexact_diminution", "duration not divisible by diminution factor");
        d /= factor;
    }
    return r;
}
Motif transpose(const Motif& m, int k) {
    Motif r = m;
    for (auto& d : r.degrees) d += k;
    return r;
}
Motif sequence(const Motif& m, int step, int reps) {
    Motif r = m;
    r.degrees.clear(); r.durations.clear(); r.velocities.clear();
    for (int k = 0; k < std::max(1, reps); ++k)
        for (std::size_t i = 0; i < m.degrees.size(); ++i) {
            r.degrees.push_back(m.degrees[i] + k * step);
            r.durations.push_back(m.durations[i]);
            r.velocities.push_back(i < m.velocities.size() ? m.velocities[i] : 90);
        }
    return r;
}
MotifDef toMotifDef(const Motif& m, const std::string& provenance) { return {m.id, m.degrees, m.durations, provenance}; }

// ---------------- MG-034 ----------------
namespace {
std::vector<Note> fillPhrase(const Motif& m, Tick t0, Tick t1, int endDegree, const Context& ctx, int tonicPitch, int seqStep) {
    std::vector<Note> out;
    Scale s = ctx.scale();
    int tonic = tonicNear(ctx, tonicPitch);
    Tick t = t0;
    int rep = 0;
    while (t < t1) {
        for (std::size_t i = 0; i < m.degrees.size() && t < t1; ++i) {
            Tick d = std::min(m.durations[i], t1 - t);
            out.push_back({0, t, d, theory::degreeToPitch(m.degrees[i] + rep * seqStep, tonic, s), m.velocities.empty() ? 90 : m.velocities[i % m.velocities.size()]});
            out.back().motifId = m.id;
            t += d;
        }
        ++rep;
    }
    if (!out.empty()) {
        out.back().pitch = theory::degreeToPitch(endDegree, tonic, s);
        out.back().duration = t1 - out.back().start;  // land on the cadence note
    }
    return out;
}
}  // namespace

Result<PhrasePairResult> generatePhrasePair(PhrasePair type, const Motif& seed, Tick start, int barsEach, const Context& ctx, int tonicPitch, RandomStream& rng) {
    if (barsEach <= 0 || seed.degrees.empty()) return Result<PhrasePairResult>::fail("gen.bad_spec", "phrase pair needs a motif and bars > 0");
    int startBar = ctx.timeMap.tickToBar(start).bar;
    Tick mid = ctx.barTick(startBar + barsEach), end = ctx.barTick(startBar + 2 * barsEach);
    PhrasePairResult r{};
    switch (type) {
        case PhrasePair::CallResponse: {
            r.firstEndDegree = 2;
            r.secondEndDegree = 0;
            r.first = fillPhrase(seed, start, mid, r.firstEndDegree, ctx, tonicPitch, 0);
            r.second = fillPhrase(invert(seed), mid, end, r.secondEndDegree, ctx, tonicPitch, 0);
            break;
        }
        case PhrasePair::AntecedentConsequent: {
            r.firstEndDegree = 4;  // half cadence on the dominant scale degree
            r.secondEndDegree = 0;
            r.first = fillPhrase(seed, start, mid, r.firstEndDegree, ctx, tonicPitch, 1);
            r.second = fillPhrase(seed, mid, end, r.secondEndDegree, ctx, tonicPitch, 1);  // parallel period
            break;
        }
        case PhrasePair::QuestionAnswer: {
            r.firstEndDegree = 6;  // rising, open ending
            r.secondEndDegree = 7 * 0;
            r.first = fillPhrase(seed, start, mid, r.firstEndDegree, ctx, tonicPitch, 1);
            r.second = fillPhrase(retrograde(seed), mid, end, r.secondEndDegree, ctx, tonicPitch, rng.chance(0.5) ? -1 : 0);
            break;
        }
    }
    return r;
}

Result<PhrasePairResult> generatePhrasePair(PhrasePair type, const Motif& seed, Tick start, int barsEach, const Context& ctx, int tonicPitch, RandomStream& rng,
                                            const PhrasePairOptions& options) {
    auto r = generatePhrasePair(type, seed, start, barsEach, ctx, tonicPitch, rng);
    if (!r || !options.cadenceOnChord || r.value().first.empty()) return r;
    PhrasePairResult out = std::move(r).value();
    Note& last = out.first.back();
    const ChordEvent* ch = ctx.chordAt(last.start);
    out.firstEndReason = "no chord under it";
    if (!ch || ch->pitchClasses.empty()) return out;
    auto inChord = [&](int pitch) { return std::find(ch->pitchClasses.begin(), ch->pitchClasses.end(), pc(pitch)) != ch->pitchClasses.end(); };
    out.firstEndReason = "already a chord tone";
    if (inChord(last.pitch)) return out;
    out.firstEndReason = "no chord tone within a fifth";
    const Scale s = ctx.scale();
    const int tonic = tonicNear(ctx, tonicPitch);
    for (int dist = 1; dist <= 4; ++dist)
        for (int d : {out.firstEndDegree - dist, out.firstEndDegree + dist}) {
            const int p = theory::degreeToPitch(d, tonic, s);
            if (p < 0 || p > 127 || !inChord(p)) continue;
            last.pitch = p;
            out.firstEndDegree = d;
            out.firstEndMoved = true;
            out.firstEndReason = "moved";
            return out;
        }
    return out;
}

// ---------------- MG-035 ----------------
std::vector<Note> vary(const std::vector<Note>& in, const Context& ctx, const VariationOptions& opt, RandomStream& rng) {
    std::vector<Note> notes = in;
    std::stable_sort(notes.begin(), notes.end(), [](const Note& a, const Note& b) { return a.start < b.start; });
    Scale s = ctx.scale();
    Tick beat = ctx.beatTicks(0);
    auto stepPitch = [&](int pitch, int steps) {
        int d = theory::degreeOf(pitch, ctx.key.tonic, s);
        if (d < 0) return pitch;
        int tonic = pitch - s.intervals[static_cast<std::size_t>(d)] - 0;
        tonic = pitch - pc(pitch - ctx.key.tonic);
        return theory::degreeToPitch(d + steps, tonic, s);
    };
    std::vector<Note> out;
    for (std::size_t i = 0; i < notes.size(); ++i) {
        Note n = notes[i];
        if (n.locked) { out.push_back(n); continue; }
        if (rng.chance(opt.octave)) {
            int shifted = n.pitch + (rng.chance(0.5) ? 12 : -12);
            if (shifted >= 0 && shifted <= 127) n.pitch = shifted;
            out.push_back(n);
            continue;
        }
        if (n.duration >= beat / 2 && rng.chance(opt.ornament)) {
            Tick g = std::min<Tick>(beat / 8, n.duration / 4);
            Note grace = n;
            grace.duration = g;
            grace.pitch = stepPitch(n.pitch, 1);
            grace.velocity = std::max(1, n.velocity - 15);
            n.start += g;
            n.duration -= g;
            out.push_back(grace);
            out.push_back(n);
            continue;
        }
        if (i + 1 < notes.size() && !notes[i + 1].locked && n.duration >= beat / 2 && rng.chance(opt.passing)) {
            int d0 = theory::degreeOf(n.pitch, ctx.key.tonic, s), d1 = theory::degreeOf(notes[i + 1].pitch, ctx.key.tonic, s);
            int span = notes[i + 1].pitch - n.pitch;
            if (d0 >= 0 && d1 >= 0 && std::abs(span) >= 3 && std::abs(span) <= 4) {
                Note pass = n;
                n.duration /= 2;
                pass.start = n.start + n.duration;
                pass.duration = notes[i].duration - n.duration;
                pass.pitch = stepPitch(n.pitch, span > 0 ? 1 : -1);
                out.push_back(n);
                out.push_back(pass);
                continue;
            }
        }
        if (n.duration >= beat / 2 && rng.chance(opt.neighbor)) {
            Note nb = n;
            n.duration /= 2;
            nb.start = n.start + n.duration;
            nb.duration = notes[i].duration - n.duration;
            nb.pitch = stepPitch(n.pitch, rng.chance(0.5) ? 1 : -1);
            out.push_back(n);
            out.push_back(nb);
            continue;
        }
        if (i > 0 && n.duration > beat / 2 && rng.chance(opt.syncopation)) {
            Tick shift = beat / 4;
            n.start += shift;
            n.duration -= shift;
        }
        out.push_back(n);
    }
    return out;
}

// ---------------- MG-036 ----------------
namespace {
// MG-036 positions of a request (MG-2287 shares them with the conflict check).
struct SearchCell { Tick t = 0; bool strong = false; const ChordEvent* chord = nullptr; };
std::vector<SearchCell> searchCells(const SearchConstraints& c, const Context& ctx, Tick* step) {
    *step = ctx.beatTicks(c.startBar) / c.notesPerBeat;
    Tick t0 = ctx.barTick(c.startBar), t1 = ctx.barTick(c.startBar + c.bars);
    int positions = static_cast<int>((t1 - t0) / *step);
    std::vector<SearchCell> cells;
    for (int k = 0; k < positions; ++k) {
        Tick t = t0 + k * *step;
        cells.push_back({t, (t - t0) % ctx.timeMap.ticksPerBar(c.startBar) == 0, ctx.chordAt(t)});
    }
    return cells;
}

Status checkRepeatPattern(const SearchConstraints& c, std::size_t positions) {
    if (c.repeatOf.size() > positions) return Status::fail("search.bad_spec", "the repeat pattern is longer than the positions");
    for (std::size_t k = 0; k < c.repeatOf.size(); ++k)
        if (c.repeatOf[k] < -1 || c.repeatOf[k] >= static_cast<int>(k))
            return Status::fail("search.bad_spec", "repeat entry " + std::to_string(k) + " must be -1 or an earlier position");
    return okStatus();
}

int repeatSource(const SearchConstraints& c, std::size_t k) { return k < c.repeatOf.size() ? c.repeatOf[k] : -1; }

// Active constraints of the exact check; a loosened one is false here.
struct ActiveSet { bool range = true, maxLeap = true, endPitch = true, chordTones = true, repeat = true; };

// Exact depth-first check. Returns 1 feasible, 0 infeasible, -1 undecided (budget).
int exactFeasible(const SearchConstraints& c, const Context& ctx, const std::vector<SearchCell>& cells, const ActiveSet& a,
                  std::size_t* nodes) {
    const auto cand = a.range ? scalePitchesInRange(ctx, c.low, c.high) : scalePitchesInRange(ctx, 0, 127);
    const int endPc = c.endPitchClass < 0 ? ctx.key.tonic : pc(c.endPitchClass);
    const int maxLeap = a.maxLeap ? c.maxLeap : 127;
    std::vector<std::vector<int>> allowed(cells.size());
    for (std::size_t k = 0; k < cells.size(); ++k)
        for (int p : cand) {
            if (a.chordTones && c.chordTonesOnStrongBeats && cells[k].strong && cells[k].chord && !isChordTone(cells[k].chord, p)) continue;
            if (a.endPitch && k + 1 == cells.size() && pc(p) != endPc) continue;
            allowed[k].push_back(p);
        }
    std::vector<int> seq;
    bool budget = false;
    std::function<bool(std::size_t)> dfs = [&](std::size_t k) -> bool {
        if (k == cells.size()) return true;
        const int src = a.repeat ? repeatSource(c, k) : -1;
        for (int p : allowed[k]) {
            if (++*nodes > kMelodyConflictNodeBudget) { budget = true; return false; }
            if (src >= 0 && p != seq[static_cast<std::size_t>(src)]) continue;
            if (!seq.empty() && std::abs(p - seq.back()) > maxLeap) continue;
            seq.push_back(p);
            if (dfs(k + 1)) return true;
            seq.pop_back();
            if (budget) return false;
        }
        return false;
    };
    const bool ok = dfs(0);
    if (ok) return 1;
    return budget ? -1 : 0;
}
}  // namespace

Result<MelodyConflictReport> explainMelodyConflict(const SearchConstraints& c, const Context& ctx) {
    using R = Result<MelodyConflictReport>;
    if (c.bars <= 0 || c.notesPerBeat < 1 || c.beamWidth < 1) return R::fail("search.bad_spec", "invalid search constraints");
    Tick step = 0;
    const auto cells = searchCells(c, ctx, &step);
    if (auto st = checkRepeatPattern(c, cells.size()); !st.ok()) return st.error();
    MelodyConflictReport rep;
    ActiveSet a;
    const int all = exactFeasible(c, ctx, cells, a, &rep.nodes);
    if (all != 0) {
        rep.status = all == 1 ? "feasible" : "undecided";
        return rep;
    }
    rep.status = "infeasible";
    // Deletion filter in the fixed order: loosen one constraint; if the request stays infeasible it is not needed.
    struct Named { const char* name; bool ActiveSet::*flag; bool present; };
    const Named order[] = {{"range", &ActiveSet::range, true},
                           {"max_leap", &ActiveSet::maxLeap, true},
                           {"end_pitch", &ActiveSet::endPitch, true},
                           {"chord_tones_strong_beats", &ActiveSet::chordTones, c.chordTonesOnStrongBeats},
                           {"repeat_pattern", &ActiveSet::repeat, !c.repeatOf.empty()}};
    for (const auto& n : order) {
        if (!n.present) { a.*(n.flag) = false; continue; }
        a.*(n.flag) = false;
        const int r = exactFeasible(c, ctx, cells, a, &rep.nodes);
        if (r != 0) {
            a.*(n.flag) = true;  // needed (a feasible or undecided result keeps it)
            rep.conflict.push_back(n.name);
        }
    }
    return rep;
}

Result<std::vector<Note>> constrainedMelody(const SearchConstraints& c, const Context& ctx, RandomStream& rng) {
    using R = Result<std::vector<Note>>;
    if (c.bars <= 0 || c.notesPerBeat < 1 || c.beamWidth < 1) return R::fail("search.bad_spec", "invalid search constraints");
    auto cand = scalePitchesInRange(ctx, c.low, c.high);
    int endPc = c.endPitchClass < 0 ? ctx.key.tonic : pc(c.endPitchClass);
    Tick step = 0;
    const auto cells = searchCells(c, ctx, &step);
    if (auto st = checkRepeatPattern(c, cells.size()); !st.ok()) return st.error();
    const Tick t0 = ctx.barTick(c.startBar);
    int positions = static_cast<int>(cells.size());
    struct State { std::vector<int> seq; double score; };
    std::vector<State> beam = {{{}, 0.0}};
    for (int k = 0; k < positions; ++k) {
        bool strong = cells[static_cast<std::size_t>(k)].strong;
        const ChordEvent* ch = cells[static_cast<std::size_t>(k)].chord;
        const int src = repeatSource(c, static_cast<std::size_t>(k));
        std::vector<State> next;
        for (const auto& st : beam) {
            for (int p : cand) {
                if (c.chordTonesOnStrongBeats && strong && ch && !isChordTone(ch, p)) continue;
                if (k == positions - 1 && pc(p) != endPc) continue;
                if (src >= 0 && p != st.seq[static_cast<std::size_t>(src)]) continue;  // MG-2287 (only when set)
                double sc = st.score;
                if (!st.seq.empty()) {
                    int leap = std::abs(p - st.seq.back());
                    if (leap > c.maxLeap) continue;
                    sc -= leap * 0.5;
                    if (leap == 0) sc -= 1.0;
                    if (leap <= 2) sc += 0.5;
                }
                sc += rng.uniform() * 0.25;  // seeded tie-break / variety
                State ns{st.seq, sc};
                ns.seq.push_back(p);
                next.push_back(std::move(ns));
            }
        }
        if (next.empty()) {
            std::string why = "no melody satisfies the constraints at position " + std::to_string(k);
            auto rep = explainMelodyConflict(c, ctx);
            if (rep.ok()) {
                if (rep.value().status == "infeasible") {
                    std::string names;
                    for (const auto& n : rep.value().conflict) names += (names.empty() ? "" : ", ") + n;
                    why += "; minimal conflict: " + names;
                } else if (rep.value().status == "feasible") {
                    why += "; a line exists, widen the beam (beamWidth " + std::to_string(c.beamWidth) + ")";
                } else {
                    why += "; undecided within the search budget";
                }
            }
            return R::fail("search.infeasible", why);
        }
        std::stable_sort(next.begin(), next.end(), [](const State& a, const State& b) { return a.score > b.score; });
        if (static_cast<int>(next.size()) > c.beamWidth) next.resize(static_cast<std::size_t>(c.beamWidth));
        beam = std::move(next);
    }
    std::vector<Note> out;
    for (int k = 0; k < positions; ++k) {
        if (c.tieRepeats && !out.empty() && repeatSource(c, static_cast<std::size_t>(k)) == k - 1) {
            out.back().duration += step;  // MG-2287 tie: the earlier note holds through this position
            continue;
        }
        out.push_back({0, t0 + k * step, step, beam.front().seq[static_cast<std::size_t>(k)], 90});
    }
    return out;
}

// ---------------- MG-2239 AC-1 ----------------
bool melodyFeasible(const SearchConstraints& c, const Context& ctx) {
    if (c.bars <= 0 || c.notesPerBeat < 1) return false;
    const auto cand = scalePitchesInRange(ctx, c.low, c.high);
    const int endPc = c.endPitchClass < 0 ? ctx.key.tonic : pc(c.endPitchClass);
    const Tick step = ctx.beatTicks(c.startBar) / c.notesPerBeat;
    if (step <= 0) return false;
    const Tick t0 = ctx.barTick(c.startBar), t1 = ctx.barTick(c.startBar + c.bars);
    const int positions = static_cast<int>((t1 - t0) / step);
    if (positions <= 0) return false;
    std::vector<char> reach(cand.size(), 1);  // before position 0 every pitch may start
    for (int k = 0; k < positions; ++k) {
        const Tick t = t0 + k * step;
        const bool strong = (t - t0) % ctx.timeMap.ticksPerBar(c.startBar) == 0;
        const ChordEvent* ch = ctx.chordAt(t);
        std::vector<char> next(cand.size(), 0);
        bool any = false;
        for (std::size_t i = 0; i < cand.size(); ++i) {
            const int p = cand[i];
            if (c.chordTonesOnStrongBeats && strong && ch && !isChordTone(ch, p)) continue;
            if (k == positions - 1 && pc(p) != endPc) continue;
            bool from = k == 0;
            for (std::size_t j = 0; !from && j < cand.size(); ++j) from = reach[j] && std::abs(p - cand[j]) <= c.maxLeap;
            if (from) next[i] = any = 1;
        }
        if (!any) return false;
        reach = std::move(next);
    }
    return true;
}

namespace {
constexpr const char* kConstraintNames[] = {"range", "max_leap", "end_pitch_class", "chord_tones_on_strong_beats"};
// The request with only the constraints in `kept` (indices into kConstraintNames); the others take their loosest form.
SearchConstraints withOnly(const SearchConstraints& c, const std::vector<int>& kept, const Context& ctx) {
    SearchConstraints r = c;
    auto has = [&kept](int i) { return std::find(kept.begin(), kept.end(), i) != kept.end(); };
    if (!has(0)) { r.low = 21; r.high = 108; }
    if (!has(1)) r.maxLeap = 127;
    if (!has(2)) r.endPitchClass = -2;  // marker: any final pitch class
    if (!has(3)) r.chordTonesOnStrongBeats = false;
    (void)ctx;
    return r;
}
bool feasibleWith(const SearchConstraints& c, const std::vector<int>& kept, const Context& ctx) {
    SearchConstraints r = withOnly(c, kept, ctx);
    if (r.endPitchClass != -2) return melodyFeasible(r, ctx);
    for (int p = 0; p < 12; ++p) {  // any final pitch class: feasible when some pitch class works
        r.endPitchClass = p;
        if (melodyFeasible(r, ctx)) return true;
    }
    return false;
}
// QuickXplain (Junker 2004): background `b` (kept constraints), `delta` the last addition, `cs` the candidates.
std::vector<int> quickXplain(const SearchConstraints& c, const Context& ctx, const std::vector<int>& b, bool deltaNonEmpty, const std::vector<int>& cs) {
    if (deltaNonEmpty && !feasibleWith(c, b, ctx)) return {};
    if (cs.size() == 1) return cs;
    const std::size_t half = cs.size() / 2;
    const std::vector<int> c1(cs.begin(), cs.begin() + static_cast<std::ptrdiff_t>(half)), c2(cs.begin() + static_cast<std::ptrdiff_t>(half), cs.end());
    std::vector<int> b1 = b;
    b1.insert(b1.end(), c1.begin(), c1.end());
    const std::vector<int> d2 = quickXplain(c, ctx, b1, !c1.empty(), c2);
    std::vector<int> b2 = b;
    b2.insert(b2.end(), d2.begin(), d2.end());
    const std::vector<int> d1 = quickXplain(c, ctx, b2, !d2.empty(), c1);
    std::vector<int> out = d1;
    out.insert(out.end(), d2.begin(), d2.end());
    return out;
}
}  // namespace

MelodyConflict minimalMelodyConflict(const SearchConstraints& c, const Context& ctx) {
    MelodyConflict out;
    const std::vector<int> all = {0, 1, 2, 3};
    if (feasibleWith(c, all, ctx)) return out;
    if (!feasibleWith(c, {}, ctx)) {
        out.kind = MelodyConflict::Kind::BackgroundOnly;
        return out;
    }
    std::vector<int> set = quickXplain(c, ctx, {}, false, all);
    std::stable_sort(set.begin(), set.end());  // distinct constraint indices: the order is total either way (unspecified-order guard)
    out.kind = MelodyConflict::Kind::Conflict;
    for (int i : set) out.names.emplace_back(kConstraintNames[i]);
    return out;
}

// ---------------- MG-037 ----------------
Result<MarkovModel> trainMarkov(const std::vector<TrainingSequence>& corpus, int order) {
    if (order < 1 || order > 4) return Result<MarkovModel>::fail("markov.bad_order", "order must be 1..4");
    MarkovModel m;
    m.order = order;
    for (const auto& seq : corpus) {
        if (!(seq.provenance == "original" || seq.provenance.rfind("approved:", 0) == 0))
            return Result<MarkovModel>::fail("markov.unapproved_corpus", "training sequence provenance '" + seq.provenance + "' is not original or approved");
        std::vector<int> iv;
        for (std::size_t i = 1; i < seq.pitches.size(); ++i) iv.push_back(seq.pitches[i] - seq.pitches[i - 1]);
        for (std::size_t i = static_cast<std::size_t>(order); i < iv.size() + 1 && i < iv.size(); ++i) {
            std::vector<int> ctx(iv.begin() + static_cast<std::ptrdiff_t>(i) - order, iv.begin() + static_cast<std::ptrdiff_t>(i));
            m.counts[ctx][iv[i]]++;
        }
    }
    return m;
}

std::vector<int> sampleMarkov(const MarkovModel& m, int start, int length, int low, int high, RandomStream& rng) {
    std::vector<int> out = {std::clamp(start, low, high)};
    std::vector<int> hist;
    std::map<int, int> fallback;
    for (const auto& [ctx, nexts] : m.counts)
        for (const auto& [iv, n] : nexts) fallback[iv] += n;
    auto pick = [&](const std::map<int, int>& dist) {
        std::vector<int> keys;
        std::vector<double> w;
        for (const auto& [k, v] : dist) { keys.push_back(k); w.push_back(double(v)); }
        int i = rng.weighted(w);
        return i < 0 ? 0 : keys[static_cast<std::size_t>(i)];
    };
    while (static_cast<int>(out.size()) < length) {
        std::vector<int> ctx;
        if (static_cast<int>(hist.size()) >= m.order) ctx.assign(hist.end() - m.order, hist.end());
        auto it = m.counts.find(ctx);
        int iv = (it != m.counts.end()) ? pick(it->second) : (fallback.empty() ? 0 : pick(fallback));
        int p = out.back() + iv;
        if (p < low || p > high) { iv = -iv; p = out.back() + iv; }
        p = std::clamp(p, low, high);
        hist.push_back(p - out.back());
        out.push_back(p);
    }
    return out;
}

// ---------------- MG-2288 ----------------
MarkovScore markovIntervalScore(const MarkovModel& m, const std::vector<int>& intervals, const std::set<int>& vocabulary) {
    MarkovScore s;
    s.intervals = intervals.size();
    if (intervals.empty()) return s;
    std::map<int, int> unigram;
    for (const auto& [ctx, nexts] : m.counts)
        for (const auto& [iv, n] : nexts) unigram[iv] += n;
    const double v = static_cast<double>(vocabulary.size());
    auto prob = [v](const std::map<int, int>* dist, int iv) {
        double total = 0.0, hit = 0.0;
        if (dist) {
            for (const auto& [k, n] : *dist) total += n;
            if (auto it = dist->find(iv); it != dist->end()) hit = it->second;
        }
        return (hit + 1.0) / (total + v);
    };
    double sum = 0.0;
    std::size_t seen = 0;
    for (std::size_t k = 0; k < intervals.size(); ++k) {
        if (k == 0) {
            sum += pmath::log2(prob(&unigram, intervals[0]));
            if (unigram.count(intervals[0])) ++seen;
            continue;
        }
        const auto it = m.counts.find(std::vector<int>{intervals[k - 1]});
        sum += pmath::log2(prob(it == m.counts.end() ? nullptr : &it->second, intervals[k]));
        if (it != m.counts.end()) ++seen;
    }
    s.meanLog2 = sum / static_cast<double>(intervals.size());
    s.seenShare = static_cast<double>(seen) / static_cast<double>(intervals.size());
    return s;
}

// ---------------- MG-049 ----------------
Result<RecurrenceResult> recurTheme(const Motif& theme, const std::vector<Section>& sections, const std::vector<std::string>& labels,
                                    const Context& ctx, int tonicPitch, RandomStream& rng) {
    RecurrenceResult r;
    int k = 0;
    for (const auto& label : labels) {
        auto it = std::find_if(sections.begin(), sections.end(), [&](const Section& s) { return s.label == label; });
        if (it == sections.end()) return Result<RecurrenceResult>::fail("gen.unknown_section", "no section labeled '" + label + "'");
        Motif m = theme;
        std::string transform = "original";
        int tp = tonicPitch;
        if (it->type == "breakdown") { m = augment(theme, 2); transform = "augmented"; }
        else if (it->type == "climax" || it->energy >= 0.95) { tp = tonicPitch + 12; transform = "octave_up"; }
        else if (k > 0 && it->type != "chorus" && it->type != "theme") { m = transpose(theme, rng.chance(0.5) ? 2 : -2); transform = "transposed"; }
        m.id = theme.id;
        Tick start = ctx.barTick(it->startBar);
        auto notes = placeMotif(m, start, ctx, tp);
        r.notes.insert(r.notes.end(), notes.begin(), notes.end());
        r.instances.push_back({label, start, transform});
        ++k;
    }
    return r;
}

double motifSimilarity(const std::vector<int>& degIntervals, const std::vector<Note>& notes) {
    if (degIntervals.empty() || notes.size() < degIntervals.size() + 1) return 0.0;
    std::vector<const Note*> sorted;
    for (const auto& n : notes) sorted.push_back(&n);
    std::stable_sort(sorted.begin(), sorted.end(), [](const Note* a, const Note* b) { return a->start < b->start; });
    double best = 0.0;
    for (std::size_t w = 0; w + degIntervals.size() < sorted.size(); ++w) {
        double score = 0.0;
        for (std::size_t i = 0; i < degIntervals.size(); ++i) {
            int semis = sorted[w + i + 1]->pitch - sorted[w + i]->pitch;
            int expected = static_cast<int>(std::lround(degIntervals[i] * 12.0 / 7.0));
            int sa = (semis > 0) - (semis < 0), sb = (expected > 0) - (expected < 0);
            if (sa == sb && std::abs(semis - expected) <= 1) score += 1.0;
            else if (sa == sb) score += 0.5;
        }
        best = std::max(best, score / double(degIntervals.size()));
    }
    return best;
}

// ---------------- MG-760 (R6-200) boundary-aware melody mode ----------------
std::string engineModeName(EngineMode m) { return m == EngineMode::BoundaryAware ? "boundary-aware" : "default"; }

std::optional<EngineMode> engineModeFromName(const std::string& name) {
    if (name == "default") return EngineMode::Default;
    if (name == "boundary-aware") return EngineMode::BoundaryAware;
    return std::nullopt;
}

void applyBoundaryClose(std::vector<Note>& notes, const FormCue& form, const Context& ctx, Tick cellEnd, int low, int high) {
    if (notes.empty() || low > high) return;
    std::size_t last = 0;
    for (std::size_t i = 1; i < notes.size(); ++i)
        if (notes[i].start > notes[last].start || (notes[i].start == notes[last].start && notes[i].pitch > notes[last].pitch)) last = i;
    Note& n = notes[last];
    if (n.start >= cellEnd) return;
    std::vector<int> closing;
    for (const auto& cue : form.cadences)
        if (cue.end == cellEnd && !cue.targets.empty()) closing = cue.targets;  // the last such cue wins
    if (closing.empty()) closing = {((ctx.key.tonic % 12) + 12) % 12};
    auto isClosing = [&](int p) {
        const int c = ((p % 12) + 12) % 12;
        return std::find_if(closing.begin(), closing.end(), [&](int t) { return ((t % 12) + 12) % 12 == c; }) != closing.end();
    };
    auto taken = [&](int p) {
        for (std::size_t i = 0; i < notes.size(); ++i)
            if (i != last && notes[i].start == n.start && notes[i].pitch == p) return true;
        return false;
    };
    int best = -1;
    for (int p = std::max(0, low); p <= std::min(127, high); ++p) {
        if (!isClosing(p) || taken(p)) continue;
        if (best < 0 || std::abs(p - n.pitch) < std::abs(best - n.pitch)) best = p;  // ascending scan: ties keep the lower pitch
    }
    if (best < 0) return;
    n.pitch = best;
    n.duration = cellEnd - n.start;
}

// ---------------- MG-2383 Markov set distinctness ----------------
namespace {
std::vector<int> intervalsOf(const std::vector<int>& s) {
    std::vector<int> iv;
    for (std::size_t i = 1; i < s.size(); ++i) iv.push_back(s[i] - s[i - 1]);
    return iv;
}
}  // namespace

Result<MarkovSetReport> markovSetDistinctness(const std::vector<TrainingSequence>& corpus, const std::vector<std::vector<int>>& walks,
                                              const std::vector<std::vector<int>>& expectation, int window) {
    if (window < 2) return Result<MarkovSetReport>::fail("markov.bad_window", "the copy window must be at least 2 pitches");
    std::vector<std::vector<int>> ci, wi, ei;
    for (const auto& c : corpus) ci.push_back(intervalsOf(c.pitches));
    for (const auto& w : walks) wi.push_back(intervalsOf(w));
    for (const auto& e : expectation) ei.push_back(intervalsOf(e));
    MarkovSetReport r;
    for (std::size_t c = 0; c < ci.size(); ++c)
        for (std::size_t e = 0; e < ei.size(); ++e)
            if (!ci[c].empty() && ci[c] == ei[e]) r.shared.push_back({c, e});
    const std::size_t len = static_cast<std::size_t>(window - 1);  // intervals in a window
    for (std::size_t w = 0; w < wi.size(); ++w) {
        for (std::size_t c = 0; c < ci.size(); ++c) {
            if (wi[w].size() < len || ci[c].size() < len) continue;
            bool found = false;
            for (std::size_t a = 0; !found && a + len <= wi[w].size(); ++a)
                for (std::size_t b = 0; !found && b + len <= ci[c].size(); ++b)
                    if (std::equal(wi[w].begin() + static_cast<std::ptrdiff_t>(a), wi[w].begin() + static_cast<std::ptrdiff_t>(a + len),
                                   ci[c].begin() + static_cast<std::ptrdiff_t>(b))) {
                        r.copies.push_back({w, c, a, b});
                        found = true;
                    }
        }
        for (std::size_t e = 0; e < ei.size(); ++e)
            if (!wi[w].empty() && wi[w] == ei[e]) r.walkHeld.push_back({w, e});
    }
    return r;
}

}  // namespace mg::gen
