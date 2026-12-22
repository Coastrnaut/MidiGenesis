#pragma once
// MG-2472 (extends MG-374): a read-only review over a song and the durable critique loop's stored records. Contract:
// specs/2472-mg-2472-extends-mg-374-critique-revision-loop-r8-199/contracts/critique-loop-review.md. It names missing
// context (cadence points with no chord), resolves superseded intent constraints (a hard one is never dropped silently),
// lists rolled-back rounds and reopens one as its stored transaction (never staged or applied here), maps every round to
// kept or unheard, and counts edits a round made to intentional chromatic notes. MG-374 records and loop behaviour are
// unchanged. Part of mg_core: no Qt, no network.
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/durable_critique.h"
#include "midigenesis/orchestration/state.h"

namespace mg::orch {

struct MissingContextItem {
    std::string kind;     // "unmapped_cadence"
    int bar = 1;          // 1-based
    std::string section;  // section label, "" without sections
    bool operator==(const MissingContextItem&) const = default;
};
// Each section's last bar (or the song's last bar without sections) that no chord event overlaps.
std::vector<MissingContextItem> criticMissingContext(const Composition& score);

struct SupersededConstraint {
    IntentConstraint constraint;
    std::string replacedBy;  // id of the later constraint
};
struct ConstraintConflict {
    IntentConstraint earlier, later;  // earlier is hard; both stay chosen
};
struct ConstraintResolution {
    std::vector<IntentConstraint> chosen;  // input order
    std::vector<SupersededConstraint> superseded;
    std::vector<ConstraintConflict> conflicts;
};
// A later constraint of the same kind (kind Other never matches) replaces an earlier soft one; an earlier hard one is
// kept and the pair is reported as a conflict.
ConstraintResolution resolveIntentConstraints(const std::vector<IntentConstraint>& constraints);

struct RejectedRound {
    int round = 0;
    std::string finding, patchHash, reason;
};
std::vector<RejectedRound> rejectedRoundHistory(const CritiqueLoopState& state);

struct ReopenedRound {
    mgl::Transaction transaction;
    std::string baseToken;
};
// Errors: orch.critique.review.round (no such round), orch.critique.review.kept (the round was kept),
// orch.critique.review.patch (the bytes' content hash differs from the round's patch hash, or they do not load).
Result<ReopenedRound> reopenRejectedRound(const CritiqueLoopState& state, int round, std::string_view patchBytes);

struct RoundStatus {
    int round = 0;
    std::string status;  // kept | unheard
    bool operator==(const RoundStatus&) const = default;
};
std::vector<RoundStatus> critiqueRoundStatuses(const CritiqueLoopState& state);

struct FalseEdit {
    StableId note = 0;
    std::string track;
    int pitchBefore = 0;
    int pitchAfter = -1;  // -1 = removed
};
// Notes of pitched tracks (not drums or percussion, not channel 10) outside the declared key of `before` that are
// intentional (listed ids, or any out-of-key note when chromaticism is "passing") and that `after` removed or changed in
// pitch, start or duration.
std::vector<FalseEdit> falseChromaticEdits(const Composition& before, const Composition& after,
                                           const std::vector<StableId>& intentional, const std::string& chromaticism);

}  // namespace mg::orch
