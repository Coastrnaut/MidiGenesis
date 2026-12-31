#pragma once
// MG-3331: what one control of a plan changes. The plan is made twice at one seed, once with the control at A and once at B,
// and the two songs are compared part by part and bar by bar. Each part has a result (changed or same) and, apart from it, its
// causes. Contract: specs/3331-mg-3331-full-review-group-draft-05a/contracts/plan-response.md. Qt-free.
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/generators/engine_swap.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/mgl/plan_rewrite.h"

namespace mg::mgl {

struct ResponseInput {
    std::string text;  // MGL
    rewrite::PlanParam param = rewrite::PlanParam::Energy;
    double from = 0.0, to = 0.0;
    std::optional<std::string> section;  // energy and tension only
    bool probe = false;                  // add the probe part of `studio plan set --probe`
    std::uint64_t seed = 1;
};

struct ResponseSong {
    Composition song;
    std::vector<gen::EngineSwap> swaps;
};
using LoadFn = std::function<Result<ResponseSong>(const std::string& text, std::uint64_t seed)>;
// The description of one engine parameter, or none.
using EngineParamFn = std::function<std::optional<gen::ParamSpec>(const std::string& engine, const std::string& name)>;

// Counts of notes. A note is paired with the other song's note of the same pitch and start; one pair can count both as
// length_changed and as velocity_changed.
struct NoteChanges {
    int added = 0, removed = 0, lengthChanged = 0, velocityChanged = 0, articulationChanged = 0;
    bool any() const { return added || removed || lengthChanged || velocityChanged || articulationChanged; }
};

struct BarResponse {
    int bar = 1;            // counted from 1
    bool inSection = true;  // inside the section that was set
    NoteChanges changes;
    std::optional<double> pairedVelocityChange;  // mean of B - A over the paired notes; none without a pair
    std::optional<double> velocityA, velocityB;  // mean over the bar's notes; none without a note
    double notesPerQuarterA = 0, notesPerQuarterB = 0;
    int atLimitA = 0, atLimitB = 0;  // notes of velocity 1 or 127
    bool noNotes = false;
};

// Why the control does not reach the part, or not everywhere.
struct ResponseCause {
    std::string cause;  // inactive, not_set, overridden, rounded, unchanged_at_seed
    std::string engine;
    std::vector<std::string> sections;
    std::optional<double> value;  // overridden: the value that holds instead; rounded: the value both settings become
    std::string source;           // overridden: track or in_block
    bool operator==(const ResponseCause&) const = default;
};

struct EffectiveValue {
    std::string section;
    std::optional<double> a, b;  // the value the part has there; none when the plan gives it none
    std::string step;            // what made it differ from the value asked for: override, clamped, truncated, or empty
};

struct TrackResponse {
    std::string name, role, engine;
    std::string result;   // changed or same
    std::string present;  // both, only_a or only_b
    bool controllersChanged = false;
    std::vector<ResponseCause> causes;
    std::vector<EffectiveValue> effective;  // per section that was set
    NoteChanges inside, outside;            // of the section that was set
    std::vector<BarResponse> bars;          // every bar of a changed part
};

struct ResponseLine {
    int line = 0;  // counted from 1
    std::string a, b;
};

struct ResponseReport {
    ResponseInput input;
    std::vector<ResponseLine> lines;  // the lines in which the two plans differ
    bool onlyThisControl = true;      // they differ in the control's value and nothing else
    bool arrangementSame = true;      // the same sections and parts, apart from the probe part
    std::optional<Error> refusal;     // one of the two plans gave no song: the comparison is unavailable
    std::optional<double> failedValue;
    std::vector<TrackResponse> tracks;
    std::vector<gen::EngineSwap> swaps;
};

// Refusals, before anything is made: mgl.response.value (outside 0..1, 0..2 for velocity), mgl.response.same_value,
// mgl.response.section (unknown, or a control that is not set per section), mgl.response.no_line (the control changes no line).
Result<ResponseReport> controlResponse(const ResponseInput& in, const LoadFn& load, const EngineParamFn& engineParam);
std::optional<gen::ParamSpec> registeredEngineParam(const std::string& engine, const std::string& name);
Json toJson(const ResponseReport& r);  // mg.plan.response/1, with a line per part in `text`

}  // namespace mg::mgl
