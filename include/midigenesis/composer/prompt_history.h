#pragma once
// Prompt history (MG-450). Contract: specs/450-mg-450-prompt-history/contracts/prompt-history.md.
// The musician's own musical instructions (the MG-447 brief) are recorded each time work is started, in the song
// workspace's prompt_history table (migration 0008), with the source, the branch and the branch head version current at
// that moment. The history is user-authored data, independent of provider transcripts and audit (MG-490/MG-491): it
// exists with transcripts off, and erasing an entry touches nothing else. Search is an ASCII case-insensitive substring
// over the description and the structured fields; reuse returns the stored brief without starting anything; erasing
// (by the person only) removes the entry's text and fields from the workspace and keeps a dated marker, leaving every
// version, branch, session, task, candidate, proposal, decision, audit row and transcript unchanged. Earlier copies may
// remain in other entries, the brief, saved plans, composer sessions, a title or folder name, checkpoint drafts, backups
// and archives, also later ones; the erase notice says so (MG-4521). Part of mg_core: no Qt, no
// network.
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/composer/brief.h"
#include "midigenesis/core/result.h"
#include "midigenesis/workspace/service.h"

namespace mg::composer {

inline constexpr std::size_t kMaxPromptHistory = 5000;
inline constexpr std::size_t kMaxHistoryQueryBytes = 200;

struct PromptEntry {
    std::int64_t seq = 0;
    std::string source;  // plan | quick_start | reuse
    ws::BranchId branch;
    ws::RevisionId revision;
    ws::UtcTime createdAt;
    std::optional<ws::UtcTime> erasedAt;
    std::optional<SongBrief> brief;  // nullopt when erased or unreadable
    bool erased() const { return erasedAt.has_value(); }
};

// Records `b` (validated with the MG-447 rules) for `branch` with its current head. Errors: composer.history.source
// (not plan/quick_start/reuse), composer.history.full (maxEntries reached; nothing is removed), composer.brief.*,
// ws.service.read_only, ws.service.branch, ws.store.*.
Result<std::int64_t> recordPrompt(ws::WorkspaceService& service, std::string_view branch, const SongBrief& b, std::string_view source,
                                  std::size_t maxEntries = kMaxPromptHistory);
// Newest first.
Result<std::vector<PromptEntry>> listPrompts(ws::WorkspaceService& service);
// The search rule: ASCII case-insensitive substring of `query` in the description, genre, mood, instruments or
// constraints; an empty query matches every readable brief.
bool promptMatches(const SongBrief& b, std::string_view query);
// Matching readable entries, newest first; erased entries never match. Errors: composer.history.query (over 200 bytes,
// control characters, invalid UTF-8).
Result<std::vector<PromptEntry>> searchPrompts(ws::WorkspaceService& service, std::string_view query);
// The stored brief. Errors: composer.history.unknown, composer.history.erased, composer.history.unreadable.
Result<SongBrief> reusePrompt(ws::WorkspaceService& service, std::int64_t seq);
// Erases one entry's text and fields; returns the notice for the person. Errors: composer.history.not_permitted (not a
// person), composer.history.unknown, composer.history.erased, ws.service.read_only, ws.store.*.
Result<std::string> erasePrompt(ws::WorkspaceService& service, std::int64_t seq, const ws::Actor& who);

// MG-447 saveForDispatch on the workspace, then recordPrompt; the ticket is returned only when both succeeded, so a
// caller dispatches only after the brief is saved and recorded.
Result<BriefTicket> saveForDispatchAndRecord(ws::WorkspaceService& service, std::string_view branch, const SongBrief& b,
                                             std::string_view source);

}  // namespace mg::composer
