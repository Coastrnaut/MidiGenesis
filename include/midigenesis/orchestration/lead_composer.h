#pragma once
// Lead composer role (MG-203). Contract: specs/203-mg-203-lead-composer/contracts/lead-composer-api.md.
// Turns a brief (genre, mood, tempo, key, meter, duration, form, energy shape, exclusions) into a long-form MGL plan:
// form in 4-bar groups covering the target duration, energy curve with a placed climax, narrative roles, harmony with
// cadence goals, a seed hook theme and an ensemble from the genre profile. Explicit brief fields become hard
// user-owned intent constraints; the lead composer's own decisions become soft lead-owned constraints with rationale.
// The plan reaches the score only as an MG-202 plan revision (staged, user-approved, lock-checked).
// Offline and deterministic by default; an enabled provider may suggest form and narrative (bounded, validated).
// Genre profiles are described in genre terms only; briefs referencing artists or songs are refused.
// Part of mg_core (ADR 0003).
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/state.h"

namespace mg::orch {

inline constexpr const char* kLeadComposerRole = "lead_composer";
inline constexpr int kMaxSectionBars = 32;
inline constexpr std::size_t kMaxSections = 64;
inline constexpr double kMaxDurationSeconds = 1200.0;

enum class EnergyShape { Arch, Build, Wave, Steady, LateClimax };
std::string energyShapeName(EnergyShape s);  // arch | build | wave | steady | late_climax
std::optional<EnergyShape> energyShapeFromName(std::string_view name);

struct CompositionBrief {
    std::string text;  // optional free text, compiled locally (never sent to a provider)
    std::optional<std::string> genre;
    std::optional<std::string> mood;
    std::optional<double> tempo;               // 20..300 BPM
    std::optional<KeySignature> key;
    std::optional<std::pair<int, int>> meter;  // numerator 1..32, denominator 1/2/4/8/16/32
    std::optional<double> durationSeconds;     // 2..1200
    std::vector<std::string> form;             // section types, e.g. {"intro","verse","chorus","outro"}
    std::optional<EnergyShape> energy;
    std::vector<TrackRole> exclude;
    std::string title;
    int reading = 1;  // MG-3948: the ai::RequestReading of `text` (1 = the earlier reading, the default for stored work)
};

struct PlannedSection {
    std::string name;           // MGL section name, e.g. "VERSE1"
    std::string type;           // intro | verse | chorus | bridge | build | breakdown | climax | outro | theme
    std::string narrativeRole;  // establish | develop | statement | contrast | rise | climax | release | resolve
    int startBar = 0;           // 0-based
    int bars = 4;
    double energy = 0.5, energyTo = 0.5, tension = 0.5;
    std::string harmony;  // MGL harmony name
    std::string cadence;  // authentic | half | plagal | "" (modal keys)
    std::string narrative;
};

struct LeadPlan {
    std::string title, genre, genreName, mood, moodMapping;
    double tempo = 120;
    KeySignature key;
    int meterNumerator = 4, meterDenominator = 4;
    EnergyShape energyShape = EnergyShape::Arch;
    int targetBars = 0, totalBars = 0;
    double targetSeconds = 0, plannedSeconds = 0;
    std::size_t climaxSection = 0;
    std::vector<PlannedSection> sections;
    std::vector<std::string> ensemble;  // MGL track names
    mgl::Document plan;
    std::vector<IntentConstraint> userConstraints;  // hard, owner "user": explicit brief fields
    std::vector<IntentConstraint> leadConstraints;  // soft, owner "lead_composer": decisions with rationale
    std::vector<std::string> notes;                 // decisions, conflicts, fallbacks
    Provenance provenance;
    std::uint64_t seed = 1;
};

struct LeadError {
    std::string code;  // orch.lead.*
    std::string message;
};

struct LeadResult {
    std::optional<LeadPlan> plan;
    LeadError error;
    bool ok() const { return plan.has_value(); }
};

LeadResult planComposition(const CompositionBrief& brief, const RoleContext& ctx = {});

// Plan revision authored by lead_composer on `base`, carrying the lead constraints (upserts) and the plan seed.
ChangeRequest leadProposal(const LeadPlan& plan, const Snapshot& base);
// Constraint update authored by the user recording the explicit brief constraints (for the user-facing layer).
ChangeRequest briefConstraintRequest(const LeadPlan& plan, const Snapshot& base);

enum class CheckStatus { Satisfied, Violated, Recorded };
std::string checkStatusName(CheckStatus s);  // satisfied | violated | recorded

struct ConstraintCheck {
    std::string id;
    CheckStatus status = CheckStatus::Recorded;
    std::string explanation;
};

// Evaluates `constraints` against an MGL plan (tempo, key, meter, duration, form, energy, exclude are measurable;
// genre is compared with `genreId` when given; mood, narrative and other kinds are recorded).
std::vector<ConstraintCheck> checkIntent(const mgl::Document& plan, const std::vector<IntentConstraint>& constraints,
                                         const std::string& genreId = {});

}  // namespace mg::orch
