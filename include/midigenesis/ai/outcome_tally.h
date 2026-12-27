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
};

struct HeldFailure {
    std::string name;
    FailureKind kind = FailureKind::None;
    std::string code;
};

struct OutcomeTally {
    int denominator = 0;                                     // number of planned names
    std::map<OutcomeGroup, int> counts;                      // every group present; sum = denominator
    std::map<OutcomeGroup, std::vector<std::string>> units;  // each planned name in exactly one list (plan order)
    double keptShare = 0;                                    // counts[MusicKept] / denominator
    std::vector<std::string> mockUnits;
    std::vector<HeldFailure> heldFailures;
};

// In order: ok and music stored -> kept; ok -> answered without music; not sent and cancelled -> cancelled; not sent
// or failed before sending -> refused before sending; sent and possibly processed -> uncertain (held); any other sent
// failure -> answered without music.
OutcomeGroup classifyUnitOutcome(const UnitOutcome& u);
// Errors: outcome.tally_invalid (empty or oversized plan, a bad or duplicate planned name, an outcome for an unplanned
// or repeated name). Planned names without an outcome are not attempted.
Result<OutcomeTally> tallyOutcomes(const std::vector<std::string>& planned, const std::vector<UnitOutcome>& outcomes);

}  // namespace mg::ai
