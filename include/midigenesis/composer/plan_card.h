#pragma once
// Plan card (MG-451). Contract: specs/451-mg-451-plan-card/contracts/plan-card.md.
// A read-only, plain-language description of an MGL plan: sections in order (type, bars, energy, chords per bar from
// the section's harmony), themes (motif length, development, transforms), tracks (instrument, role, engine, theme), key,
// tempos, meters and an estimated duration computed from bars, meters and tempos. The advanced view is the canonical
// MGL text of exactly the same plan (mgl::formatText); reading it back gives an equal document (mgl::sameAst and equal
// canonical JSON). The plan is either the accepted (or detached) plan of a song version or an offline preview from the
// MG-447 brief (the existing lead composer, no provider). Nothing here writes anything: building a card never changes the
// song, its plan, drafts or history. Part of mg_core: no Qt, no network.
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/composer/brief.h"
#include "midigenesis/core/result.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/workspace/service.h"

namespace mg::composer {

inline constexpr std::size_t kMaxListedChordBars = 64;

enum class PlanSource { Accepted, Detached, Preview };
std::string_view planSourceName(PlanSource s);  // accepted | detached | preview

struct PlanCardSection {
    std::string name;
    std::optional<std::string> type;
    int startBar = 1;  // 1-based
    int bars = 0;
    std::optional<double> energy, energyTo;
    std::string harmony;               // harmony name used ("" when none)
    std::vector<std::string> chordBars;  // one entry per bar (chords joined by spaces), at most 64
    std::size_t moreBars = 0;            // bars not listed beyond 64
};

struct PlanCardTheme {
    std::string name;
    std::optional<std::string> from;
    std::size_t motifLength = 0;  // notes and rests (or interval steps + 1)
    std::optional<std::string> development;
    std::vector<std::string> transforms;  // op names in order
};

struct PlanCardTrack {
    std::string name;
    std::optional<std::string> instrument, role, engine, theme;
};

// MG-3776: a tempo point after the first. The song tempo is the first tempo; tempos are equal when they print the same.
enum class TempoChangeKind { Reset, Override, Unchanged };
std::string_view tempoChangeKindName(TempoChangeKind k);  // reset | override | unchanged
struct PlanCardTempoChange {
    int bar = 1;
    double bpm = 120.0;
    TempoChangeKind kind = TempoChangeKind::Override;
};

// MG-3776: a track plays a theme written in its own METER in a section where generation regroups it (MG-1400,
// mgl::themeBars): each written bar becomes one bar of the section.
struct PlanCardMetreConflict {
    std::string section;
    int startBar = 1;
    int bars = 0;
    std::string track;
    std::string theme;
    std::pair<int, int> themeMeter;    // (numerator, denominator)
    std::pair<int, int> sectionMeter;  // the first bar of the section with another length
};

struct PlanCard {
    PlanSource source = PlanSource::Accepted;
    std::string detachReason;
    std::optional<std::string> title;
    std::optional<std::string> key;                 // "D minor"
    std::vector<std::pair<int, double>> tempos;     // (bar, bpm); bar 1 for the first
    std::vector<std::pair<int, std::pair<int, int>>> meters;  // (bar, (numerator, denominator))
    std::vector<PlanCardSection> sections;
    std::vector<PlanCardTheme> themes;
    std::vector<PlanCardTrack> tracks;
    std::vector<PlanCardTempoChange> tempoChanges;      // MG-3776: in plan order
    std::vector<PlanCardMetreConflict> metreConflicts;  // MG-3776: track order, then section order; none for an invalid plan
    int totalBars = 0;
    std::optional<double> estimatedSeconds;  // nullopt without sections
    std::vector<std::string> lines;          // plain-language summary, one sentence per line
    std::string advancedText;                // canonical MGL text of the same plan
};

// Bars x (4 x numerator / denominator) quarter notes x 60 / tempo, using the meter and tempo in force at each bar.
std::optional<double> estimatePlanSeconds(const mgl::Document& plan);
// "about 3 min 20 s (estimate)"; seconds rounded to the nearest second.
std::string describeDuration(double seconds);
// Errors: composer.plan.format (the plan cannot be printed as MGL text).
Result<PlanCard> buildPlanCard(const mgl::Document& plan, PlanSource source, std::string detachReason = {});
// True when the advanced text parses back to a document equal to `plan` (sameAst and equal canonical JSON).
bool advancedMatches(const PlanCard& card, const mgl::Document& plan);
// The plan of a branch head: nullopt when the version has no plan. Errors: service errors, composer.plan.format.
Result<std::optional<PlanCard>> planCardForSong(ws::WorkspaceService& service, std::string_view branch);
// Offline preview from the brief (lead composer, seed 1). Errors: composer.brief.* (invalid brief),
// composer.brief.artist_reference, composer.plan.brief (the planner refused; its message is kept), composer.plan.format.
Result<PlanCard> planCardFromBrief(const SongBrief& b);
// MG-466 follow-up ("Edit plan" on the card): the MG-452 plan draft of the same plan - name from the title, the
// sections in order (name, bars), the opening key, tempo (whole BPM) and metre, the estimated duration as the target;
// the brief (when given) fills the free text, genre, mood, instruments and constraints through toPlanBrief, and the
// card decides key, tempo, metre, target and sections. Fields the card lacks keep orch::defaultPlanDraft() values;
// every kind of work stays enabled. Nothing is stored: the plan editor shows it as an unsaved draft.
orch::PlanDraft planDraftFromCard(const PlanCard& card, const std::optional<SongBrief>& brief);

}  // namespace mg::composer
