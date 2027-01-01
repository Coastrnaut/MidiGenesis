// MG-1638 (CAP-0229 AC-3): what a reopen restored as the unsaved song-text draft, read-only. The song that is heard is
// always the accepted version; the draft is only labelled (none, compiles, broken or unreadable), never compiled into it.
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/service.h"

namespace mg::ws {

enum class DraftReopenState { None, Compiles, Broken, Unreadable };
std::string_view draftReopenStateName(DraftReopenState s);  // none | compiles | broken | unreadable

// The draft key the studio's song-text editor saves and restores.
inline constexpr const char* kSongTextDraftKey = "mgl.source";

struct DraftReopenReport {
    DraftReopenState state = DraftReopenState::None;
    std::optional<int> line, column;  // Broken only: the first error (lowest line, then column; errors only)
    std::string firstError;           // Broken only: its message, terminal-safe
    RevisionId acceptedRevision;      // the accepted version: the song that is heard
    std::uint64_t acceptedSequence = 0;
    std::string sentence;   // plain sentences for the studio, no file paths; empty for None
    bool unchecked = false;  // of draftReopenFailure: the check itself failed
    std::string songHeard;  // the end of `sentence` that names the accepted version: " The song you hear is version #3."
};

// Reads the newest typed text of `branch` (storedDrafts: a start mark hides nothing) and checks its song-text draft (parse, then compile) without writing anything.
// `heard` is the version the window shows when that is not the newest one (a damaged newest version, MG-4049). None: no
// draft, a blank one, or a text that was applied (this version holds its plan, or a version was made from it since). Unreadable: the
// newest stored draft is no draft bundle or its bytes are damaged, also when an older one can be read. Call it before the session's own start checkpoint, which is then
// the latest one. It holds no reader while it asks the service: a song file allows one at a time (ws.store.busy).
// Errors: ws.service.branch, ws.store.*, and ws.blob.*, ws.envelope.* of the version.
Result<DraftReopenReport> draftReopenReport(WorkspaceService& service, std::string_view branch = "main", const Snapshot* heard = nullptr);
// The same for the text that a window puts into the editor: with an unreadable newest draft that is the older one that can be read
// (MG-4743 names the unreadable one). Unreadable only when there is no older one.
Result<DraftReopenReport> restoredDraftReport(WorkspaceService& service, std::string_view branch, const Snapshot* heard = nullptr);
// What a window says when that check failed: Unreadable, with the reason and the version that is heard.
DraftReopenReport draftReopenFailure(const Snapshot& heard, const Error& why);

}  // namespace mg::ws
