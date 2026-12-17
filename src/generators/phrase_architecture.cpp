// MG-224 phrase architecture (see phrase_architecture.h). Original implementation.
#include "midigenesis/generators/phrase_architecture.h"

#include <algorithm>
#include <cstdlib>
#include <map>
#include <optional>
#include <set>

#include "midigenesis/generators/motif_transforms.h"
#include "strategy_support.h"

namespace mg::gen::phrase {

const std::vector<Structure>& allStructures() {
    static const std::vector<Structure> v = {Structure::Sentence, Structure::ContrastingPeriod, Structure::CompoundPeriod, Structure::RoundedPhrase,
                                             Structure::SequenceToCadence, Structure::AntecedentExpansion, Structure::Elision, Structure::Truncation};
    return v;
}

std::string structureId(Structure s) {
    switch (s) {
        case Structure::Sentence: return "sentence";
        case Structure::ContrastingPeriod: return "contrasting_period";
        case Structure::CompoundPeriod: return "compound_period";
        case Structure::RoundedPhrase: return "rounded";
        case Structure::SequenceToCadence: return "sequence_to_cadence";
        case Structure::AntecedentExpansion: return "antecedent_expansion";
        case Structure::Elision: return "elision";
        case Structure::Truncation: return "truncation";
    }
    return "unknown";
}

Result<PhrasePlan> makePlan(Structure s, int u) {
    if (u < 1 || u > 4) return Result<PhrasePlan>::fail("phrase.bad_param", "unit size must be 1..4 bars");
    PhrasePlan p;
    p.structure = s;
    p.name = structureId(s);
    p.unitBars = u;
    p.cadenceHarmony = "half cadence: V; authentic cadence: V-I";
    auto add = [&](Function f, int bars, int material, int transpose = 0, Cadence c = Cadence::None, bool elided = false) {
        if (bars < 1) return;
        p.units.push_back({f, p.totalBars, bars, material, transpose, c, elided});
        p.totalBars += bars;
    };
    using F = Function;
    using C = Cadence;
    auto sentence = [&](C end) { add(F::BasicIdea, u, 0); add(F::Repetition, u, 0); add(F::Continuation, u, 0); add(F::Cadential, u, -1, 0, end); };
    switch (s) {
        case Structure::Sentence:
            sentence(C::Authentic);
            p.phrases = {{0, 4 * u, C::Authentic}};
            break;
        case Structure::ContrastingPeriod:
            add(F::BasicIdea, u, 0); add(F::ContrastingIdea, u, 1, 0, C::Half);
            add(F::NewIdea, u, 2); add(F::Cadential, u, -1, 0, C::Authentic);
            p.phrases = {{0, 2 * u, C::Half}, {2 * u, 2 * u, C::Authentic}};
            break;
        case Structure::CompoundPeriod:
            sentence(C::Half); sentence(C::Authentic);
            p.phrases = {{0, 4 * u, C::Half}, {4 * u, 4 * u, C::Authentic}};
            break;
        case Structure::RoundedPhrase:
            add(F::BasicIdea, u, 0); add(F::ContrastingIdea, u, 1, 0, C::Half); add(F::Return, u, 0, 0, C::Authentic);
            p.phrases = {{0, 3 * u, C::Authentic}};
            break;
        case Structure::SequenceToCadence:
            add(F::BasicIdea, u, 0); add(F::Sequence, u, 0, -1); add(F::Sequence, u, 0, -2); add(F::Cadential, u, -1, 0, C::Authentic);
            p.phrases = {{0, 4 * u, C::Authentic}};
            break;
        case Structure::AntecedentExpansion:
            add(F::BasicIdea, u, 0); add(F::ContrastingIdea, u, 1); add(F::Extension, u, 1, -1, C::Half);
            add(F::BasicIdea, u, 0); add(F::Cadential, u, -1, 0, C::Authentic);
            p.phrases = {{0, 3 * u, C::Half}, {3 * u, 2 * u, C::Authentic}};
            break;
        case Structure::Elision:
            if (u >= 2) { add(F::BasicIdea, u, 0); add(F::Cadential, u - 1, -1, 0, C::Authentic, true); }
            else add(F::BasicIdea, u, 0, 0, C::Authentic, true);
            add(F::BasicIdea, u, 0); add(F::Cadential, u, -1, 0, C::Authentic);
            p.phrases = {{0, 2 * u, C::Authentic}, {2 * u - 1, 2 * u, C::Authentic}};
            break;
        case Structure::Truncation:
            add(F::BasicIdea, u, 0); add(F::ContrastingIdea, u, 1, 0, C::Half);
            if (u >= 2) { add(F::BasicIdea, u, 0); add(F::Cadential, u - 1, -1, 0, C::Authentic); }
            else add(F::Cadential, 1, -1, 0, C::Authentic);
            p.phrases = {{0, 2 * u, C::Half}, {2 * u, 2 * u - 1, C::Authentic}};
            break;
    }
    for (const auto& un : p.units)
        if (un.cadence != C::None) p.cadences.push_back({un.elided ? un.startBar + un.bars : un.startBar + un.bars - 1, un.cadence, un.elided});
    return p;
}

// ======================= realisation =======================
namespace {
using namespace mg::gen::detail;
using V = std::vector<Note>;
using R = Result<V>;

struct MatNote { int degree; Tick onset; Tick duration; };
using Material = std::vector<MatNote>;

// Rhythm cells per beat; kind 0 basic idea, 1 contrasting idea (longer values), 2 new idea (busier).
Material makeMaterial(RandomStream& rng, int kind, int bars, int beatsPerBar, Tick beat, int direction) {
    Material m;
    int deg = kind == 1 ? (rng.chance(0.5) ? 4 : 2) : kind == 2 ? std::vector<int>{0, 2, 4}[rng.below(3)] : std::vector<int>{0, 2, 4}[rng.below(3)];
    Tick t = 0;
    int total = bars * beatsPerBar;
    for (int b = 0; b < total;) {
        std::vector<Tick> cell;
        int used = 1;
        bool canLong = b + 1 < total && (b % beatsPerBar) + 1 < beatsPerBar;
        double w[3];
        if (kind == 0) { w[0] = 0.45; w[1] = 0.35; w[2] = canLong ? 0.2 : 0.0; }
        else if (kind == 1) { w[0] = 0.4; w[1] = 0.15; w[2] = canLong ? 0.45 : 0.0; }
        else { w[0] = 0.4; w[1] = 0.6; w[2] = 0.0; }
        int c = rng.weighted({w[0], w[1], w[2]});
        if (c == 2) { cell = {2 * beat}; used = 2; }
        else if (c == 1) cell = {beat / 2, beat - beat / 2};
        else cell = {beat};
        for (Tick d : cell) {
            if (!m.empty()) {
                int step = std::vector<int>{-2, -1, -1, 1, 1, 2}[rng.below(6)];
                if (kind == 1 && rng.chance(0.6)) step = direction * std::abs(step);
                deg += step;
                deg = std::clamp(deg, -5, 9);
            }
            m.push_back({deg, t, d});
            t += d;
        }
        b += used;
    }
    return m;
}

struct Realiser {
    const PhrasePlan& plan;
    const StrategyInput& in;
    int startBar;
    int tonicPitch = 0;
    std::vector<int> cands;
    V out;
    std::vector<Tick> cadenceStarts;  // cadence notes are never altered by a later approach fix-up

    int fold(int p) const {
        if (in.high - in.low >= 12) { while (p > in.high) p -= 12; while (p < in.low) p += 12; return p; }
        int best = cands.front();
        for (int c : cands) if (std::abs(c - p) < std::abs(best - p)) best = c;
        return best;
    }
    int pitchOf(int degree) const { return fold(theory::degreeToPitch(degree, tonicPitch, in.ctx.scale())); }
    Tick barTick(int relBar) const { return in.ctx.barTick(startBar + relBar); }
    Tick beatAt(int relBar) const { return in.ctx.beatTicks(startBar + relBar); }

    // MG-621 chord_snap: every statement of one material (the basic idea and its repetition, the two fragments) moves by
    // the same extra scale-step shift, chosen once for the phrase; the statement notes are then frozen and only the free
    // notes (approach lines, cadence) get the note-level snap.
    bool snap = false;
    std::map<int, int> shift;                 // material key -> extra scale steps
    std::map<int, std::vector<int>> delta;    // material key -> semitone change per material note (same in every statement)
    std::set<std::pair<Tick, int>> statement; // (onset, pitch) of placed statement notes
    V materialNotes(const Material& m, int transpose, Tick start, Tick end, int velocity, bool accentFirst) const {
        V v;
        bool first = true;
        for (const auto& x : m) {
            Tick s = start + x.onset;
            if (s >= end) break;
            v.push_back({0, s, std::min(x.duration, end - s), pitchOf(x.degree + transpose), first && accentFirst ? 96 : velocity});
            first = false;
        }
        return v;
    }
    void placeMaterial(const Material& m, int transpose, Tick start, Tick end, int velocity, bool accentFirst, int key = -1) {
        const int k = snap && key >= 0 && shift.count(key) ? shift.at(key) : 0;
        V v = materialNotes(m, transpose + k, start, end, velocity, accentFirst);
        if (snap && key >= 0 && delta.count(key))
            for (std::size_t j = 0; j < v.size() && j < delta.at(key).size(); ++j) v[j].pitch += delta.at(key)[j];
        if (snap)
            for (const auto& n : v) statement.insert({n.start, n.pitch});
        out.insert(out.end(), v.begin(), v.end());
    }
    // MG-621 owner amendment 2026-12-03 (sentence design under chord_snap): statements restate one shared cell and each
    // takes the exact or scale-step shift with the most strong-beat chord tones.
    Tick callEnd = 0;           // the registry cuts notes at or after the engine call's end: they never count for a shift
    std::vector<int> scaleAll;  // every scale pitch 0..127, ascending
    bool chordToneAt(const Note& n) const {
        const ChordEvent* ch = in.ctx.chordAt(n.start);
        return ch && std::find(ch->pitchClasses.begin(), ch->pitchClasses.end(), theory::pc(n.pitch)) != ch->pitchClasses.end();
    }
    int strongChordTones(const V& v) const {
        int hits = 0;
        for (const auto& n : v) hits += n.start < callEnd && isStrongBeat(in.ctx, n.start) && chordToneAt(n) ? 1 : 0;
        return hits;
    }
    // Scale-step shift by k keeping the chromatic offset above the scale pitch at or below p; -1 outside 0..127.
    int stepShift(int p, int k) const {
        auto it = std::upper_bound(scaleAll.begin(), scaleAll.end(), p);
        if (it == scaleAll.begin()) return -1;
        const std::ptrdiff_t i = (it - scaleAll.begin()) - 1, j = i + k;
        if (j < 0 || j >= static_cast<std::ptrdiff_t>(scaleAll.size())) return -1;
        return scaleAll[static_cast<std::size_t>(j)] + (p - scaleAll[static_cast<std::size_t>(i)]);
    }
    // Places `cell` (onsets relative to its start) at `start`, cut at `end`, moved as a whole: exact transpositions t in
    // -12..12 keeping every pitch in the scale (t = 0 always allowed) and scale-step shifts k in -3..3, every pitch in
    // [low, high]; most strong-beat chord tones wins, exact over scale-step on equal counts, then the smaller shift, then
    // downwards. A candidate equal to `avoid` (the previous fragment's pitches) is skipped; if none remains the cell keeps
    // its pitches. The placed notes are statement notes (frozen for the note snap). Returns the chosen pitches.
    std::vector<int> placeStatement(const V& cell, Tick start, Tick end, bool accentFirst, const std::vector<int>* avoid) {
        V v;
        for (const auto& c : cell) {
            const Tick s = start + c.start;
            if (s >= end) break;
            v.push_back({0, s, std::min(c.duration, end - s), c.pitch, v.empty() && accentFirst ? 96 : 84});
        }
        std::vector<int> base;
        for (const auto& n : v) base.push_back(n.pitch);
        struct Best { bool found = false; int hits = -1, mag = 0; bool up = false; std::vector<int> pitches; };
        auto consider = [&](Best& b, int shift, const std::vector<int>& ps) {
            if (avoid && ps == *avoid) return;
            V t = v;
            for (std::size_t i = 0; i < t.size(); ++i) t[i].pitch = ps[i];
            const int hits = strongChordTones(t), mag = std::abs(shift);
            const bool up = shift > 0;
            if (!b.found || hits > b.hits || (hits == b.hits && (mag < b.mag || (mag == b.mag && !up && b.up)))) b = {true, hits, mag, up, ps};
        };
        Best exact, step;
        for (int t = -12; t <= 12; ++t) {
            std::vector<int> ps;
            bool ok = true;
            for (int p : base) {
                const int q = p + t;
                ok = ok && q >= in.low && q <= in.high && (t == 0 || std::binary_search(scaleAll.begin(), scaleAll.end(), q));
                ps.push_back(q);
            }
            if (ok) consider(exact, t, ps);
        }
        for (int k = -3; k <= 3; ++k) {
            std::vector<int> ps;
            bool ok = true;
            for (int p : base) {
                const int q = stepShift(p, k);
                ok = ok && q >= in.low && q <= in.high;
                ps.push_back(q);
            }
            if (ok) consider(step, k, ps);
        }
        const Best* pick = exact.found && (!step.found || exact.hits >= step.hits) ? &exact : step.found ? &step : nullptr;
        if (pick)
            for (std::size_t i = 0; i < v.size(); ++i) v[i].pitch = pick->pitches[i];
        std::vector<int> chosen;
        for (const auto& n : v) {
            statement.insert({n.start, n.pitch});
            chosen.push_back(n.pitch);
        }
        out.insert(out.end(), v.begin(), v.end());
        return chosen;
    }
    int lastPitchBefore(Tick t) const {
        const Note* best = nullptr;
        for (const auto& n : out) if (n.start < t && (!best || n.start > best->start)) best = &n;
        return best ? best->pitch : (in.low + in.high) / 2;
    }
    int nearestWithPc(int pitchClass, int around) const {
        int best = -1;
        for (int c : cands) if (theory::pc(c) == pitchClass && (best < 0 || std::abs(c - around) < std::abs(best - around))) best = c;
        return best;
    }
    // Stepwise approach line (one note per beat) toward a target pitch class.
    void approach(Tick start, Tick end, int targetPc, int relBar) {
        Tick beat = beatAt(relBar);
        int cur = lastPitchBefore(start);
        int target = nearestWithPc(targetPc, cur);
        for (Tick t = start; t < end; t += beat) {
            auto it = std::find(cands.begin(), cands.end(), cur);
            std::ptrdiff_t idx = it == cands.end() ? 0 : it - cands.begin();
            if (cur < target && idx + 1 < static_cast<std::ptrdiff_t>(cands.size())) ++idx;
            else if (cur > target && idx > 0) --idx;
            cur = cands[static_cast<std::size_t>(idx)];
            out.push_back({0, t, std::min(beat, end - t), cur, 84});
        }
    }
    void cadenceNote(Tick t, Tick dur, Cadence type) {
        int prev = lastPitchBefore(t);
        int pcGoal = type == Cadence::Authentic ? in.ctx.key.tonic : dominantPc(in);
        int goal = nearestWithPc(pcGoal, prev);
        out.push_back({0, t, dur, goal, 100});
        cadenceStarts.push_back(t);
        if (type != Cadence::Authentic) return;
        // authentic cadence: the preceding note becomes the scale step above or below the goal
        Note* pn = nullptr;
        for (auto& n : out) if (n.start < t && (!pn || n.start > pn->start)) pn = &n;
        // a directly preceding cadence note (half cadence then authentic cadence at unit size 1) is kept: V-I arrival
        if (!pn || std::find(cadenceStarts.begin(), cadenceStarts.end(), pn->start) != cadenceStarts.end()) return;
        auto it = std::find(cands.begin(), cands.end(), goal);
        std::ptrdiff_t gi = it - cands.begin();
        int above = gi + 1 < static_cast<std::ptrdiff_t>(cands.size()) ? cands[static_cast<std::size_t>(gi + 1)] : -1000;
        int below = gi > 0 ? cands[static_cast<std::size_t>(gi - 1)] : -1000;
        int pick = above < 0 ? below : below < 0 ? above : (std::abs(above - pn->pitch) <= std::abs(below - pn->pitch) ? above : below);
        if (pick > 0) pn->pitch = pick;
    }
};
}  // namespace

Result<std::vector<Note>> realize(const PhrasePlan& plan, const StrategyInput& in, int startBar, RandomStream& rng, std::vector<bool>* frozen,
                                  SentenceTheme* theme) {
    Realiser r{plan, in, startBar};
    r.snap = in.param("chord_snap") >= 0.5;
    // MG-621 owner amendment 2026-12-03: plans built from the sentence (a continuation unit) use the sentence design
    // under chord_snap; a caller without a shared theme gets one for this plan only.
    const bool design = r.snap && std::any_of(plan.units.begin(), plan.units.end(), [](const Unit& un) { return un.function == Function::Continuation; });
    SentenceTheme localTheme;
    if (design && !theme) theme = &localTheme;
    if (design) {
        r.callEnd = in.ctx.barTick(in.startBar + in.bars);
        const auto sc = in.ctx.scale();
        for (int p = 0; p <= 127; ++p)
            if (theory::inScale(p, in.ctx.key.tonic, sc)) r.scaleAll.push_back(p);
    }
    r.cands = scalePitches(in);
    if (withPc(r.cands, in.ctx.key.tonic).empty() || withPc(r.cands, dominantPc(in)).empty())
        return R::fail("phrase.infeasible", "the register holds no tonic or no dominant pitch for the cadences");
    int mid = (in.low + in.high) / 2;
    r.tonicPitch = mid - theory::pc(mid - in.ctx.key.tonic);
    int beats = in.ctx.timeMap.meterAtBar(startBar).numerator;
    Tick beat = in.ctx.beatTicks(startBar);
    Material m0 = makeMaterial(rng, 0, plan.unitBars, beats, beat, 0);
    int dir = m0.back().degree >= m0.front().degree ? -1 : 1;  // contrasting idea moves the other way
    Material m1 = makeMaterial(rng, 1, plan.unitBars, beats, beat, dir);
    Material m2 = makeMaterial(rng, 2, plan.unitBars, beats, beat, -dir);
    const Material* mats[] = {&m0, &m1, &m2};

    auto fragmentOf = [&](Tick s, Tick e) -> Result<Material> {
        motif::Figure fig;
        Tick half = (e - s) / 2;
        fig.span = e - s;
        std::size_t count = 0;
        for (const auto& x : m0) {
            fig.notes.push_back({x.degree, x.onset, x.duration, 84, false});
            if (x.onset < half) ++count;
        }
        auto fr = motif::fragment(fig, 0, std::max<std::size_t>(1, count));
        if (!fr) return fr.error();
        Material frag;
        for (const auto& x : fr.value().notes) frag.push_back({x.degree, x.onset, std::min(x.duration, half - x.onset)});
        return frag;
    };
    constexpr int kFragmentKey = 3;
    if (r.snap && !(design && theme->set)) {
        // MG-621: one extra shift per material, chosen over all of its statements in this phrase (most strong-beat chord
        // tones; all notes in the register when the unshifted material is; then the smallest shift, downwards first).
        struct Placement { int key; Material m; int transpose; Tick s, e; };
        std::vector<Placement> pls;
        for (const auto& un : plan.units) {
            Tick s = r.barTick(un.startBar), e = r.barTick(un.startBar + un.bars);
            Tick bodyEnd = un.cadence != Cadence::None && !un.elided ? r.barTick(un.startBar + un.bars - 1) : e;
            if (un.function == Function::Continuation) {
                auto frag = fragmentOf(s, e);
                if (!frag) return frag.error();
                pls.push_back({kFragmentKey, frag.value(), 0, s, s + (e - s) / 2});
                pls.push_back({kFragmentKey, frag.value(), -1, s + (e - s) / 2, bodyEnd});
            } else if (un.function != Function::Cadential && un.material >= 0) {
                pls.push_back({un.material, *mats[un.material], un.transpose, s, bodyEnd});
            }
        }
        auto chordTone = [&](const Note& n) {
            const ChordEvent* ch = in.ctx.chordAt(n.start);
            return ch && std::find(ch->pitchClasses.begin(), ch->pitchClasses.end(), theory::pc(n.pitch)) != ch->pitchClasses.end();
        };
        for (int key = 0; key <= kFragmentKey; ++key) {
            // For a shift k: per material note j, the semitone change d (|d| <= 5, keeping every statement's note in the
            // register) that makes the most strong-beat occurrences of note j chord tones (ties: smallest |d|, then down).
            auto plan_k = [&](int k, std::vector<int>& d) {
                std::vector<V> statements;
                for (const auto& p : pls)
                    if (p.key == key) statements.push_back(r.materialNotes(p.m, p.transpose + k, p.s, p.e, 84, false));
                std::size_t len = 0;
                for (const auto& v : statements) len = std::max(len, v.size());
                d.assign(len, 0);
                int total = 0;
                for (std::size_t j = 0; j < len; ++j) {
                    int bestHits = -1, bestD = 0, bestLeaps = 0;
                    for (int m = 0; m <= 5; ++m)
                        for (int dd : {-m, m}) {
                            if (m == 0 && dd != 0) continue;
                            int hits = 0, leaps = 0;  // leaps: steps to the neighbours (<= 2 semitones) the change turns into leaps
                            bool ok = true;
                            for (const auto& v : statements) {
                                if (j >= v.size()) continue;
                                Note n = v[j];
                                n.pitch += dd;
                                if (n.pitch < in.low || n.pitch > in.high) { ok = false; break; }
                                if (isStrongBeat(in.ctx, n.start) && chordTone(n)) ++hits;
                                if (j > 0) {
                                    const int prev = v[j - 1].pitch + d[j - 1];
                                    if (std::abs(v[j].pitch - v[j - 1].pitch) <= 2 && std::abs(n.pitch - prev) > 2) ++leaps;
                                }
                                if (j + 1 < v.size() && std::abs(v[j + 1].pitch - v[j].pitch) <= 2 && std::abs(v[j + 1].pitch - n.pitch) > 2) ++leaps;
                            }
                            if (ok && (hits > bestHits || (hits == bestHits && leaps < bestLeaps))) { bestHits = hits; bestD = dd; bestLeaps = leaps; }
                        }
                    d[j] = bestD;
                    total += std::max(0, bestHits);
                }
                return total;
            };
            std::vector<int> bestDelta;
            int bestK = 0, bestCt = plan_k(0, bestDelta);
            for (int m = 1; m <= 3; ++m)
                for (int k : {-m, m}) {
                    std::vector<int> d;
                    const int ct = plan_k(k, d);
                    if (ct > bestCt) { bestCt = ct; bestK = k; bestDelta = d; }
                }
            r.shift[key] = bestK;
            r.delta[key] = bestDelta;
        }
        if (design) {
            // the first sentence of the engine call fixes the fitted basic idea (onsets relative to its start)
            for (const auto& un : plan.units)
                if (un.function == Function::BasicIdea && un.material == 0) {
                    const Tick s = r.barTick(un.startBar), e = r.barTick(un.startBar + un.bars);
                    V cell = r.materialNotes(m0, un.transpose + r.shift[0], s, e, 84, false);
                    for (std::size_t j = 0; j < cell.size() && j < r.delta[0].size(); ++j) cell[j].pitch += r.delta[0][j];
                    for (auto& n : cell) n.start -= s;
                    theme->cell = cell;
                    theme->set = true;
                    break;
                }
        }
    }
    // The fragment of the shared basic idea: its first half, durations cut at the half.
    auto themeFragment = [&](Tick half) {
        V f;
        for (const auto& n : theme->cell)
            if (n.start < half) f.push_back({0, n.start, std::min(n.duration, half - n.start), n.pitch, 84});
        if (f.empty() && !theme->cell.empty()) f.push_back(theme->cell.front());
        return f;
    };
    std::vector<int> lastFragment;  // pitches of the previous fragment of this sentence (anti-loop)

    std::vector<int> phraseStarts;
    for (const auto& ps : plan.phrases) phraseStarts.push_back(ps.startBar);
    bool pendingElision = false;
    Cadence pendingType = Cadence::None;
    for (const auto& un : plan.units) {
        Tick s = r.barTick(un.startBar), e = r.barTick(un.startBar + un.bars);
        bool cadenceHere = un.cadence != Cadence::None && !un.elided;
        Tick bodyEnd = cadenceHere ? r.barTick(un.startBar + un.bars - 1) : e;
        bool accent = std::find(phraseStarts.begin(), phraseStarts.end(), un.startBar) != phraseStarts.end();
        if (design && theme->set && un.function == Function::Continuation) {
            // sentence design: two fragments of the shared basic idea, each shifted for the chords, never a literal repeat
            const Tick half = (e - s) / 2;
            const V frag = themeFragment(half);
            lastFragment = r.placeStatement(frag, s, s + half, false, nullptr);
            lastFragment = r.placeStatement(frag, s + half, bodyEnd, false, &lastFragment);
        } else if (design && theme->set && un.function == Function::Cadential) {
            // sentence design: a third fragment replaces the approach line; a longer body keeps the approach for the rest
            const Tick half = (e - s) / 2, fragEnd = std::min(s + half, bodyEnd);
            if (fragEnd > s) lastFragment = r.placeStatement(themeFragment(half), s, fragEnd, false, lastFragment.empty() ? nullptr : &lastFragment);
            int targetPc = un.cadence == Cadence::Authentic ? in.ctx.key.tonic : dominantPc(in);
            if (bodyEnd > fragEnd) r.approach(fragEnd, bodyEnd, targetPc, un.startBar);
            lastFragment.clear();
        } else if (design && theme->set && un.material == 0) {
            // sentence design: every basic idea and repetition restates the shared basic idea
            r.placeStatement(theme->cell, s, bodyEnd, accent, nullptr);
        } else if (un.function == Function::Continuation) {
            // continuation: the first half of the basic idea (MG-223 fragmentation), stated twice, the second a step lower
            Tick half = (e - s) / 2;
            auto frag = fragmentOf(s, e);
            if (!frag) return frag.error();
            r.placeMaterial(frag.value(), 0, s, s + half, 84, false, kFragmentKey);
            r.placeMaterial(frag.value(), -1, s + half, bodyEnd, 84, false, kFragmentKey);
        } else if (un.function == Function::Cadential) {
            int targetPc = un.cadence == Cadence::Authentic ? in.ctx.key.tonic : dominantPc(in);
            if (bodyEnd > s) r.approach(s, bodyEnd, targetPc, un.startBar);
        } else if (un.material >= 0) {
            r.placeMaterial(*mats[un.material], un.transpose, s, bodyEnd, 84, accent, un.material);
        }
        if (pendingElision) {
            // the previous phrase's cadence lands on this unit's first beat; the new phrase continues after it
            Tick b = r.beatAt(un.startBar);
            std::erase_if(r.out, [&](const Note& n) { return n.start >= s && n.start < s + b; });
            r.cadenceNote(s, b, pendingType);
            pendingElision = false;
        }
        if (cadenceHere) r.cadenceNote(bodyEnd, e - bodyEnd, un.cadence);
        if (un.cadence != Cadence::None && un.elided) { pendingElision = true; pendingType = un.cadence; }
        std::stable_sort(r.out.begin(), r.out.end(), [](const Note& a, const Note& b) { return a.start < b.start; });
    }
    if (frozen)
        for (const auto& n : r.out) frozen->push_back(r.statement.count({n.start, n.pitch}) > 0);
    return r.out;
}

// ======================= catalog strategies =======================
void registerPhraseArchitectureStrategies(GeneratorRegistry& r) {
    struct Def { Structure s; const char* name; const char* desc; const char* prov; };
    const char* caplin = "Phrase typology (Caplin, Classical Form, 1998; Schoenberg, Fundamentals of Musical Composition); original implementation";
    const char* rothstein = "Phrase rhythm (Rothstein, Phrase Rhythm in Tonal Music, 1989); original implementation";
    const Def defs[] = {
        {Structure::Sentence, "Phrase: sentence", "Sentence: basic idea, exact repetition, fragmenting continuation and an authentic cadence held on the tonic.", caplin},
        {Structure::ContrastingPeriod, "Phrase: period with contrasting consequent",
         "Antecedent (basic + contrasting idea, half cadence) answered by a consequent that starts with new material and closes on an authentic cadence.", caplin},
        {Structure::CompoundPeriod, "Phrase: compound period",
         "Sixteen-bar compound period: a sentence ending on a half cadence, then the same basic idea restarting a sentence that ends on an authentic cadence.", caplin},
        {Structure::RoundedPhrase, "Phrase: rounded phrase", "Rounded a-b-a' phrase: opening idea, contrasting idea on a half cadence, return of the opening closing on the tonic (unit_bars 1 reduces it to the idea and both cadence notes).", caplin},
        {Structure::SequenceToCadence, "Phrase: sequence to cadence", "A model stated and sequenced down by one and two scale steps, then a cadential approach to an authentic cadence.", caplin},
        {Structure::AntecedentExpansion, "Phrase: expanded antecedent",
         "Antecedent expanded by an extension (the contrasting idea one step lower) before its half cadence, then a regular consequent.", rothstein},
        {Structure::Elision, "Phrase: elision", "Two phrases where the authentic cadence of the first is the first beat of the second (phrase overlap).", rothstein},
        {Structure::Truncation, "Phrase: truncation", "A four-bar antecedent answered by a consequent one bar short, its authentic cadence arriving early.", rothstein},
    };
    for (const auto& d : defs) {
        Structure s = d.s;
        addStrategy(r, makeInfo("phrase_" + structureId(s), d.name, "phrase", {TrackRole::Lead}, d.desc, d.prov, {{"unit_bars", 1, 4, 2, "bars per basic idea (plan unit)", true}, chordSnapParam()}),
                    [s](const StrategyInput& in, RandomStream& rng) -> R {
                        auto plan = makePlan(s, static_cast<int>(in.param("unit_bars")));
                        if (!plan) return plan.error();
                        const bool snap = in.param("chord_snap") >= 0.5;
                        V out;
                        std::vector<bool> frozen;
                        SentenceTheme theme;  // MG-621 amendment: one basic idea per engine call (sentence design, snap only)
                        for (int b = in.startBar; b < in.startBar + in.bars; b += plan.value().totalBars) {
                            auto part = realize(plan.value(), in, b, rng, snap ? &frozen : nullptr, snap ? &theme : nullptr);
                            if (!part) return part.error();
                            out.insert(out.end(), part.value().begin(), part.value().end());
                        }
                        // MG-673 (R6-013) position-in-form cue: at each declared cadence point inside the span, the last
                        // note starting in the cadence chord lands on the nearest register pitch with a target pitch
                        // class and is held to the chord end (no cue: unchanged).
                        if (!in.form.cadences.empty()) {
                            const auto cands = scalePitches(in);
                            for (const auto& cue : in.form.cadences) {
                                Note* last = nullptr;
                                for (auto& n : out)
                                    if (n.start >= cue.start && n.start < cue.end && (!last || n.start > last->start || (n.start == last->start && n.pitch > last->pitch))) last = &n;
                                if (!last || cue.targets.empty()) continue;
                                std::optional<int> best;
                                for (int q : cands) {
                                    if (std::find(cue.targets.begin(), cue.targets.end(), theory::pc(q)) == cue.targets.end()) continue;
                                    if (q != last->pitch && std::any_of(out.begin(), out.end(), [&](const Note& o) { return &o != last && o.start == last->start && o.pitch == q; })) continue;
                                    if (!best || std::abs(q - last->pitch) < std::abs(*best - last->pitch)) best = q;
                                }
                                if (best) last->pitch = *best;
                                if (last->end() < cue.end) last->duration = cue.end - last->start;
                            }
                        }
                        // MG-621: statements were shifted in realize (per material, or per statement in the sentence
                        // design); the note snap handles the free notes.
                        if (snap) snapStrongBeatsToChordTones(out, in.ctx, in.low, in.high, &frozen);
                        return out;
                    });
    }
}

}  // namespace mg::gen::phrase
