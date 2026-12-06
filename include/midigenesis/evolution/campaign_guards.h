#pragma once
// MG-671 (R6-012) recurrence ceilings and guards on campaigns. One check used by the plain campaign (MG-129) and the
// staged campaign (MG-282): the exact recurrence of the song's melody line against an optional plan ceiling (the
// campaign's or job's `theme.recurrenceCeiling`) plus the hard song-scope bands of the MG-622 melody guards
// (mg.melody_guards.v1). With the guard on, a flagged candidate is rejected inside the search (it scores -1, below
// every composite score in 0..1) and recorded; nothing is repaired. With the guard off nothing is rejected and the
// candidates that would have been flagged are recorded. Pure C++20, no Qt, no network, deterministic.
#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::evo {

inline constexpr const char* kCampaignGuardsVersion = "mg.campaign_guards.v1";
inline constexpr std::size_t kExactRecurrenceWindow = 4;
inline constexpr std::size_t kMaxFlaggedListed = 64;
inline constexpr const char* kRecurrenceCeilingCode = "evolve.guard.recurrence_over_ceiling";
inline constexpr const char* kNoCeilingNote = "no recurrence ceiling declared";
inline constexpr double kFlaggedScore = -1.0;

// Share of the 4-note windows of a line (one window per start note) whose content occurs more than once in the line:
// the four exact pitches and the three onset gaps inside the window, every onset snapped to the nearest sixteenth note
// (ppq / 4) first. No transposition. Durations are not compared: the humanizer moves onsets by up to 20 ticks and
// scales durations by 0.6..1.2, so a literal tick comparison never matches. Fewer than 4 notes: unknown.
struct ExactRecurrence {
    bool known = false;
    double value = 0.0;
    std::size_t windows = 0, recurring = 0;
};
ExactRecurrence exactRecurrenceOfLine(const std::vector<Note>& line, int ppq = 480);
// The line every melody metric uses (analysis::melodyNotes, MG-617), at the composition's PPQ.
ExactRecurrence exactRecurrence(const Composition& c);

// `theme` object {"recurrenceCeiling": 0..1}. A null/absent value gives nullopt. Errors: campaign.bad_theme.
Result<std::optional<double>> parseThemeCeiling(const Json& theme, const std::string& where);
Json themeJson(double ceiling);

struct CampaignGuardVerdict {
    bool flagged = false;  // over the ceiling or a hard melody guard fails
    ExactRecurrence recurrence;
    bool overCeiling = false;
    std::vector<std::string> codes;  // kRecurrenceCeilingCode first, then MG-622 reject codes
};
// `metrics`: analysis::computeMetrics(c) (passed in so the score's metrics are reused).
CampaignGuardVerdict campaignGuardVerdict(const Composition& c, const std::vector<analysis::MetricResult>& metrics,
                                          std::optional<double> ceiling);

struct FlaggedEvaluation {
    std::size_t evaluation = 0;  // 0-based order of evaluation in this guard's search
    ExactRecurrence recurrence;
    std::vector<std::string> codes;
};

// Records the flagged evaluations of one search and wraps its score.
class CampaignGuard {
public:
    CampaignGuard(bool on, std::optional<double> ceiling, std::string ceilingSource);
    // Score function for evolve / critiqueGuidedSearch: composite(metrics) when not flagged or when the guard is off,
    // kFlaggedScore when flagged and the guard is on. Every flagged evaluation is recorded. The returned function
    // refers to this object, which must outlive it.
    std::function<double(const Composition&)> wrap(std::function<double(const std::vector<analysis::MetricResult>&)> composite);
    bool on() const { return on_; }
    const std::optional<double>& ceiling() const { return ceiling_; }
    std::size_t flaggedTotal() const { return total_; }
    const std::vector<FlaggedEvaluation>& flagged() const { return listed_; }
    // Guard block: state, version, melodyGuards, ceiling, ceilingSource, note, selected, flagged[], flaggedTotal.
    Json toJson(const std::string& selectedId, const CampaignGuardVerdict& selected) const;

private:
    bool on_ = true;
    std::optional<double> ceiling_;
    std::string source_;
    std::size_t evaluations_ = 0, total_ = 0;
    std::vector<FlaggedEvaluation> listed_;
};

}  // namespace mg::evo
