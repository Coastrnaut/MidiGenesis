// MG-2171 performance curves for the expression specialist (MG-212): ritardando tempo points, sustain pedal and an
// expression swell, proposed as plan revisions (MGL TEMPO points and PATCH cc directives, MG-155) and dry-run on a
// private copy. See include/midigenesis/orchestration/expression_specialist.h. No randomness and no provider call.
#include <algorithm>
#include <cmath>

#include "midigenesis/mgl/timeline.h"
#include "midigenesis/orchestration/expression_specialist.h"
#include "midigenesis/orchestration/orchestrator.h"
#include "specialist_util.h"

namespace mg::orch {

namespace {

bool isRhythmTrack(const Track& t) { return t.role == TrackRole::Drums || t.role == TrackRole::Percussion || t.channel == kPercussionChannel; }

bool sameNote(const Note& a, const Note& b) {
    return a.start == b.start && a.pitch == b.pitch && a.duration == b.duration && a.velocity == b.velocity && a.articulation == b.articulation;
}

std::vector<Note> sortedNotes(std::vector<Note> v) {
    std::sort(v.begin(), v.end(), [](const Note& a, const Note& b) {
        if (a.start != b.start) return a.start < b.start;
        if (a.pitch != b.pitch) return a.pitch < b.pitch;
        return a.duration < b.duration;
    });
    return v;
}

bool notesUnchanged(const Composition& a, const Composition& b) {
    if (a.tracks.size() != b.tracks.size()) return false;
    for (std::size_t i = 0; i < a.tracks.size(); ++i) {
        const auto x = sortedNotes(a.tracks[i].notes), y = sortedNotes(b.tracks[i].notes);
        if (x.size() != y.size() || !std::equal(x.begin(), x.end(), y.begin(), sameNote)) return false;
    }
    return true;
}

// Every beat start in score bars [bar0, bar1) (the beat of the meter in force in each bar).
std::vector<Tick> beatTicks(const Composition& c, int bar0, int bar1) {
    std::vector<Tick> out;
    for (int b = bar0; b < bar1; ++b) {
        const Tick start = c.timeMap.barToTick(b), beat = c.timeMap.ticksPerBeat(b);
        const int n = c.timeMap.meterAtBar(b).numerator;
        for (int k = 0; k < n; ++k) out.push_back(start + k * beat);
    }
    return out;
}

}  // namespace

std::string perfCurveName(PerfCurve c) {
    switch (c) {
        case PerfCurve::Ritardando: return "ritardando";
        case PerfCurve::SustainPedal: return "sustain_pedal";
        case PerfCurve::ExpressionSwell: return "expression_swell";
    }
    return "ritardando";
}

std::optional<PerfCurve> perfCurveFromName(const std::string& name) {
    for (PerfCurve c : {PerfCurve::Ritardando, PerfCurve::SustainPedal, PerfCurve::ExpressionSwell})
        if (perfCurveName(c) == name) return c;
    return std::nullopt;
}

PerfCurveResult proposePerformanceCurves(const Snapshot& snapshot, const PerfCurveRequest& request) {
    PerfCurveResult out;
    out.provenance.role = kExpressionSpecialistRole;
    auto fail = [&](std::string code, std::string message) {
        out.error = ExprError{std::move(code), std::move(message)};
        return out;
    };
    const mgl::Project& base = snapshot.project;
    const Composition& c = base.score;
    std::vector<PerfCurve> curves;
    if (request.curve.empty()) curves = {PerfCurve::Ritardando, PerfCurve::SustainPedal, PerfCurve::ExpressionSwell};
    else if (auto k = perfCurveFromName(request.curve)) curves = {*k};
    else return fail("orch.expr.bad_request", "unknown curve '" + request.curve + "' (ritardando, sustain_pedal or expression_swell)");
    if (request.slowdownPercent < 5 || request.slowdownPercent > 50) return fail("orch.expr.bad_request", "the slowdown must be 5..50 percent");
    if (request.bars < 1 || request.bars > 8) return fail("orch.expr.bad_request", "the ritardando must span 1..8 bars");
    const Track* tr = detail::trackByName(c, request.track);
    if (!tr) return fail("orch.expr.bad_request", "no track '" + request.track + "'");
    const auto planSecs = detail::planSections(base.plan);
    const bool known = std::any_of(planSecs.begin(), planSecs.end(), [&](const detail::PlanSection& s) { return s.name == request.section; });
    const Section* sec = detail::sectionByLabel(c, request.section);
    if (!known || !sec) return fail("orch.expr.bad_request", "the plan has no section '" + request.section + "'");
    if (request.bars > sec->bars)
        return fail("orch.expr.bad_request", "section '" + request.section + "' has " + std::to_string(sec->bars) + " bars; the ritardando cannot span " + std::to_string(request.bars));
    const bool controllerCurve = std::any_of(curves.begin(), curves.end(), [](PerfCurve k) { return k != PerfCurve::Ritardando; });
    if (controllerCurve && isRhythmTrack(*tr))
        return fail("orch.expr.bad_request", "track '" + tr->name + "' is a drum or percussion track; the sustain pedal and the expression swell need a pitched track");
    if (tr->locked) return fail("orch.expr.locked", "track '" + tr->name + "' is locked; only the user may unlock it");
    if (sec->locked) return fail("orch.expr.locked", "section '" + request.section + "' is locked; only the user may unlock it");
    auto tl = mgl::buildTimeline(base.plan);
    if (!tl.ok()) return fail("orch.expr.bad_request", "the plan timeline is invalid");
    const mgl::MusicalTimeline& timeline = *tl.timeline;
    const std::uint64_t seed = c.seed != 0 ? c.seed : 1;
    const int bar0 = sec->startBar, bar1 = sec->startBar + sec->bars;
    const Tick secEnd = c.timeMap.barToTick(bar1);
    const Section* next = detail::sectionAtBar(c, bar1);
    const std::string where = " on " + tr->name + " in section " + request.section + " (bars " + std::to_string(bar0 + 1) + ".." + std::to_string(bar1) + ")";

    for (const PerfCurve curve : curves) {
        const std::string name = perfCurveName(curve);
        PerfCurveCandidate cand;
        cand.id = "curve-" + name;
        cand.curve = curve;
        cand.track = tr->name;
        cand.seed = seed;
        cand.plan = base.plan;
        std::string encodeError;
        if (curve == PerfCurve::Ritardando) {
            const int ritBar = bar1 - request.bars;
            const Tick ritStart = c.timeMap.barToTick(ritBar);
            const double from = c.timeMap.bpmAt(ritStart);
            const auto beats = beatTicks(c, ritBar, bar1);
            const double K = static_cast<double>(beats.size());
            double prev = std::round(from);
            for (std::size_t k = 0; k < beats.size(); ++k) {
                const double bpm = std::round(from * (1.0 - request.slowdownPercent / 100.0 * static_cast<double>(k + 1) / K));
                if (bpm >= prev) continue;  // repeated after rounding (Clarifications)
                cand.tempos.push_back({beats[k], bpm});
                prev = bpm;
            }
            if (next) cand.tempos.push_back({secEnd, c.timeMap.bpmAt(secEnd)});
            // Plan tempo points at the same ticks or inside the ritardando are replaced by the curve.
            const Tick replaceEnd = next ? secEnd + 1 : secEnd;
            std::vector<mgl::TempoStmt> kept;
            for (const auto& t : cand.plan.tempos) {
                if (t.at) {
                    auto at = timeline.positionToTick(*t.at);
                    if (at.ok() && at.value() >= ritStart && at.value() < replaceEnd) continue;
                }
                kept.push_back(t);
            }
            cand.plan.tempos = std::move(kept);
            for (const auto& [tick, bpm] : cand.tempos) {
                auto at = timeline.tickToPosition(tick);
                if (!at.ok()) {
                    encodeError = "tick " + std::to_string(tick) + " is not representable as a plan position";
                    break;
                }
                mgl::TempoStmt t;
                t.bpm = bpm;
                t.at = at.value();
                cand.plan.tempos.push_back(t);
            }
            if (encodeError.empty())
                cand.rationale = "expression specialist: ritardando" + where + ", " + std::to_string(cand.tempos.size() - (next ? 1 : 0)) +
                                 " tempo points over the last " + std::to_string(request.bars) + " bars slowing from " + std::to_string(static_cast<int>(std::lround(from))) +
                                 " to " + std::to_string(static_cast<int>(std::lround(cand.tempos.empty() ? from : cand.tempos[cand.tempos.size() - (next ? 2 : 1)].second))) +
                                 " BPM (" + std::to_string(request.slowdownPercent) + "% slower)" +
                                 (next ? ", the tempo restored where section " + next->label + " starts" : "") + "; notes unchanged.";
        } else {
            if (curve == PerfCurve::SustainPedal) {
                for (int b = bar0; b < bar1; ++b) {
                    const Tick bs = c.timeMap.barToTick(b), be = c.timeMap.barToTick(b + 1);
                    cand.controls.push_back({bs, ControlType::ControlChange, 64, 127});
                    cand.controls.push_back({be - c.timeMap.ticksPerBeat(b) / 2, ControlType::ControlChange, 64, 0});
                }
                cand.rationale = "expression specialist: sustain pedal" + where + ", down at each bar start and up half a beat before each bar ends (" +
                                 std::to_string(cand.controls.size()) + " controller-64 events); notes unchanged.";
            } else {
                const auto beats = beatTicks(c, bar0, bar1);
                const std::size_t J = beats.size();
                for (std::size_t j = 0; j < J; ++j) {
                    const int v = J == 1 ? 127 : 64 + static_cast<int>(std::lround(63.0 * static_cast<double>(j) / static_cast<double>(J - 1)));
                    cand.controls.push_back({beats[j], ControlType::ControlChange, 11, v});
                }
                cand.rationale = "expression specialist: expression swell" + where + ", controller 11 rising from 64 to 127 on each of " + std::to_string(J) +
                                 " beats; notes unchanged.";
            }
            mgl::PatchStmt ps;
            ps.track = tr->name;
            ps.from = timeline.mglBar(bar0);
            ps.to = timeline.mglBar(bar1 - 1);
            for (const auto& e : cand.controls) {
                auto at = timeline.tickToPosition(e.tick);
                if (!at.ok()) {
                    encodeError = "tick " + std::to_string(e.tick) + " is not representable as a plan position";
                    break;
                }
                mgl::PatchOp op;
                op.op = "cc";
                op.controller = e.a;
                op.value = e.b;
                op.at = at.value();
                ps.ops.push_back(op);
            }
            if (encodeError.empty()) cand.plan.patches.push_back(ps);
        }
        if (!encodeError.empty()) {
            out.dropped.push_back(name + ": " + encodeError);
            continue;
        }
        if (cand.tempos.empty() && cand.controls.empty()) {
            out.dropped.push_back(name + ": changes nothing");
            continue;
        }
        const auto dry = detail::planDryRun(base, cand.plan, seed);
        if (!dry.ok) {
            out.dropped.push_back(name + ": " + dry.failure);
            continue;
        }
        const Composition& rc = dry.project.score;
        if (!notesUnchanged(c, rc)) {
            out.dropped.push_back(name + ": the plan does not reproduce the current notes; regenerate first");
            continue;
        }
        bool present = true;
        for (const auto& [tick, bpm] : cand.tempos) present = present && std::abs(rc.timeMap.bpmAt(tick) - bpm) < 0.01;
        if (const Track* rt = detail::trackByName(rc, tr->name); rt) {
            for (const auto& e : cand.controls) present = present && std::find(rt->controls.begin(), rt->controls.end(), e) != rt->controls.end();
        } else {
            present = present && cand.controls.empty();
        }
        if (!present) {
            out.dropped.push_back(name + ": the dry run does not hold the intended tempo points or controller events");
            continue;
        }
        out.candidates.push_back(std::move(cand));
    }
    if (out.candidates.empty()) out.error = ExprError{"orch.expr.infeasible", "no performance curve could be applied"};
    return out;
}

ChangeRequest performanceCurveProposal(const Snapshot& snapshot, const PerfCurveCandidate& candidate) {
    ChangeRequest r = requestOn(snapshot, kExpressionSpecialistRole, ChangeKind::PlanRevision);
    r.plan = candidate.plan;
    r.seed = candidate.seed;
    r.rationale = candidate.rationale.size() > 2000 ? candidate.rationale.substr(0, 2000) : candidate.rationale;
    return r;
}

}  // namespace mg::orch
