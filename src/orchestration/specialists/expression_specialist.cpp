// Expression specialist role (MG-212). See include/midigenesis/orchestration/expression_specialist.h.
// The shapes follow the rule-based view of performance expression (S026, KTH rule system: phrase arches, final
// ritardando, metrical accents; S027, Todd: dynamics follow phrase structure); all constants are original and no
// perceptual claim is made. The metric weights (3/2/1/0) match the MG-248 expression strategies; those strategies draw
// their own base line, so they are not used to shape existing notes. Changes are applied as MG-155 exact note
// directives in a plan revision (MG-202), never by randomisation: no seed is used.
#include "midigenesis/orchestration/expression_specialist.h"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <set>

#include "midigenesis/mgl/patch.h"
#include "midigenesis/mgl/timeline.h"
#include "midigenesis/orchestration/orchestrator.h"
#include "midigenesis/core/portable_math.h"  // MG-1246
#include "specialist_util.h"

namespace mg::orch {

namespace {

constexpr double kPi = 3.14159265358979323846;

double round4(double x) { return std::round(x * 10000.0) / 10000.0; }

std::string fmt2(double x) {
    std::string s = std::to_string(std::round(x * 100.0) / 100.0);
    return s.substr(0, s.find('.') + 3);
}

bool isRhythm(const Track& t) { return t.role == TrackRole::Drums || t.role == TrackRole::Percussion || t.channel == kPercussionChannel; }

std::string articulationWord(Articulation a) {
    static const char* names[] = {"normal", "staccato", "legato", "accent", "tenuto", "marcato"};
    return names[static_cast<int>(a)];
}

std::string pitchName(int p) {
    static const char* names[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    return std::string(names[p % 12]) + std::to_string(p / 12 - 1);
}

// Exact note value for `ticks` at `ppq` (power-of-two denominators, else a tuplet), as the MGL decompiler encodes it.
std::optional<mgl::Duration> encodeDuration(Tick ticks, int ppq) {
    if (ticks <= 0) return std::nullopt;
    std::int64_t p = ticks, q = 4LL * ppq;
    const std::int64_t g = std::gcd(p, q);
    p /= g;
    q /= g;
    std::int64_t pow2 = 1;
    while (q % 2 == 0) {
        q /= 2;
        pow2 *= 2;
    }
    mgl::Duration d;
    d.num = p;
    if (q == 1) {
        d.den = pow2;
    } else {
        std::int64_t normal = 1;
        while (normal * 2 < q) normal *= 2;
        d.den = pow2 * normal;
        while (d.num % 2 == 0 && d.den % 2 == 0) {
            d.num /= 2;
            d.den /= 2;
        }
        d.tupletActual = static_cast<int>(q);
        d.tupletNormal = static_cast<int>(normal);
    }
    const Rational v = d.value();
    if (Rational(v.num * 4LL * ppq, v.den) == Rational(ticks, 1)) return d;
    return std::nullopt;
}

bool noteLess(const Note& a, const Note& b) {
    if (a.start != b.start) return a.start < b.start;
    if (a.pitch != b.pitch) return a.pitch < b.pitch;
    return a.duration < b.duration;
}

bool sameContent(const Note& a, const Note& b) {
    return a.start == b.start && a.duration == b.duration && a.pitch == b.pitch && a.velocity == b.velocity && a.articulation == b.articulation;
}

// Reversal ratio and the index of the first reversal (spec Clarifications).
std::pair<double, int> reversals(const std::vector<double>& r, double step) {
    if (r.size() < 3) return {0.0, -1};
    int n = 0, first = -1;
    for (std::size_t i = 1; i + 1 < r.size(); ++i) {
        const double a = r[i] - r[i - 1], b = r[i + 1] - r[i];
        if (a * b < 0 && std::abs(a) >= step && std::abs(b) >= step) {
            if (first < 0) first = static_cast<int>(i);
            ++n;
        }
    }
    return {static_cast<double>(n) / static_cast<double>(r.size() - 2), first};
}

struct Measured {
    ExprProfile profile;
    std::vector<Tick> onsets;
    int firstVelocityReversal = -1, firstTimingReversal = -1;
    Tick firstClipped = -1;
};

// Profile of the notes of `notes` starting in [s0, s1).
Measured measure(const Composition& c, const std::vector<Note>& notes, Tick s0, Tick s1) {
    Measured m;
    std::map<Tick, std::vector<const Note*>> on;
    for (const auto& n : notes)
        if (n.start >= s0 && n.start < s1) on[n.start].push_back(&n);
    ExprProfile& p = m.profile;
    p.onsets = static_cast<int>(on.size());
    if (on.empty()) return m;
    double sum = 0;
    int count = 0;
    p.minVelocity = 127;
    p.maxVelocity = 1;
    std::vector<std::pair<Tick, double>> ov;
    for (const auto& [t, ns] : on) {
        double s = 0;
        for (const Note* n : ns) {
            s += n->velocity;
            sum += n->velocity;
            ++count;
            p.minVelocity = std::min(p.minVelocity, n->velocity);
            p.maxVelocity = std::max(p.maxVelocity, n->velocity);
            if (n->velocity == 1 || n->velocity == 127) {
                ++p.clipped;
                if (m.firstClipped < 0) m.firstClipped = n->start;
            }
            ++p.articulations[articulationWord(n->articulation)];
        }
        ov.push_back({t, std::round(s / static_cast<double>(ns.size()))});
        m.onsets.push_back(t);
    }
    p.meanVelocity = round4(sum / count);
    std::map<int, std::pair<double, int>> group;
    for (const auto& [t, v] : ov) {
        auto& g = group[expressionWeight(c, t)];
        g.first += v;
        g.second += 1;
    }
    std::vector<double> rv, rt;
    const int ppq = c.timeMap.ppq();
    const Tick grid = std::max(1, ppq / 4);
    for (const auto& [t, v] : ov) {
        const auto& g = group[expressionWeight(c, t)];
        rv.push_back(v - g.first / g.second);
        const Tick in = c.timeMap.tickToBar(t).tickInBar % grid;
        rt.push_back(static_cast<double>(in * 2 <= grid ? in : in - grid));
    }
    const auto [vj, vi] = reversals(rv, kExprVelocityStep);
    const auto [tj, ti] = reversals(rt, std::max(2.0, ppq / 48.0));
    p.velocityJitter = round4(vj);
    p.timingJitter = round4(tj);
    m.firstVelocityReversal = vi;
    m.firstTimingReversal = ti;
    return m;
}

ExprError bad(std::string code, std::string message) { return ExprError{std::move(code), std::move(message)}; }

int shapeOffset(ExprShape s, double x, int w, int depth) {
    double v = 0;
    switch (s) {
        case ExprShape::PhraseArch: v = depth / 2.0 * (2.0 * pmath::sin(kPi * x) - 1.0); break;
        case ExprShape::Crescendo: v = depth * (x - 0.5); break;
        case ExprShape::Diminuendo: v = depth * (0.5 - x); break;
        case ExprShape::MetricAccent: v = depth * (w / 3.0 - 0.5); break;
        default: return 0;
    }
    const int bound = depth / 2;
    return std::clamp(static_cast<int>(std::lround(v)), -bound, bound);
}

bool isVelocityShape(ExprShape s) { return s == ExprShape::PhraseArch || s == ExprShape::Crescendo || s == ExprShape::Diminuendo || s == ExprShape::MetricAccent; }

}  // namespace

std::string exprShapeName(ExprShape s) {
    switch (s) {
        case ExprShape::PhraseArch: return "phrase_arch";
        case ExprShape::Crescendo: return "crescendo";
        case ExprShape::Diminuendo: return "diminuendo";
        case ExprShape::MetricAccent: return "metric_accent";
        case ExprShape::CadenceRitardando: return "cadence_ritardando";
        case ExprShape::ArticulationContrast: return "articulation_contrast";
    }
    return "phrase_arch";
}

const std::vector<ExprShape>& allExprShapes() {
    static const std::vector<ExprShape> v = {ExprShape::PhraseArch, ExprShape::Crescendo, ExprShape::Diminuendo,
                                             ExprShape::MetricAccent, ExprShape::CadenceRitardando, ExprShape::ArticulationContrast};
    return v;
}

std::optional<ExprShape> exprShapeFromName(const std::string& name) {
    for (auto s : allExprShapes())
        if (exprShapeName(s) == name) return s;
    return std::nullopt;
}

int expressionWeight(const Composition& c, Tick t) {
    const auto pos = c.timeMap.tickToBar(t);
    if (pos.tickInBar == 0) return 3;
    const auto m = c.timeMap.meterAtBar(pos.bar);
    if (m.numerator >= 4 && m.numerator % 2 == 0 && pos.tickInBar * 2 == c.timeMap.ticksPerBar(pos.bar)) return 2;
    const Tick beat = c.timeMap.ticksPerBeat(pos.bar);
    return beat > 0 && pos.tickInBar % beat == 0 ? 1 : 0;
}

ExprReview analyseExpression(const Snapshot& snapshot, const ExprOptions& options, const RoleContext& ctx) {
    ExprReview rv;
    rv.provenance.role = kExpressionSpecialistRole;
    const Composition& c = snapshot.project.score;
    if (!options.track.empty() && !detail::trackByName(c, options.track)) {
        rv.error = "orch.expr.bad_request";
        rv.summary = "no track '" + options.track + "'";
        return rv;
    }
    std::vector<const Track*> tracks;
    for (const auto& t : c.tracks)
        if (!isRhythm(t) && !t.notes.empty() && (options.track.empty() || t.name == options.track)) tracks.push_back(&t);
    if (tracks.empty()) {
        rv.error = "orch.expr.no_tracks";
        rv.summary = "No pitched track to profile.";
        return rv;
    }
    for (const auto& s : c.sections) {
        const Tick s0 = c.timeMap.barToTick(s.startBar), s1 = c.timeMap.barToTick(s.startBar + s.bars);
        for (const Track* t : tracks) {
            auto m = measure(c, t->notes, s0, s1);
            if (m.profile.onsets == 0) continue;
            m.profile.track = t->name;
            m.profile.section = s.label;
            m.profile.firstBar = s.startBar + 1;
            auto add = [&](std::string code, FindingSeverity sev, Tick tick, std::string text) {
                ExprFinding f;
                f.code = std::move(code);
                f.severity = sev;
                f.bar = detail::barOf(c, tick);
                f.section = s.label;
                f.track = t->name;
                f.tick = tick;
                f.explanation = "Bar " + std::to_string(f.bar) + " (" + s.label + "), " + t->name + ": " + text;
                rv.findings.push_back(std::move(f));
            };
            const auto& p = m.profile;
            if (p.onsets >= kExprMinOnsets && p.velocityJitter >= kExprJitterLimit)
                add("expr.velocity_jitter", FindingSeverity::Warning, m.onsets[static_cast<std::size_t>(std::max(0, m.firstVelocityReversal))],
                    "velocities zig-zag beyond the metric accent pattern at " + fmt2(p.velocityJitter) + " of the onsets (arbitrary jitter).");
            if (p.onsets >= kExprMinOnsets && p.timingJitter >= kExprJitterLimit)
                add("expr.timing_jitter", FindingSeverity::Warning, m.onsets[static_cast<std::size_t>(std::max(0, m.firstTimingReversal))],
                    "onsets alternate early and late around the sixteenth grid at " + fmt2(p.timingJitter) + " of the onsets.");
            if (p.onsets >= kExprMinOnsets && p.maxVelocity - p.minVelocity < kExprFlatRange)
                add("expr.flat_dynamics", FindingSeverity::Info, m.onsets.front(),
                    "velocities only span " + std::to_string(p.minVelocity) + ".." + std::to_string(p.maxVelocity) + " over " + std::to_string(p.onsets) + " onsets.");
            if (p.clipped > 0)
                add("expr.clipped", FindingSeverity::Warning, m.firstClipped, std::to_string(p.clipped) + " notes sit at the MIDI velocity limit (1 or 127).");
            rv.profiles.push_back(m.profile);
        }
    }
    std::stable_sort(rv.findings.begin(), rv.findings.end(), [](const ExprFinding& a, const ExprFinding& b) {
        if (a.bar != b.bar) return a.bar < b.bar;
        if (a.track != b.track) return a.track < b.track;
        return a.code < b.code;
    });
    if (rv.findings.size() > options.maxFindings) {
        rv.findings.resize(options.maxFindings);
        rv.truncated = true;
    }
    int warnings = 0;
    for (const auto& f : rv.findings) warnings += f.severity == FindingSeverity::Info ? 0 : 1;
    rv.summary = "Profiled " + std::to_string(rv.profiles.size()) + " track sections: " +
                 (warnings == 0 ? std::string("no arbitrary jitter or clipping") : std::to_string(warnings) + " warnings") + ".";
    if (ctx.provider) {
        Json brief = Json::object();
        brief["summary"] = rv.summary;
        Json fs = Json::array();
        for (std::size_t i = 0; i < rv.findings.size() && i < 40; ++i) {
            Json o = Json::object();
            o["code"] = rv.findings[i].code;
            o["bar"] = rv.findings[i].bar;
            o["track"] = rv.findings[i].track;
            fs.push(o);
        }
        brief["findings"] = fs;
        rv.commentary = detail::providerCommentary(ctx, "expression specialist", brief, rv.provenance);
    }
    return rv;
}

Json expressionReviewToJson(const ExprReview& r) {
    Json j = Json::object();
    j["error"] = r.error;
    j["summary"] = r.summary;
    j["commentary"] = r.commentary;
    j["truncated"] = r.truncated;
    j["provenance"] = provenanceToJson(r.provenance);
    Json ps = Json::array();
    for (const auto& p : r.profiles) {
        Json o = Json::object();
        o["track"] = p.track;
        o["section"] = p.section;
        o["first_bar"] = p.firstBar;
        o["onsets"] = p.onsets;
        o["mean_velocity"] = p.meanVelocity;
        o["min_velocity"] = p.minVelocity;
        o["max_velocity"] = p.maxVelocity;
        o["clipped"] = p.clipped;
        o["velocity_jitter"] = p.velocityJitter;
        o["timing_jitter"] = p.timingJitter;
        Json a = Json::object();
        for (const auto& [k, v] : p.articulations) a[k] = v;
        o["articulations"] = a;
        ps.push(o);
    }
    j["profiles"] = ps;
    Json fs = Json::array();
    for (const auto& f : r.findings) {
        Json o = Json::object();
        o["code"] = f.code;
        o["severity"] = findingSeverityName(f.severity);
        o["bar"] = f.bar;
        o["section"] = f.section;
        o["track"] = f.track;
        o["tick"] = static_cast<std::int64_t>(f.tick);
        o["explanation"] = f.explanation;
        fs.push(o);
    }
    j["findings"] = fs;
    return j;
}

ExprResult proposeExpression(const Snapshot& snapshot, const ExprRequest& request, const RoleContext&) {
    ExprResult out;
    out.provenance.role = kExpressionSpecialistRole;
    auto fail = [&](std::string code, std::string message) {
        out.error = bad(std::move(code), std::move(message));
        return out;
    };
    const mgl::Project& base = snapshot.project;
    const Composition& c = base.score;
    const int ppq = c.timeMap.ppq();
    if (request.depth < 1 || request.depth > kExprMaxDepth) return fail("orch.expr.bad_request", "depth must be 1..40");
    if (request.maxShift < 0 || request.maxShift > ppq / 4) return fail("orch.expr.bad_request", "the maximum shift must be 1.." + std::to_string(ppq / 4) + " ticks (0 = PPQ/12)");
    const Tick maxShift = request.maxShift > 0 ? request.maxShift : std::max(1, ppq / 12);
    std::vector<ExprShape> shapes;
    if (request.shape.empty()) {
        shapes = allExprShapes();
    } else if (auto s = exprShapeFromName(request.shape)) {
        shapes = {*s};
    } else {
        return fail("orch.expr.bad_request", "unknown shape '" + request.shape + "'");
    }
    const Track* tr = detail::trackByName(c, request.track);
    if (!tr) return fail("orch.expr.bad_request", "no track '" + request.track + "'");
    if (isRhythm(*tr)) return fail("orch.expr.bad_request", "track '" + tr->name + "' is a drum or percussion track");
    const auto planSecs = detail::planSections(base.plan);
    const bool known = std::any_of(planSecs.begin(), planSecs.end(), [&](const detail::PlanSection& s) { return s.name == request.section; });
    const Section* sec = detail::sectionByLabel(c, request.section);
    if (!known || !sec) return fail("orch.expr.bad_request", "the plan has no section '" + request.section + "'");
    if (tr->locked) return fail("orch.expr.locked", "track '" + tr->name + "' is locked; only the user may unlock it");
    if (sec->locked) return fail("orch.expr.locked", "section '" + request.section + "' is locked; only the user may unlock it");
    auto tl = mgl::buildTimeline(base.plan);
    if (!tl.ok()) return fail("orch.expr.bad_request", "the plan timeline is invalid");
    const mgl::MusicalTimeline& timeline = *tl.timeline;

    // Runs of shapeable bars (spec Clarifications).
    struct Run { int bar0 = 0, bar1 = 0; Tick t0 = 0, t1 = 0; };
    std::vector<Run> runs;
    std::vector<std::pair<int, std::string>> kept;
    for (int b = sec->startBar; b < sec->startBar + sec->bars; ++b) {
        const Tick bs = c.timeMap.barToTick(b), be = c.timeMap.barToTick(b + 1);
        std::string reason;
        if (std::any_of(tr->notes.begin(), tr->notes.end(), [&](const Note& n) { return n.locked && n.start < be && n.end() > bs; })) reason = "a locked note";
        else if (std::any_of(c.chords.begin(), c.chords.end(), [&](const ChordEvent& ch) { return ch.locked && ch.start < be && ch.start + ch.duration > bs; }))
            reason = "a locked chord";
        if (!reason.empty()) {
            kept.push_back({b + 1, reason});
            continue;
        }
        if (!runs.empty() && runs.back().bar1 == b - 1) {
            runs.back().bar1 = b;
            runs.back().t1 = be;
        } else {
            runs.push_back({b, b, bs, be});
        }
    }
    auto runOf = [&](const Note& n) -> const Run* {
        for (const auto& r : runs)
            if (n.start >= r.t0 && n.end() <= r.t1) return &r;
        return nullptr;
    };
    std::vector<Note> shaped, others;
    for (const auto& n : tr->notes) (runOf(n) ? shaped : others).push_back(n);
    std::sort(shaped.begin(), shaped.end(), noteLess);
    const Tick s0 = c.timeMap.barToTick(sec->startBar), s1 = c.timeMap.barToTick(sec->startBar + sec->bars);
    for (const auto& n : others)
        if (n.start >= s0 && n.start < s1 && !n.locked && std::none_of(kept.begin(), kept.end(), [&](const auto& k) { return k.first == detail::barOf(c, n.start); })) {
            const int bar = detail::barOf(c, n.start);
            if (std::none_of(kept.begin(), kept.end(), [&](const auto& k) { return k.first == bar; })) kept.push_back({bar, "a note crossing the edge of the shaped bars"});
        }
    std::sort(kept.begin(), kept.end());
    kept.erase(std::unique(kept.begin(), kept.end()), kept.end());
    if (shaped.empty()) return fail("orch.expr.infeasible", "no note of '" + tr->name + "' in section '" + request.section + "' can be shaped (locked or crossing bars)");

    double sum = 0;
    for (const auto& n : shaped) sum += n.velocity;
    const int baseVelocity = static_cast<int>(std::lround(sum / static_cast<double>(shaped.size())));
    std::vector<Tick> onsetTicks;
    for (const auto& n : shaped)
        if (onsetTicks.empty() || onsetTicks.back() != n.start) onsetTicks.push_back(n.start);
    auto xOf = [&](Tick t) {
        if (onsetTicks.size() < 2) return 0.5;
        const auto it = std::lower_bound(onsetTicks.begin(), onsetTicks.end(), t);
        return static_cast<double>(it - onsetTicks.begin()) / static_cast<double>(onsetTicks.size() - 1);
    };
    const OrcAssignment instrument = resolveInstrument(base.plan, *tr);
    const int lastBar0 = runs.back().bar1;
    const Tick lastBarStart = c.timeMap.barToTick(lastBar0), lastBarLen = c.timeMap.ticksPerBar(lastBar0);
    const Tick beat = c.timeMap.ticksPerBeat(sec->startBar);
    const auto before = measure(c, tr->notes, s0, s1).profile;
    const double energy = sec->energy;
    double nextEnergy = energy;
    for (const auto& s : c.sections)
        if (s.startBar == sec->startBar + sec->bars) nextEnergy = s.energy;
    const double d = nextEnergy - energy;
    const std::uint64_t seed = c.seed != 0 ? c.seed : 1;

    for (ExprShape shape : shapes) {
        const std::string name = exprShapeName(shape);
        ExprCandidate cand;
        cand.shape = shape;
        cand.id = "expr-" + name;
        cand.base = baseVelocity;
        cand.keptBars = kept;
        cand.seed = seed;
        cand.before = shaped;
        cand.after = shaped;
        for (const auto& r : runs)
            for (int b = r.bar0; b <= r.bar1; ++b) cand.shapedBars.push_back(b + 1);
        for (auto& n : cand.after) {
            if (isVelocityShape(shape)) {
                const int off = shapeOffset(shape, xOf(n.start), expressionWeight(c, n.start), request.depth);
                n.velocity = std::clamp(baseVelocity + off, 1, 127);
                cand.maxVelocityOffset = std::max(cand.maxVelocityOffset, std::abs(n.velocity - baseVelocity));
            } else if (shape == ExprShape::CadenceRitardando) {
                if (n.start < lastBarStart) continue;
                const double y = static_cast<double>(n.start - lastBarStart) / static_cast<double>(lastBarLen);
                const Tick shift = static_cast<Tick>(std::lround(static_cast<double>(maxShift) * y * y));
                const Run* run = runOf(n);
                Tick limit = run->t1;
                for (const auto& m : tr->notes)
                    if (m.pitch == n.pitch && m.start > n.start) limit = std::min(limit, m.start);
                const Tick ns = std::min(n.start + shift, limit - 1);
                n.duration = std::max<Tick>(1, std::min<Tick>(n.duration, limit - ns));
                n.start = ns;
                cand.maxShift = std::max(cand.maxShift, ns - cand.before[static_cast<std::size_t>(&n - cand.after.data())].start);
            } else {
                const Articulation want = n.duration * 2 <= beat ? Articulation::Staccato : n.duration >= 2 * beat ? Articulation::Legato : Articulation::Normal;
                if (std::find(instrument.articulations.begin(), instrument.articulations.end(), want) != instrument.articulations.end()) n.articulation = want;
            }
        }
        bool changed = false;
        for (std::size_t i = 0; i < cand.after.size(); ++i) changed = changed || !sameContent(cand.after[i], cand.before[i]);
        if (!changed) {
            out.dropped.push_back(name + ": changes nothing");
            continue;
        }
        // Exact note directives, one per run.
        cand.plan = base.plan;
        std::string encodeError;
        for (const auto& r : runs) {
            mgl::PatchStmt ps;
            ps.track = tr->name;
            ps.from = timeline.mglBar(r.bar0);
            ps.to = timeline.mglBar(r.bar1);
            mgl::PatchOp clear;
            clear.op = "clear";
            clear.target = "notes";
            ps.ops.push_back(clear);
            for (std::size_t i = 0; i < cand.after.size(); ++i) {
                if (runOf(cand.before[i]) != &r) continue;
                const Note& n = cand.after[i];
                auto at = timeline.tickToPosition(n.start);
                auto len = encodeDuration(n.duration, ppq);
                if (!at.ok() || !len) {
                    encodeError = "a position or length is not representable at PPQ " + std::to_string(ppq);
                    break;
                }
                mgl::PatchOp op;
                op.op = "note";
                op.pitch = pitchName(n.pitch);
                op.at = at.value();
                op.length = *len;
                op.velocity = n.velocity;
                op.articulation = articulationWord(n.articulation);
                ps.ops.push_back(op);
            }
            if (!encodeError.empty()) break;
            if (ps.ops.size() > 1) cand.plan.patches.push_back(ps);
        }
        if (!encodeError.empty()) {
            out.dropped.push_back(name + ": " + encodeError);
            continue;
        }
        const auto dry = detail::planDryRun(base, cand.plan, seed);
        if (!dry.ok) {
            out.dropped.push_back(name + ": " + dry.failure);
            continue;
        }
        // The result must equal the current score outside the runs and the intended notes inside them.
        const Composition& rc = dry.project.score;
        bool reproduces = rc.tracks.size() == c.tracks.size();
        for (std::size_t ti = 0; reproduces && ti < c.tracks.size(); ++ti) {
            std::vector<Note> want = c.tracks[ti].name == tr->name ? others : c.tracks[ti].notes;
            if (c.tracks[ti].name == tr->name) want.insert(want.end(), cand.after.begin(), cand.after.end());
            std::vector<Note> got = rc.tracks[ti].notes;
            std::sort(want.begin(), want.end(), noteLess);
            std::sort(got.begin(), got.end(), noteLess);
            reproduces = want.size() == got.size() && std::equal(want.begin(), want.end(), got.begin(), sameContent);
        }
        if (!reproduces) {
            out.dropped.push_back(name + ": the plan does not reproduce the current score outside the shaped bars (or the shaped notes); regenerate first");
            continue;
        }
        const auto after = measure(rc, detail::trackByName(rc, tr->name)->notes, s0, s1).profile;
        cand.velocityJitterBefore = before.velocityJitter;
        cand.timingJitterBefore = before.timingJitter;
        cand.velocityJitterAfter = after.velocityJitter;
        cand.timingJitterAfter = after.timingJitter;
        // Each shape may not increase the jitter of the property it changes; the other properties are unchanged by
        // construction (velocity shapes keep onsets, the ritardando keeps velocities, articulation keeps both).
        const bool worse = isVelocityShape(shape) ? after.velocityJitter > before.velocityJitter + 1e-9
                           : shape == ExprShape::CadenceRitardando ? after.timingJitter > before.timingJitter + 1e-9
                                                                   : false;
        if (worse) {
            out.dropped.push_back(name + ": would increase jitter (velocity " + fmt2(before.velocityJitter) + " -> " + fmt2(after.velocityJitter) + ", timing " +
                                  fmt2(before.timingJitter) + " -> " + fmt2(after.timingJitter) + ")");
            continue;
        }
        if (isVelocityShape(shape) && after.onsets >= kExprMinOnsets && after.velocityJitter >= kExprJitterLimit) {
            out.dropped.push_back(name + ": leaves velocity jitter");
            continue;
        }
        double fit = 0.5;
        if (shape == ExprShape::Crescendo) fit = 0.5 + d;
        else if (shape == ExprShape::Diminuendo) fit = 0.5 - d;
        else if (shape == ExprShape::CadenceRitardando) fit = d <= 0 ? 0.75 : 0.25;
        cand.score = round4(0.5 * (1.0 - cand.velocityJitterAfter) + 0.5 * std::clamp(fit, 0.0, 1.0));
        cand.rationale = "expression specialist: " + name + " on " + tr->name + " in section " + request.section + " over bars " +
                         std::to_string(cand.shapedBars.front()) + ".." + std::to_string(cand.shapedBars.back()) + " (" + std::to_string(shaped.size()) +
                         " notes, pitches and order kept): velocity within " + std::to_string(cand.maxVelocityOffset) + " of " + std::to_string(baseVelocity) +
                         ", onsets shifted at most " + std::to_string(cand.maxShift) + " ticks, velocity jitter " + fmt2(cand.velocityJitterBefore) + " -> " +
                         fmt2(cand.velocityJitterAfter) + (kept.empty() ? "" : "; " + std::to_string(kept.size()) + " bars kept unchanged") + ".";
        out.candidates.push_back(std::move(cand));
    }
    std::stable_sort(out.candidates.begin(), out.candidates.end(), [](const ExprCandidate& a, const ExprCandidate& b) { return a.score > b.score; });
    if (out.candidates.empty()) out.error = bad("orch.expr.infeasible", "no shape could be applied within the bounds");
    return out;
}

ChangeRequest expressionProposal(const Snapshot& snapshot, const ExprCandidate& candidate) {
    ChangeRequest r = requestOn(snapshot, kExpressionSpecialistRole, ChangeKind::PlanRevision);
    r.plan = candidate.plan;
    r.seed = candidate.seed;
    r.rationale = candidate.rationale.size() > 2000 ? candidate.rationale.substr(0, 2000) : candidate.rationale;
    return r;
}

}  // namespace mg::orch
