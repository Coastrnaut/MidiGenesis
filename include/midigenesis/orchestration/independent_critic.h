#pragma once
// Independent critic role (MG-216). Contract: specs/216-mg-216-independent-critic/contracts/critic-api.md.
// Reviews the actual score through registered symbolic metrics only: each metric is localized (MG-272) to bar, track
// and phrase slices, and every slice that deviates from the typical value of its kind becomes a structured,
// actionable finding with its bars, track, measured value, typical value, deviation, severity, confidence, supporting
// note ids, a suggested role and an advisory suggestion. Metrics that cannot be computed are reported as unknowns,
// never as zero or as problems. The critic hears nothing: it renders no audio and claims no listening; findings state
// measurements, not taste. It is independent of the proposing roles: its only input is a CriticInput built from the
// score and the intent constraints (no plan rationales, pending changes, history or role output), and any context the
// caller passes explicitly is recorded and never changes the findings. Findings convert to the MG-281
// "midigenesis.critique" v1 schema. It proposes no change and needs no lock handling beyond marking locked material.
// Offline and deterministic; an enabled provider may add a short commentary over the findings, rejected when it claims
// to hear audio. Part of mg_core (ADR 0003).
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/evolution/critic_guided.h"
#include "midigenesis/orchestration/critique_check_guard.h"
#include "midigenesis/orchestration/prompt_kit.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/state.h"

namespace mg::orch {

inline constexpr const char* kIndependentCriticRole = "independent_critic";
inline constexpr std::size_t kMaxCriticFindings = 64;
inline constexpr std::size_t kMaxCriticContext = 8;
inline constexpr std::size_t kMaxCriticContextBytes = 2000;

// The complete input of the critic. Built only from the score of record and the intent constraints; the caller may add
// explicit context strings (e.g. a proposal rationale it wants critiqued alongside), which are recorded, passed to an
// enabled provider as context, and never used by the offline findings.
struct CriticInput {
    Composition score;
    std::vector<IntentConstraint> constraints;
    std::vector<std::string> context;  // explicit, at most 8 entries of at most 2000 bytes
};
CriticInput criticInputFrom(const Snapshot& snapshot);

// True when the text claims to have heard or listened to audio ("heard", "listen", "sounds ", "audible", "by ear", ...).
bool claimsListening(const std::string& text);

struct CriticOptions {
    std::vector<std::string> metrics;  // registered metric ids; empty = the default set (MG-281 offline critic metrics)
    double flagThreshold = 0.15;       // MG-272 localization threshold on the normalized scale
    std::size_t maxFindings = kMaxCriticFindings;
    // MG-625: when set and a provider is enabled, the provider is asked for an MGL statement diff (mg.critic.mgl_diff/1)
    // citing the findings as facts F1..Fn instead of a prose commentary. The diff is checked and reported, never applied.
    std::string planMgl;
    std::string planRevision;          // the revision the diff must name as base_revision
    std::vector<std::string> locks;    // locked statement keys or names the diff must not touch
};
std::vector<std::string> defaultCriticMetrics();

struct CriticFinding {
    std::string id;              // "<metric>@<kind><index>"
    evo::CritiqueArea area = evo::CritiqueArea::Melody;
    std::string metric;
    std::string kind;            // bar | track | phrase
    int bar = 1;                 // first bar, 1-based
    int bars = 1;                // number of bars
    std::string track;           // track name for track slices, else ""
    int trackIndex = -1;
    double value = 0, typical = 0, deviation = 0;
    double severity = 0;         // flag confidence, 0..1
    double confidence = 0;       // slice confidence, 0..1
    std::vector<StableId> noteIds;  // at most 32
    bool locked = false;         // the region holds only locked material (a revision cannot change it)
    std::string suggestedRole;   // the specialist whose area matches
    std::string text;            // what was measured, where
    std::string suggestion;      // advisory, never applied
};

struct CriticUnknown {
    std::string metric;
    std::string reason;
};

struct CriticReport {
    std::vector<CriticFinding> findings;  // severity desc, then metric order, then slice order
    std::vector<CriticUnknown> unknowns;
    std::vector<std::string> metrics;     // metrics evaluated
    std::vector<std::string> inputs;      // what the critic read: "score", "intent constraints", "explicit context (n)"
    std::vector<std::string> context;     // explicit context as received
    std::string basis;                    // the honest statement of what the critique rests on
    std::string summary, commentary;
    // MG-625: the provider's MGL diff when planMgl was given: the checked changes, or why the reply was not used.
    bool diffRequested = false;
    std::vector<CriticDiffChange> diff;
    std::vector<std::string> diffReasons;
    Provenance provenance;
    bool truncated = false;
    std::string error;  // orch.critic.bad_options | orch.critic.empty_score
    // MG-747: accepted commentary checked against the critique's facts (marked, never removed; state empty without
    // commentary), and each accepted diff change's expected claims. Serialised only when present.
    CommentaryCheck commentaryCheck;
    std::vector<CritiqueCheck> diffCheck;
};

CriticReport critique(const CriticInput& input, const CriticOptions& options = {}, const RoleContext& ctx = {});
Json criticReportToJson(const CriticReport& report);
// The findings as an MG-281 critique (schema midigenesis.critique v1). The source is always offline: findings never
// come from a provider, only the optional commentary does.
evo::Critique toCritique(const CriticReport& report);

}  // namespace mg::orch
