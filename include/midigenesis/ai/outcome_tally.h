#pragma once
// Outcome tally of planned musical units (MG-2354). Pure C++20 in the composition core: every planned unit is counted
// once in exactly one group, so a summary can never report a share of successful answers as if it were the share of
// the plan. Names, groups, kinds and codes only: no prompt, answer or credential text is kept.
#include <map>
#include <string>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/core/result.h"

namespace mg::ai {

enum class OutcomeGroup { MusicKept, AnsweredNoMusic, UncertainHeld, RefusedBeforeSend, Cancelled, NotAttempted };
// music_kept | answered_no_music | uncertain_held | refused_before_send | cancelled | not_attempted
std::string outcomeGroupName(OutcomeGroup g);

inline constexpr std::size_t kMaxUnitNameBytes = 200;
inline constexpr std::size_t kMaxPlannedUnits = 10000;

// One planned unit's last attempt.
struct UnitOutcome {
    std::string name;             // 1..200 bytes, unique within a tally, must be planned
    StructuredResponse response;  // the unit's last attempt
    bool sent = false;            // the last attempt left this computer
    bool musicStored = false;     // the caller validated and stored the music
    bool mock = false;            // the response came from a mock or replay provider
    bool uncertain = false;       // the caller knows that the attempt may have been processed: held, whatever the failure's kind
    std::vector<UnitOutcome> earlier;  // the unit's attempts before this one, oldest first; their names aren't read
};

struct HeldFailure {
    std::string name;
    FailureKind kind = FailureKind::None;
    std::string code;
    bool last = false;  // the unit's last attempt, not an earlier one
};

struct OutcomeTally {
    int denominator = 0;                                     // number of planned names
    std::map<OutcomeGroup, int> counts;                      // every group present; sum = denominator
    std::map<OutcomeGroup, std::vector<std::string>> units;  // each planned name in exactly one list (plan order)
    double keptShare = 0;                                    // counts[MusicKept] / denominator
    std::vector<std::string> mockUnits;
    std::vector<HeldFailure> heldFailures;  // every held attempt, the earlier ones of a unit first
    std::vector<HeldFailure> notProcessed;  // attempts that were sent and not processed (sentButNotProcessed): their worst case stays booked
};

// In order: ok and music stored -> kept; ok -> answered without music; `uncertain` -> uncertain (held); not sent and cancelled, or
// batch.canceled -> cancelled; not sent, batch.expired or failed before sending -> refused before sending; sent and possibly processed -> uncertain (held); any other sent
// failure -> answered without music. A unit with a batch code was sent all the same: `notProcessed` names it, and a text must not call it unsent.
OutcomeGroup classifyUnitOutcome(const UnitOutcome& u);
// Errors: outcome.tally_invalid (empty or oversized plan, a bad or duplicate planned name, an outcome for an unplanned
// or repeated name). Planned names without an outcome are not attempted.
Result<OutcomeTally> tallyOutcomes(const std::vector<std::string>& planned, const std::vector<UnitOutcome>& outcomes);

// The words a person reads, always over the plan (FR-004).
inline constexpr const char* kAnsweredNoMusicWords = "No usable music: the provider refused, or its answer had none.";
// "12 songs planned, 8 kept, 1 earlier or last request may have been charged."
std::string outcomeSummary(const OutcomeTally& t, const std::string& one, const std::string& many);
// "8 of 12 kept", with ", 3 of them mock" when the tally holds mock units
std::string keptShareText(const OutcomeTally& t);

}  // namespace mg::ai
