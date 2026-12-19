#pragma once
// Expression specialist role (MG-212). Contract: specs/212-mg-212-expression-specialist/contracts/expression-api.md.
// Profiles every pitched track per section (velocity statistics, clipping, articulation mix, velocity and timing
// jitter measured as reversals of the residual after removing the metric-weight pattern) and reports arbitrary
// jitter, flat dynamics and clipping by bar, section and track. Shapes one track and section with exact,
// deterministic and bounded curves (phrase arch, crescendo, diminuendo, metric accent, cadence ritardando,
// articulation contrast) that keep every pitch, the note count and order; applies them as a plan revision with exact
// note directives over the shaped bars, dry-run on a private copy (lock invariant, untouched material elsewhere, no
// added jitter). No randomness and no seed. An enabled provider may add a short commentary over the symbolic findings
// only. Part of mg_core (ADR 0003).
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/orchestration/theorist.h"

namespace mg::orch {

inline constexpr const char* kExpressionSpecialistRole = "expression_specialist";
inline constexpr int kExprMinOnsets = 8;
inline constexpr int kExprVelocityStep = 6;
inline constexpr double kExprJitterLimit = 0.25;
inline constexpr int kExprFlatRange = 4;
inline constexpr int kExprDefaultDepth = 16;
inline constexpr int kExprMaxDepth = 40;

enum class ExprShape { PhraseArch, Crescendo, Diminuendo, MetricAccent, CadenceRitardando, ArticulationContrast };
std::string exprShapeName(ExprShape s);  // phrase_arch | crescendo | diminuendo | metric_accent | cadence_ritardando | articulation_contrast
std::optional<ExprShape> exprShapeFromName(const std::string& name);
const std::vector<ExprShape>& allExprShapes();

// Metric weight: 3 on the bar line, 2 on the half bar (even numerator >= 4), 1 on other beats, 0 off the beat.
int expressionWeight(const Composition& c, Tick t);

struct ExprProfile {
    std::string track, section;
    int firstBar = 1;
    int onsets = 0;
    double meanVelocity = 0;
    int minVelocity = 0, maxVelocity = 0;
    int clipped = 0;              // notes at velocity 1 or 127
    double velocityJitter = 0;    // reversals / (onsets - 2), 0 when onsets < 3
    double timingJitter = 0;
    std::map<std::string, int> articulations;  // name -> notes
};

struct ExprFinding {
    std::string code;  // expr.velocity_jitter | expr.timing_jitter | expr.flat_dynamics | expr.clipped
    FindingSeverity severity = FindingSeverity::Warning;
    int bar = 1;
    std::string section, track;
    Tick tick = 0;
    std::string explanation;
};

struct ExprOptions {
    std::string track;  // "" = every pitched track
    std::size_t maxFindings = 500;
};

struct ExprReview {
    std::vector<ExprProfile> profiles;
    std::vector<ExprFinding> findings;  // ordered by bar, track, code
    std::string summary, commentary;
    Provenance provenance;
    std::string error;  // orch.expr.no_tracks | orch.expr.bad_request
    bool truncated = false;
};

ExprReview analyseExpression(const Snapshot& snapshot, const ExprOptions& options = {}, const RoleContext& ctx = {});
Json expressionReviewToJson(const ExprReview& review);

struct ExprRequest {
    std::string track;
    std::string section;  // plan section name
    std::string shape;    // "" = every shape
    int depth = kExprDefaultDepth;  // 1..40 velocity steps (offsets within +-depth/2)
    int maxShift = 0;               // 1..PPQ/4 ticks; 0 = PPQ/12
};

struct ExprCandidate {
    std::string id;
    ExprShape shape = ExprShape::PhraseArch;
    std::vector<int> shapedBars;                       // 1-based score bars
    std::vector<std::pair<int, std::string>> keptBars; // bar, reason
    std::vector<Note> before, after;                   // shaped notes, same order (start, pitch)
    int base = 0;                                      // pre-shaping mean velocity (rounded)
    int maxVelocityOffset = 0;                         // max |after velocity - base| over velocity shapes
    Tick maxShift = 0;                                 // max onset shift (ticks)
    double velocityJitterBefore = 0, velocityJitterAfter = 0;
    double timingJitterBefore = 0, timingJitterAfter = 0;
    double score = 0;
    std::string rationale;
    mgl::Document plan;  // revised plan (patches appended)
    std::uint64_t seed = 1;  // compile seed (the score's seed), not a generation seed
    std::string source = "offline";
};

struct ExprError {
    std::string code;  // orch.expr.*
    std::string message;
};

struct ExprResult {
    std::vector<ExprCandidate> candidates;  // score desc, then shape order
    std::vector<std::string> dropped;
    ExprError error;
    Provenance provenance;
    bool ok() const { return error.code.empty(); }
};

ExprResult proposeExpression(const Snapshot& snapshot, const ExprRequest& request, const RoleContext& ctx = {});
ChangeRequest expressionProposal(const Snapshot& snapshot, const ExprCandidate& candidate);

// MG-2171 performance curves: a second proposal kind for one track and one plan section, beside the note shapes above.
// ritardando: tempo points, one per beat over the section's last `bars` bars, strictly slowing to base x (1 - percent/100)
// (whole BPM, repeated values left out), the tempo in force restored at the next section's start (none after the last).
// sustain_pedal: controller 64 value 127 at each bar start of the section, 0 half a beat before each bar's end.
// expression_swell: controller 11 on every beat of the section, rising linearly from 64 to 127.
// Each candidate is a plan revision (TEMPO points, one PATCH of cc directives) dry-run on a private copy; it is offered
// only when every note is unchanged and the intended tempo points or controller events are present. Deterministic.
inline constexpr int kPerfCurveDefaultPercent = 20;
inline constexpr int kPerfCurveDefaultBars = 2;

enum class PerfCurve { Ritardando, SustainPedal, ExpressionSwell };
std::string perfCurveName(PerfCurve c);  // ritardando | sustain_pedal | expression_swell
std::optional<PerfCurve> perfCurveFromName(const std::string& name);

struct PerfCurveRequest {
    std::string track;
    std::string section;  // plan section name
    std::string curve;    // "" = every curve
    int slowdownPercent = kPerfCurveDefaultPercent;  // 5..50 (ritardando)
    int bars = kPerfCurveDefaultBars;                 // 1..8 and at most the section's bars (ritardando)
};

struct PerfCurveCandidate {
    std::string id;  // curve-<name>
    PerfCurve curve = PerfCurve::Ritardando;
    std::string track;
    std::vector<std::pair<Tick, double>> tempos;  // added tempo points (tick, BPM), by tick
    std::vector<ControlEvent> controls;           // added controller events on the track, by tick
    mgl::Document plan;                           // revised plan
    std::uint64_t seed = 1;                       // compile seed (the score's seed)
    std::string rationale;
};

struct PerfCurveResult {
    std::vector<PerfCurveCandidate> candidates;  // curve order
    std::vector<std::string> dropped;
    ExprError error;  // orch.expr.bad_request | orch.expr.locked | orch.expr.infeasible
    Provenance provenance;
    bool ok() const { return error.code.empty(); }
};

PerfCurveResult proposePerformanceCurves(const Snapshot& snapshot, const PerfCurveRequest& request);
ChangeRequest performanceCurveProposal(const Snapshot& snapshot, const PerfCurveCandidate& candidate);

}  // namespace mg::orch
