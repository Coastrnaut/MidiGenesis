#pragma once
// Recovery take (MG-3816). Contract: specs/3816-mg-3816-recovery-last-approved-take/contracts/recovery-take.md.
// What the recovery question says about the music: the last take the person approved on the opened branch and exactly
// what changed between it and the stored version. A take is a version stored by an approval (assistant result, candidate,
// workbench, part of a candidate) or by promoting a candidate; the newest one counts, also when it was undone later.
// Reads only: no write, no provider. Part of mg_core: no Qt, no network.
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/candidate_note_diff.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/utc_time.h"

namespace mg::orch {

inline constexpr std::size_t kRecoveryTakeSearch = 1000;  // versions searched, newest first
inline constexpr std::size_t kRecoveryTakeLines = 200;    // changed notes listed

struct RecoveryTake {
    bool found = false;
    bool searchedAll = true;  // false: the branch has more versions than were searched
    ws::RevisionId revision;  // the take (found only, also below)
    std::uint64_t number = 0;
    std::string label;
    ws::UtcTime approvedAt;
    NoteDiff notes;                   // take -> stored version
    std::vector<std::string> others;  // other kinds of change: "tracks", "chords", ... , "note details"
};

// `head`: the stored version the person would continue from. Errors: ws.service.*, ws.blob.*, ws.envelope.*, ws.store.*,
// pianoroll.proposal_*.
Result<RecoveryTake> lastApprovedTake(ws::WorkspaceService& service, const ws::Snapshot& head);

// The sentences shown; `when` is the approval time as the person reads it.
std::string recoveryTakeText(const RecoveryTake& t, std::string_view when);
std::string recoveryTakeFailure(std::string_view code);  // the take could not be read or compared
// One line per changed note, at most kRecoveryTakeLines, then how many more there are; empty when no note changed.
std::string recoveryTakeDetails(const RecoveryTake& t);

}  // namespace mg::orch
