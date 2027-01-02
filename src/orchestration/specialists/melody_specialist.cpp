// Melody specialist role (MG-205). See include/midigenesis/orchestration/melody_specialist.h.
// Original rules: stepwise motion with gap-filled leaps (Meyer's gap-fill as read through Narmour 1990, S004, and
// Schellenberg 1997, S005), expectancy scoring via the project's MG-225 model (Huron 2006, S003; Pearce 2018, S006),
// single-apex phrase arcs and contrast by opposed contour/density/register. No corpus, melody or published weights
// are reproduced; every candidate is generated from scale degrees with a seeded deterministic stream.
#include "midigenesis/orchestration/melody_specialist.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <numeric>
#include <set>

#include "midigenesis/core/random.h"
#include "midigenesis/generators/melodic_expectation.h"
#include "midigenesis/theory/theory.h"

namespace mg::orch {

namespace {

struct Ctx {
    theory::Scale scale;
    KeySignature key;
    bool flats = false;
    int base = 60;  // tonic pitch used as degree 0
};

MelodyError bad(std::string code, std::string msg) { return MelodyError{std::move(code), std::move(msg)}; }

std::optional<MelodyError> validate(const MelodyRequest& r, int maxBars) {
    if (r.key.tonic < 0 || r.key.tonic > 11 || !theory::findScale(r.key.scale).ok()) return bad("orch.melody.bad_request", "unknown key");
    const int d = r.meterDenominator;
    if (r.meterNumerator < 1 || r.meterNumerator > 32 || !(d == 1 || d == 2 || d == 4 || d == 8 || d == 16 || d == 32))
        return bad("orch.melody.bad_request", "meter numerator must be 1..32 and denominator a power of two up to 32");
    if (r.low < 0 || r.high > 127 || r.high - r.low < 12 || r.high - r.low > 48) return bad("orch.melody.bad_request", "range must lie in 0..127 and span 12..48 semitones");
    if (r.bars < 1 || r.bars > maxBars) return bad("orch.melody.bad_request", "bars must be 1.." + std::to_string(maxBars));
    if (r.candidates < 1 || r.candidates > kMaxMelodyCandidates) return bad("orch.melody.bad_request", "candidates must be 1..16");
    return std::nullopt;
}

Ctx makeCtx(const MelodyRequest& r) {
    Ctx c;
    c.scale = theory::findScale(r.key.scale).value();
    c.key = r.key;
    c.flats = theory::keyPrefersFlats(r.key.tonic, r.key.scale);
    // degree 0 = the tonic nearest the lower third of the range
    const int target = r.low + (r.high - r.low) / 3;
    int best = r.key.tonic;
    for (int p = r.key.tonic; p <= 127; p += 12)
        if (std::abs(p - target) < std::abs(best - target)) best = p;
    c.base = best;
    return c;
}

int pitchOf(const Ctx& c, int degree) { return theory::degreeToPitch(degree, c.base, c.scale); }
std::string pitchName(const Ctx& c, int midi) { return theory::spellPitchClass(theory::pc(midi), c.flats) + std::to_string(midi / 12 - 1); }
bool inScale(const Ctx& c, int midi) { return theory::inScale(midi, c.key.tonic, c.scale); }
bool stableDegree(const Ctx& c, int midi) {
    const int d = theory::degreeOf(midi, c.key.tonic, c.scale);
    return d == 0 || d == 2 || d == 4;
}
bool isTonic(const Ctx& c, int midi) { return theory::pc(midi) == c.key.tonic; }

Rational barLength(const MelodyRequest& r) { return Rational(r.meterNumerator, r.meterDenominator); }

mgl::Duration toDuration(const Rational& q) {
    mgl::Duration d;
    d.num = q.num;
    d.den = q.den;
    return d;
}

// Beat cells (fractions of one beat) for rhythms; original small vocabulary.
const std::vector<std::vector<Rational>> kCells = {
    {Rational(1)}, {Rational(1, 2), Rational(1, 2)}, {Rational(3, 4), Rational(1, 4)}, {Rational(1, 4), Rational(1, 4), Rational(1, 2)}};

std::vector<Rational> makeRhythm(const MelodyRequest& r, RandomStream& rng, int bars, double densityBias, bool longEnding) {
    const Rational beat(1, r.meterDenominator);
    const int beats = r.meterNumerator * bars;
    std::vector<Rational> out;
    for (int b = 0; b < beats; ++b) {
        const bool last = b == beats - 1;
        if (last && longEnding) {
            out.push_back(beat);
            break;
        }
        // densityBias < 0.5 favours long cells, > 0.5 subdivided cells
        std::vector<double> w = {1.5 - densityBias, 0.5 + densityBias, 0.3 + densityBias * 0.4, 0.2 + densityBias * 0.6};
        const int cell = rng.weighted(w);
        for (const auto& f : kCells[static_cast<std::size_t>(std::max(0, cell))]) out.push_back(f * beat);
    }
    // merge a trailing short value into the previous note so phrases end on at least a half beat
    if (out.size() > 1 && out.back() < Rational(1, 2 * r.meterDenominator)) {
        Rational extra = out.back();
        out.pop_back();
        out.back() = out.back() + extra;
    }
    return out;
}

double mean(const std::vector<double>& v) { return v.empty() ? 0.0 : std::accumulate(v.begin(), v.end(), 0.0) / static_cast<double>(v.size()); }

std::vector<int> pitchesOf(const std::vector<mgl::MotifNote>& n) {
    std::vector<int> p;
    for (const auto& x : n)
        if (x.pitch) p.push_back(*x.pitch);
    return p;
}

MelodyCandidate finish(const Ctx& c, CandidateKind kind, std::vector<mgl::MotifNote> notes, std::string rationale) {
    MelodyCandidate m;
    m.kind = kind;
    m.notes = std::move(notes);
    for (const auto& n : m.notes) {
        m.pitchNames.push_back(n.pitch ? pitchName(c, *n.pitch) : std::string(mgl::kRest));
        m.rhythm.push_back(toDuration(n.length));
    }
    m.identity = mgl::motifIdentity(m.notes);
    const auto p = pitchesOf(m.notes);
    if (!p.empty()) {
        auto e = gen::expect::lineExpectancy(p);
        m.expectancy = e.size() > 1 ? mean(std::vector<double>(e.begin() + 1, e.end())) : 1.0;
        int leaps = 0, recovered = 0;
        for (std::size_t i = 1; i < p.size(); ++i) {
            const int iv = p[i] - p[i - 1];
            if (std::abs(iv) > 4) {
                ++leaps;
                if (i + 1 < p.size()) {
                    const int next = p[i + 1] - p[i];
                    if (next != 0 && std::abs(next) <= 2 && (next > 0) != (iv > 0)) ++recovered;
                }
            }
        }
        m.leapRecovery = leaps == 0 ? 1.0 : static_cast<double>(recovered) / leaps;
        const auto mx = std::max_element(p.begin(), p.end());
        m.apexIndex = static_cast<int>(mx - p.begin());
        m.range = *mx - *std::min_element(p.begin(), p.end());
        const double stable = stableDegree(c, p.back()) ? 1.0 : 0.0;
        m.score = std::round((0.5 * m.expectancy + 0.3 * m.leapRecovery + 0.2 * stable) * 10000.0) / 10000.0;
    }
    m.rationale = std::move(rationale);
    return m;
}

// Stepwise walk on scale degrees with gap-filled leaps, clamped to the range.
std::vector<int> walk(const Ctx& c, const MelodyRequest& r, RandomStream& rng, int startDegree, std::size_t count, double leapChance, int direction) {
    std::vector<int> d = {startDegree};
    int pendingFill = 0;
    for (std::size_t i = 1; i < count; ++i) {
        int step;
        if (pendingFill != 0) {
            step = pendingFill;
            pendingFill = 0;
        } else if (rng.chance(leapChance)) {
            // Two draws in one expression have no defined order in C++; the sign is drawn first, as MSVC
            // evaluated it (C53, see MAC-DET-001).
            const int sign = rng.chance(0.5) ? 1 : -1;
            step = sign * rng.range(2, 4);
            pendingFill = step > 0 ? -1 : 1;  // gap-fill: step back after a leap
        } else {
            step = direction != 0 && rng.chance(0.7) ? direction : (rng.chance(0.5) ? 1 : -1);
            if (rng.chance(0.15)) step = 0;
        }
        int next = d.back() + step;
        while (pitchOf(c, next) > r.high) next -= 1;
        while (pitchOf(c, next) < r.low) next += 1;
        d.push_back(next);
    }
    return d;
}

int nearestStableDegree(const Ctx& c, const MelodyRequest& r, int degree, bool tonicOnly) {
    for (int off : {0, -1, 1, -2, 2, -3, 3, -4, 4, -5, 5, -6, 6, -7, 7}) {
        const int d = degree + off;
        const int p = pitchOf(c, d);
        if (p < r.low || p > r.high) continue;
        if (tonicOnly ? isTonic(c, p) : stableDegree(c, p)) return d;
    }
    return degree;
}

std::vector<mgl::MotifNote> toNotes(const Ctx& c, const std::vector<int>& degrees, const std::vector<Rational>& rhythm) {
    std::vector<mgl::MotifNote> n;
    for (std::size_t i = 0; i < degrees.size() && i < rhythm.size(); ++i) n.push_back({std::clamp(pitchOf(c, degrees[i]), 0, 127), rhythm[i]});
    return n;
}

void rank(std::vector<MelodyCandidate>& v, std::size_t keep, const std::string& prefix) {
    std::stable_sort(v.begin(), v.end(), [](const MelodyCandidate& a, const MelodyCandidate& b) { return a.score > b.score; });
    std::vector<MelodyCandidate> out;
    std::set<std::string> seen;
    for (auto& m : v) {
        if (!seen.insert(m.identity).second) continue;
        out.push_back(std::move(m));
        if (out.size() == keep) break;
    }
    for (std::size_t i = 0; i < out.size(); ++i)
        if (out[i].source == "offline") out[i].id = prefix + "-" + std::to_string(i + 1);
        else out[i].id = prefix + "-" + out[i].source + "-" + std::to_string(i + 1);
    v = std::move(out);
}

// Optional provider hooks: scale-degree cells, validated and scored like offline candidates.
void providerHooks(const Ctx& c, const MelodyRequest& r, const RoleContext& ctx, MelodyResult& res, std::vector<MelodyCandidate>& pool) {
    if (!ctx.provider) return;
    // MG-625: the kit melody prompt (catalogue melody.hooks v2) with the chord on every beat (lab K5).
    const std::string slots = r.chords.empty() ? std::string("not given (put stable scale degrees on strong beats)\n")
                                               : formatChordSlots(r.chords, r.meterNumerator, c.flats);
    auto user = renderPromptById("melody.hooks.user", 2,
                             {{"KEY", theory::spellPitchClass(r.key.tonic, c.flats) + " " + r.key.scale},
                              {"METER", std::to_string(r.meterNumerator) + "/" + std::to_string(r.meterDenominator)},
                              {"BARS", std::to_string(r.bars)},
                              {"COUNT", std::to_string(std::min<std::size_t>(r.candidates, 4))},
                              {"RANGE", "-7..14 (0 = tonic)"},
                              {"CHORD_SLOTS", slots}});
    ai::StructuredRequest req;
    req.model = ctx.model;
    const auto system = requirePrompt("melody.hooks.system", 2);  // MG-1018 strict lookup
    req.system = system.ok() ? system.value()->text : std::string();
    req.turns = {{"user", user.ok() ? user.value() : std::string()}};
    req.maxTokens = ctx.budget.roleOutputLimit > 0 ? ctx.budget.maxOutputTokens : std::min(ctx.budget.maxOutputTokens, 600);  // MG-1313: a saved role limit replaces the default
    const ProviderAnswer ans = askProvider(*ctx.provider, std::move(req), ctx.budget, res.provenance, ctx.tools.get());
    auto fallback = [&](std::string why) {
        res.provenance.source = ProvenanceSource::Offline;
        res.provenance.fallbackReason = std::move(why);
    };
    if (!ans.ok) return fallback(ans.failure);
    const Json& hooks = ans.data["hooks"];
    if (!hooks.isArray() || hooks.size() == 0 || hooks.size() > 4) return fallback("hooks must be an array of 1..4 entries");
    const Rational total = barLength(r) * Rational(r.bars);
    std::vector<MelodyCandidate> got;
    for (const auto& h : hooks.asArray()) {
        const Json& dg = h["degrees"];
        const Json& rh = h["rhythm"];
        if (!dg.isArray() || !rh.isArray() || dg.size() != rh.size() || dg.size() < 2 || dg.size() > 32) return fallback("each hook needs 2..32 degrees with one value each");
        std::vector<int> degrees;
        std::vector<Rational> rhythm;
        Rational sum(0);
        for (std::size_t i = 0; i < dg.size(); ++i) {
            const Json& x = dg.asArray()[i];
            if (!x.isInt() || x.asInt() < -7 || x.asInt() > 14) return fallback("degrees must be integers in -7..14");
            const Json& y = rh.asArray()[i];
            if (!y.isString()) return fallback("rhythm values must be strings");
            auto dur = mgl::Duration::parse(y.asString());
            if (!dur.ok() || !(Rational(0) < dur.value().value())) return fallback("invalid rhythm value");
            degrees.push_back(static_cast<int>(x.asInt()));
            rhythm.push_back(dur.value().value());
            sum = sum + rhythm.back();
        }
        if (!(sum == total)) return fallback("hook length does not fill the requested bars");
        auto notes = toNotes(c, degrees, rhythm);
        for (const auto& n : notes)
            if (*n.pitch < r.low || *n.pitch > r.high) return fallback("hook leaves the requested range");
        // MG-625: with chords given, strong-beat onsets must be chord tones (lab K5 guard).
        if (!r.chords.empty()) {
            const Rational beat(1, r.meterDenominator);
            const Rational bar = barLength(r);
            Rational pos(0);
            int strong = 0, fit = 0;
            for (const auto& n : notes) {
                Rational inBar = pos;
                int barIndex = 0;
                while (!(inBar < bar)) {
                    inBar = inBar - bar;
                    ++barIndex;
                }
                const Rational beats = inBar / beat;
                if (beats.den == 1) {
                    const int beatNo = static_cast<int>(beats.num) + 1;
                    if (isStrongBeat(beatNo, r.meterNumerator)) {
                        for (const auto& s : r.chords) {
                            if (s.bar != barIndex + 1 || s.beat != beatNo) continue;
                            ++strong;
                            fit += std::find(s.pitchClasses.begin(), s.pitchClasses.end(), *n.pitch % 12) != s.pitchClasses.end() ? 1 : 0;
                        }
                    }
                }
                pos = pos + n.length;
            }
            if (strong > 0 && static_cast<double>(fit) / strong < kMinHookStrongBeatChordTones)
                return fallback("hook misses chord tones on strong beats (strong-beat chord tones " + std::to_string(fit) + " of " +
                                std::to_string(strong) + ", needs >= 0.9)");
        }
        auto m = finish(c, CandidateKind::Hook, std::move(notes), "hook proposed by " + res.provenance.label());
        m.source = provenanceSourceName(res.provenance.source);
        got.push_back(std::move(m));
    }
    for (auto& m : got) pool.push_back(std::move(m));
}

}  // namespace

std::string candidateKindName(CandidateKind k) {
    switch (k) {
        case CandidateKind::Hook: return "hook";
        case CandidateKind::PhraseArc: return "phrase_arc";
        case CandidateKind::Contrast: return "contrast";
        case CandidateKind::Revision: return "revision";
    }
    return "hook";
}

MelodyResult generateHooks(const MelodyRequest& req, const RoleContext& ctx) {
    MelodyResult res;
    res.provenance.role = kMelodySpecialistRole;
    if (auto e = validate(req, 2)) {
        res.error = *e;
        return res;
    }
    const Ctx c = makeCtx(req);
    std::vector<MelodyCandidate> pool;
    RandomStream root(ctx.seed);
    for (std::size_t a = 0; a < req.candidates * 4; ++a) {
        RandomStream rng = root.substream("hook-" + std::to_string(a));
        auto rhythm = makeRhythm(req, rng, req.bars, 0.55, true);
        const int start = std::vector<int>{0, 2, 4}[static_cast<std::size_t>(rng.below(3))];
        auto degrees = walk(c, req, rng, start, rhythm.size(), 0.2, 0);
        degrees.back() = nearestStableDegree(c, req, degrees.back(), false);
        pool.push_back(finish(c, CandidateKind::Hook, toNotes(c, degrees, rhythm), "stepwise hook with gap-filled leaps, stable ending"));
    }
    // provider candidates (validated) are kept alongside the best offline ones, then everything is ranked by score
    std::vector<MelodyCandidate> extra;
    providerHooks(c, req, ctx, res, extra);
    const std::size_t reserved = std::min(extra.size(), req.candidates - 1);
    rank(pool, req.candidates - reserved, "hook");
    for (std::size_t i = 0; i < reserved; ++i) pool.push_back(std::move(extra[i]));
    rank(pool, req.candidates, "hook");
    res.candidates = std::move(pool);
    return res;
}

MelodyResult generatePhraseArcs(const MelodyRequest& req, const RoleContext& ctx) {
    MelodyResult res;
    res.provenance.role = kMelodySpecialistRole;
    if (auto e = validate(req, 4)) {
        res.error = *e;
        return res;
    }
    if (req.bars < 2) {
        res.error = bad("orch.melody.bad_request", "a phrase arc needs 2..4 bars");
        return res;
    }
    const Ctx c = makeCtx(req);
    std::vector<MelodyCandidate> pool;
    RandomStream root(ctx.seed);
    for (std::size_t a = 0; a < req.candidates * 6; ++a) {
        RandomStream rng = root.substream("arc-" + std::to_string(a));
        auto rhythm = makeRhythm(req, rng, req.bars, 0.45, true);
        const std::size_t n = rhythm.size();
        if (n < 5) continue;
        const std::size_t apex = static_cast<std::size_t>(std::lround((0.6 + 0.15 * rng.uniform()) * static_cast<double>(n - 1)));
        if (apex < 1 || apex >= n - 1) continue;
        // final degree: the tonic of degree 0, or an octave above when degree 0 is below the range
        const int finalDegree = pitchOf(c, 0) >= req.low ? 0 : 7;
        std::vector<int> d(n);
        d[0] = finalDegree + std::vector<int>{0, 2}[static_cast<std::size_t>(rng.below(2))];
        int top = d[0] + rng.range(4, 7);
        while (pitchOf(c, top) > req.high && top > d[0] + 1) --top;
        if (top <= d[0] || top <= finalDegree) continue;
        // ascent: interpolated degrees strictly below the apex (with a small random lag), then the apex
        for (std::size_t i = 1; i < apex; ++i) {
            const int lin = d[0] + static_cast<int>((top - d[0]) * static_cast<int>(i) / static_cast<int>(apex));
            d[i] = std::clamp(lin - (rng.chance(0.3) ? 1 : 0), d[i - 1] - 1, top - 1);
        }
        d[apex] = top;
        // descent: interpolated degrees strictly below the apex, ending on the tonic
        const int tail = static_cast<int>(n - 1 - apex);
        for (std::size_t i = apex + 1; i < n; ++i) {
            const int k = static_cast<int>(i - apex);
            const int fall = ((top - finalDegree) * k + tail - 1) / tail;  // ceil
            d[i] = top - fall;
        }
        auto notes = toNotes(c, d, rhythm);
        // a single apex: the highest pitch occurs exactly once
        const auto p = pitchesOf(notes);
        const int mx = *std::max_element(p.begin(), p.end());
        if (std::count(p.begin(), p.end(), mx) != 1 || !isTonic(c, p.back())) continue;
        bool inRange = std::all_of(p.begin(), p.end(), [&](int x) { return x >= req.low && x <= req.high; });
        if (!inRange) continue;
        pool.push_back(finish(c, CandidateKind::PhraseArc, std::move(notes), "phrase arc: stepwise ascent to a single apex, descent to the tonic"));
    }
    if (pool.empty()) {
        res.error = bad("orch.melody.infeasible", "no phrase arc fits the range and meter");
        return res;
    }
    rank(pool, req.candidates, "arc");
    res.candidates = std::move(pool);
    return res;
}

MelodyResult generateContrasts(const std::vector<mgl::MotifNote>& theme, const MelodyRequest& req, const RoleContext& ctx) {
    MelodyResult res;
    res.provenance.role = kMelodySpecialistRole;
    if (auto e = validate(req, 4)) {
        res.error = *e;
        return res;
    }
    const auto tp = pitchesOf(theme);
    if (tp.size() < 2) {
        res.error = bad("orch.melody.bad_theme", "the theme needs at least two pitched notes");
        return res;
    }
    const Ctx c = makeCtx(req);
    Rational themeLen(0);
    for (const auto& n : theme) themeLen = themeLen + n.length;
    const double themeDensity = static_cast<double>(theme.size()) / themeLen.toDouble();
    const double themeCentre = mean(std::vector<double>(tp.begin(), tp.end()));
    const int themeDir = tp.back() > tp.front() ? 1 : (tp.back() < tp.front() ? -1 : 0);
    const int dir = themeDir >= 0 ? -1 : 1;
    const bool themeDense = themeDensity / req.meterDenominator > 1.0;  // more than one note per beat
    std::vector<MelodyCandidate> pool;
    RandomStream root(ctx.seed);
    const Rational total = themeLen;
    for (std::size_t a = 0; a < req.candidates * 8; ++a) {
        RandomStream rng = root.substream("contrast-" + std::to_string(a));
        // rhythm: long values against a dense theme, subdivided values against a sparse one, same total length
        const Rational beat(1, req.meterDenominator);
        std::vector<Rational> rhythm;
        Rational sum(0);
        while (sum < total) {
            Rational v = themeDense ? (rng.chance(0.5) ? beat * Rational(2) : beat) : (rng.chance(0.7) ? beat * Rational(1, 2) : beat * Rational(1, 4));
            if (total < sum + v) v = total - sum;
            rhythm.push_back(v);
            sum = sum + v;
        }
        // register: centre at least 3 semitones away from the theme's
        const int startPitchTarget = static_cast<int>(themeCentre) + (dir < 0 ? 5 + rng.range(0, 3) : -5 - rng.range(0, 3));
        int startDeg = 0;
        for (int dgr = -14; dgr <= 21; ++dgr)
            if (std::abs(pitchOf(c, dgr) - startPitchTarget) < std::abs(pitchOf(c, startDeg) - startPitchTarget)) startDeg = dgr;
        auto degrees = walk(c, req, rng, startDeg, rhythm.size(), 0.1, dir);
        auto notes = toNotes(c, degrees, rhythm);
        auto m = finish(c, CandidateKind::Contrast, std::move(notes), "contrasting theme: opposite contour, different density and register");
        const auto p = pitchesOf(m.notes);
        const double centre = mean(std::vector<double>(p.begin(), p.end()));
        const double density = static_cast<double>(m.notes.size()) / total.toDouble();
        const bool densityOk = density >= 1.5 * themeDensity || density <= themeDensity / 1.5;
        if (contourCorrelation(theme, m.notes) <= 0.0 && std::abs(centre - themeCentre) >= 3.0 && densityOk) pool.push_back(std::move(m));
    }
    if (pool.empty()) {
        res.error = bad("orch.melody.infeasible", "no contrasting theme fits the range");
        return res;
    }
    rank(pool, req.candidates, "contrast");
    res.candidates = std::move(pool);
    return res;
}

bool headPreserved(const std::vector<mgl::MotifNote>& a, const std::vector<mgl::MotifNote>& b, std::size_t k) {
    if (a.size() < k || b.size() < k) return false;
    for (std::size_t i = 0; i < k; ++i) {
        if (!(a[i].length == b[i].length) || a[i].pitch.has_value() != b[i].pitch.has_value()) return false;
        if (i > 0 && a[i].pitch && a[i - 1].pitch && b[i - 1].pitch && (*a[i].pitch - *a[i - 1].pitch) != (*b[i].pitch - *b[i - 1].pitch)) return false;
    }
    return true;
}

bool lockedPreserved(const std::vector<mgl::MotifNote>& a, const std::vector<mgl::MotifNote>& b, const std::vector<std::size_t>& positions) {
    for (auto p : positions)
        if (p >= a.size() || p >= b.size() || !(a[p] == b[p])) return false;
    return true;
}

double contourCorrelation(const std::vector<mgl::MotifNote>& a, const std::vector<mgl::MotifNote>& b) {
    auto dirs = [](const std::vector<mgl::MotifNote>& n) {
        std::vector<int> p;
        for (const auto& x : n)
            if (x.pitch) p.push_back(*x.pitch);
        std::vector<double> d;
        for (std::size_t i = 1; i < p.size(); ++i) d.push_back(p[i] > p[i - 1] ? 1.0 : (p[i] < p[i - 1] ? -1.0 : 0.0));
        return d;
    };
    const auto da = dirs(a), db = dirs(b);
    if (da.empty() || db.empty()) return 0.0;
    // resample both direction sequences to the longer length and average the products
    const std::size_t len = std::max(da.size(), db.size());
    double s = 0;
    for (std::size_t i = 0; i < len; ++i) s += da[i * da.size() / len] * db[i * db.size() / len];
    return s / static_cast<double>(len);
}

MelodyResult reviseTheme(const std::vector<mgl::MotifNote>& theme, const RevisionConstraints& rc, const MelodyRequest& req, const RoleContext& ctx) {
    MelodyResult res;
    res.provenance.role = kMelodySpecialistRole;
    if (auto e = validate(req, 4)) {
        res.error = *e;
        return res;
    }
    auto infeasible = [&](std::string why) {
        res.error = bad("orch.melody.infeasible", std::move(why));
        return res;
    };
    if (theme.empty()) return infeasible("the theme has no notes");
    if (rc.maxLeap < 3 || rc.maxLeap > 24 || rc.raiseApexBy < 0 || rc.raiseApexBy > 4 || rc.preserveHead > theme.size()) {
        res.error = bad("orch.melody.bad_request", "maxLeap 3..24, raiseApexBy 0..4 and preserveHead <= theme length");
        return res;
    }
    for (auto p : rc.lockedPositions)
        if (p >= theme.size()) {
            res.error = bad("orch.melody.bad_request", "locked position " + std::to_string(p) + " is outside the theme");
            return res;
        }
    const Ctx c = makeCtx(req);
    const std::size_t n = theme.size();
    std::vector<bool> fixed(n, false);
    for (std::size_t i = 0; i < rc.preserveHead; ++i) fixed[i] = true;
    for (auto p : rc.lockedPositions) fixed[p] = true;
    for (std::size_t i = 0; i < n; ++i)
        if (!theme[i].pitch) fixed[i] = true;  // rests stay rests
    // static feasibility
    std::optional<std::size_t> lastPitched;
    for (std::size_t i = n; i-- > 0;)
        if (theme[i].pitch) { lastPitched = i; break; }
    if (rc.endOnTonic && lastPitched && fixed[*lastPitched] && !isTonic(c, *theme[*lastPitched].pitch))
        return infeasible("the last note is locked or part of the preserved head and is not the tonic");
    for (std::size_t i = 1; i < n; ++i)
        if (fixed[i] && fixed[i - 1] && theme[i].pitch && theme[i - 1].pitch && std::abs(*theme[i].pitch - *theme[i - 1].pitch) > rc.maxLeap)
            return infeasible("locked or preserved notes " + std::to_string(i - 1) + " and " + std::to_string(i) + " already leap more than " +
                              std::to_string(rc.maxLeap) + " semitones");
    if (rc.raiseApexBy > 0 && std::none_of(fixed.begin(), fixed.end(), [](bool f) { return !f; })) return infeasible("every note is locked or preserved; the apex cannot be raised");

    const auto orig = pitchesOf(theme);
    const int origMax = *std::max_element(orig.begin(), orig.end());
    std::vector<MelodyCandidate> pool;
    RandomStream root(ctx.seed);
    for (std::size_t a = 0; a < req.candidates * 8; ++a) {
        RandomStream rng = root.substream("revise-" + std::to_string(a));
        std::vector<mgl::MotifNote> v = theme;
        // 1. variation of free notes by one scale step (keeps the motif recognisable)
        for (std::size_t i = 0; i < n; ++i) {
            if (fixed[i] || !rng.chance(0.35)) continue;
            int p = theory::snapToScale(*v[i].pitch, c.key.tonic, c.scale);
            const int d = theory::degreeOf(p, c.key.tonic, c.scale);
            if (d >= 0) {
                const int up = theory::degreeToPitch(d + (rng.chance(0.5) ? 1 : -1), p - c.scale.intervals[static_cast<std::size_t>(d)], c.scale);
                p = up;
            }
            v[i].pitch = std::clamp(p, req.low, req.high);
        }
        // 2. free notes snapped to the scale and range
        for (std::size_t i = 0; i < n; ++i)
            if (!fixed[i]) v[i].pitch = std::clamp(theory::snapToScale(*v[i].pitch, c.key.tonic, c.scale), req.low, req.high);
        // 3. raise the apex: highest free note up by scale steps, above every fixed note
        if (rc.raiseApexBy > 0) {
            std::size_t best = n;
            for (std::size_t i = 0; i < n; ++i)
                if (!fixed[i] && (best == n || *v[i].pitch > *v[best].pitch)) best = i;
            int p = *theme[best].pitch;
            p = theory::snapToScale(std::max(p, origMax), c.key.tonic, c.scale);
            for (int s = 0; s < rc.raiseApexBy; ++s) {
                int q = p + 1;
                while (!inScale(c, q)) ++q;
                p = q;
            }
            if (p > req.high) continue;
            v[best].pitch = p;
        }
        // 4. end on the tonic
        if (rc.endOnTonic && lastPitched && !fixed[*lastPitched]) {
            const int p = *v[*lastPitched].pitch;
            int best = -1;
            for (int q = req.low; q <= req.high; ++q)
                if (isTonic(c, q) && (best < 0 || std::abs(q - p) < std::abs(best - p))) best = q;
            if (best < 0) continue;
            v[*lastPitched].pitch = best;
        }
        // 5. smooth leaps above the limit by moving free notes by octaves or towards their neighbour
        for (int pass = 0; pass < 3; ++pass)
            for (std::size_t i = 1; i < n; ++i) {
                if (!v[i].pitch || !v[i - 1].pitch) continue;
                const int iv = *v[i].pitch - *v[i - 1].pitch;
                if (std::abs(iv) <= rc.maxLeap) continue;
                const std::size_t j = !fixed[i] ? i : i - 1;
                if (fixed[j] || (rc.raiseApexBy > 0 && *v[j].pitch > origMax)) continue;
                const int other = j == i ? *v[i - 1].pitch : *v[i].pitch;
                int p = *v[j].pitch;
                while (std::abs(p - other) > rc.maxLeap) p += p > other ? -1 : 1;
                p = theory::snapToScale(p, c.key.tonic, c.scale);
                v[j].pitch = std::clamp(p, req.low, req.high);
            }
        // verification of every constraint
        bool ok = lockedPreserved(theme, v, rc.lockedPositions) && headPreserved(theme, v, rc.preserveHead);
        for (std::size_t i = 0; i < n && ok; ++i) {
            if (!(v[i].length == theme[i].length)) ok = false;
            if (!fixed[i] && v[i].pitch && (!inScale(c, *v[i].pitch) || *v[i].pitch < req.low || *v[i].pitch > req.high)) ok = false;
            if (i > 0 && v[i].pitch && v[i - 1].pitch && std::abs(*v[i].pitch - *v[i - 1].pitch) > rc.maxLeap) ok = false;
        }
        if (ok && rc.endOnTonic && lastPitched) ok = isTonic(c, *v[*lastPitched].pitch);
        if (ok && rc.raiseApexBy > 0) {
            const auto vp = pitchesOf(v);
            ok = *std::max_element(vp.begin(), vp.end()) > origMax;
        }
        if (!ok || mgl::motifIdentity(v) == mgl::motifIdentity(theme)) continue;
        std::string why = "revision keeping " + std::to_string(rc.lockedPositions.size()) + " locked notes and a " + std::to_string(rc.preserveHead) + "-note head";
        if (rc.endOnTonic) why += ", ending on the tonic";
        if (rc.raiseApexBy > 0) why += ", apex raised";
        why += ", leaps <= " + std::to_string(rc.maxLeap);
        pool.push_back(finish(c, CandidateKind::Revision, std::move(v), why));
    }
    if (pool.empty()) return infeasible("no revision satisfies every constraint within the range");
    rank(pool, req.candidates, "revision");
    res.candidates = std::move(pool);
    return res;
}

std::optional<std::vector<mgl::MotifNote>> themeNotes(const Snapshot& snapshot, const std::string& name) {
    for (const auto& m : snapshot.motifs)
        if (m.name == name) return m.notes;
    return std::nullopt;
}

ChangeRequest melodyProposal(const Snapshot& snapshot, const std::string& themeName, const MelodyCandidate& candidate) {
    ChangeRequest r = requestOn(snapshot, kMelodySpecialistRole, ChangeKind::Transaction);
    mgl::TxOp op;
    op.kind = mgl::TxOpKind::ReplaceMotif;
    op.theme = themeName;
    op.motif = candidate.pitchNames;
    op.rhythm = candidate.rhythm;
    r.transaction.ops.push_back(op);
    std::string why = "melody specialist: replace theme " + themeName + " with " + candidate.id + " (" + candidateKindName(candidate.kind) + ", " +
                      candidate.identity + "): " + candidate.rationale;
    if (why.size() > 2000) why.resize(2000);
    r.rationale = why;
    return r;
}

}  // namespace mg::orch
