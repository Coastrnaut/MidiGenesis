#pragma once
// MG-5345: the words that tell the states of AI work apart. The agent overlay, the approvals list and the check for colour-only
// states (cues.h) all read them here, so the check judges what a person sees.
#include <string_view>

namespace mg::tl {

// Behind the status of work that was prepared against an older version of the song (agent overlay, spoken arrangement).
inline constexpr std::string_view kOlderVersionWords = " (prepared against an older version)";

// The state of an entry in the approvals list; more words may follow.
inline constexpr std::string_view kApprovalWaitingWords = "waiting";
inline constexpr std::string_view kApprovalStaleWords = "stale: the song changed";

// The statuses that the overlay shows as they are stored: tasks and proposals of a run, a draft outside a run, an unreadable record.
inline constexpr std::string_view kOverlayStatusWords[] = {
    "queued",     "running",  "waiting_review", "staged",  "approved", "rejected", "interrupted", "uncertain", "candidate",
    "not_staged", "restaged", "withdrawn",      "applied", "done",     "failed",   "skipped",     "unreadable"};

}  // namespace mg::tl
