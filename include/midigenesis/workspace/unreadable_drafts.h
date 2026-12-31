// MG-4743 (contract specs/4743-mg-4743-damaged-draft-opens-accepted/contracts/unreadable-drafts.md): the drafts of a song that can't be
// read, for the person: which one, of which branch, when it was saved, and whether an older one stands in for it. Read only, Qt-free.
// Nothing here holds a reader while it calls the service: a song file allows one at a time (ws.store.busy).
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/service.h"

namespace mg::ws {

struct UnreadableDraftNote {
    CheckpointRecord record;       // the first one of its branch that holds the draft: that is when the text was saved
    std::string branch;            // the branch's name
    bool archived = false;         // of the branch: nobody can switch to it
    bool damaged = true;           // false: the bytes are whole, but they are no draft
    std::optional<UtcTime> older;  // when the older draft that the branch offers instead was first saved
};

// The unreadable drafts of `branch` that are newer than the one it offers, each once, newest first. `restored` is the answer of
// restoredTexts for the branch; without unreadable drafts in it nothing is read. Errors: ws.service.branch, ws.store.*.
Result<std::vector<UnreadableDraftNote>> unreadableDrafts(WorkspaceService& service, std::string_view branch, const RestoredTexts& restored);

// Every damaged draft of the song, on every branch and also under newer records, newest first. Reads each different draft: ask only
// for a song that is known to be damaged, and not on the window's thread. Errors: ws.store.*.
Result<std::vector<UnreadableDraftNote>> damagedDrafts(WorkspaceService& service);

inline constexpr std::size_t kUnreadableDraftsNamed = 3;  // the others are counted
// The warning: each draft, the older one that stands in for it, and the version that is heard. Empty without drafts.
std::string unreadableDraftsText(const std::vector<UnreadableDraftNote>& drafts, std::string_view shownBranch, std::uint64_t sequence);
// The same in a few words, for the status line.
std::string unreadableDraftsStatus(const std::vector<UnreadableDraftNote>& drafts);
// When the look at the drafts itself fails: nothing of them is shown, and the song opens all the same.
std::string uncheckedDraftsText(const std::string& reason, std::uint64_t sequence);
std::string uncheckedDraftsStatus();

}  // namespace mg::ws
