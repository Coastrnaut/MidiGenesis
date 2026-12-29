#pragma once
// MG-2901: which stored drafts the song's versions took. A version is stored first and its decision record in a second write
// (the composer session's state, the accepted record of `studio proposals`). A stop between the two is worked out here from
// what the version already names; nothing is written and nothing is sent. The notes are never compared, so a later edit or an
// undo changes nothing. Contract: specs/2901-mg-2901-additions-mg-561-pcps/contracts/decided-drafts.md.
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/session_record.h"
#include "midigenesis/workspace/store.h"

namespace mg::ws {

struct TakenDraft {
    RevisionId version;           // the version that took the draft
    std::uint64_t sequence = 0;   // its number in the song
    BranchId branch;
    UtcTime at;
    bool chosenParts = false;     // only parts chosen in Candidate decisions (MG-508): `studio proposals` keeps those staged
};
struct UnnamedApproval {
    std::uint64_t replaced = 0;   // the number of the version that it replaced
    BranchId branch;
};
struct DecidedDrafts {
    std::map<RevisionId, std::vector<TakenDraft>> taken;  // by draft, oldest first
    std::vector<UnnamedApproval> unnamed;                 // approvals of older programs, or of music that had no stored draft
    std::set<RevisionId> rejected;                        // drafts that are rejected now, wherever that was decided (MG-2900)
};

// Counts: an approval that names its draft (MG-4147), a promotion (MG-508, MG-2011), and a promotion limited to tracks or bars,
// which its scope text names (a scope cut at 2000 bytes can't be told from an ordinary limited merge and doesn't count).
// An ordinary merge doesn't count. Errors: ws.store.*, ws.decided.damaged (a commit record that can't be read; never guessed).
Result<DecidedDrafts> decidedDrafts(StoreReader& reader);

inline constexpr const char* kUnknownProposal = "unknown";  // it can't be told whether the change is in the song

// Corrects the waiting proposals (staged, restaged) of a saved session on `branch`; the first that holds: "applied" (its draft
// was taken), "rejected" (its draft is rejected now: the stop came between that record and the session's), "withdrawn" (another waiting draft was taken by a version newer than the one it was made on), "unknown" (an
// approval that names no draft replaced the version it was made on). Every other status is kept. Returns how many changed.
int correctDecided(SessionRecord& session, const DecidedDrafts& decided, const BranchId& branch);

}  // namespace mg::ws
