#pragma once
// MG-638 whole-mix register planner for MGL plans (research EP-17). Contract:
// specs/638-mg-638-whole-mix-register-planner/contracts/register-planner.md.
//
// Suggests a REGISTER band per pitched engine track from a whole-mix lane layout (bass low, harmony middle, melody,
// a high layer above the melody; at most one sustained harmony part per band among parts that play together), flags
// overlapping co-sounding parts, and measures register collisions (arrangement.register_collisions) by compiling the
// current plan and each candidate layout over fixed seeds. A changed layout is suggested only when its mean collision
// rate is strictly lower than the current plan's; otherwise the current layout is kept. The result carries the proposed
// plan as a new document and canonical text: the input is never modified, nothing is stored and nothing is applied.
// Part of mg_core: no Qt, no I/O, no network.
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/arrange/register_planner.h"
#include "midigenesis/core/json.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/diagnostic.h"

namespace mg::gen { class GeneratorRegistry; }

namespace mg::mgl {

inline constexpr std::size_t kMaxRegisterSeeds = 3;

struct RegisterPlanOptions {
    std::vector<std::uint64_t> seeds{1, 2, 3};          // 1..3 entries
    const gen::GeneratorRegistry* registry = nullptr;   // null = gen::GeneratorRegistry::builtin()
};

struct PlanTrackBand {
    std::size_t track = 0;  // index into Document::tracks
    std::string name;
    TrackRole role = TrackRole::Other;
    std::string lane;                                // lane of the suggested layout ("" for fixed tracks)
    std::optional<arrange::RegisterBand> current;    // REGISTER as written
    arrange::RegisterBand observed;                  // compiled notes, first seed (invalid when no notes)
    std::optional<arrange::RegisterBand> suggested;  // REGISTER of the chosen layout (engine tracks)
    bool fixed = false;
    std::string fixedReason;  // "theme track" | "no engine" | ""
    bool sustained = false;   // engine keeps >= kSustainedPolyphony notes sounding (lint rule)
    bool changed = false;     // suggested differs from current
    std::string reason;
};

struct PlanCandidate {
    std::string name;  // lanes | lanes_missing | octaves
    std::vector<std::pair<std::size_t, arrange::RegisterBand>> bands;  // engine track index -> REGISTER
    std::vector<double> rates;  // per seed
    double meanRate = 0.0;
    bool compiled = false;
    bool identicalToCurrent = false;
    std::string failure;
};

struct RegisterPlan {
    std::string errorCode;  // "" | registers.parse | registers.invalid | registers.compile | registers.seeds
    std::vector<Diagnostic> diagnostics;
    std::vector<std::uint64_t> seeds;
    std::vector<PlanTrackBand> tracks;  // pitched tracks in plan order
    std::vector<double> beforeRates, afterRates;
    double beforeMean = 0.0, afterMean = 0.0;
    std::vector<PlanCandidate> candidates;
    std::string chosen = "current";
    bool changed = false;
    std::vector<arrange::OverlapFlag> overlapsBefore, overlapsAfter;
    // MG-2591: realised collisions per section of the first seed's song, current plan and chosen layout (after equals
    // before when unchanged); their sums plus the outside counts equal those songs' colliding notes.
    arrange::SectionBreakdown sectionsBefore, sectionsAfter;
    std::optional<Document> proposed;  // the plan with the chosen REGISTERs (equals the input when unchanged)
    std::string proposedText;          // canonical text of `proposed`
    std::vector<std::string> notes;    // e.g. "no pitched parts"
    bool ok() const { return errorCode.empty(); }
};

// Plans a parsed document. Never modifies `doc`.
RegisterPlan planRegisters(const Document& doc, const RegisterPlanOptions& options = {});
// Parses MGL text or canonical JSON first (errorCode registers.parse with the parse diagnostics on failure).
RegisterPlan planRegistersFromSource(std::string_view source, const RegisterPlanOptions& options = {});

Json registerPlanJson(const RegisterPlan& p);
std::string formatRegisterPlan(const RegisterPlan& p, const std::string& label);

}  // namespace mg::mgl
