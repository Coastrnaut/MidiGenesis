#pragma once
// Listening to an earlier version (MG-2479, extends MG-386). Contract: specs/2479-mg-2479-extends-mg-386-revision-restore/contracts/revision-audition.md.
// An audition is a read-only source for the transport: the music of one stored version, a label that names it and the place
// to return to. The song, its history, its undo steps and its branches stay as they are; restoring stays a separate step
// (revision_restore.h). The library never owns the transport: the playback position is a plain value passed in and out.
// Nothing here writes. Part of mg_core: no Qt, no network, no filesystem.
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/service.h"

namespace mg::ws {

struct PlaybackPosition {
    Tick tick = 0;
    bool playing = false;
    bool operator==(const PlaybackPosition&) const = default;
};

struct Audition {
    Snapshot version;           // verified content of the version heard
    Composition score;          // its music, for the transport
    std::string label;          // "Listening to version 2 of main, saved 2026-12-31T..." (+ " (the current version)")
    PlaybackPosition resumeAt;  // where the song was when the audition began
    bool isHead = false;        // the version heard is the branch's current one
};

struct AuditionEnd {
    Snapshot head;              // the song as it is now, with every change stored during the audition
    Composition score;
    PlaybackPosition resumeAt;
};

// `target`: a version id (any branch), a branch name or id (its head) or a named version, as for a restore. Errors:
// ws.restore.unknown, ws.service.branch, ws.blob.*, ws.envelope.*, ws.version.content, ws.store.*. The current version of
// the branch need not be readable, so an earlier one can still be heard when the current one is damaged.
Result<Audition> beginAudition(WorkspaceService& service, std::string_view branch, std::string_view target, PlaybackPosition now);
// Reads the branch's head now. Errors: ws.service.branch, ws.blob.*, ws.envelope.*, ws.store.*.
Result<AuditionEnd> endAudition(WorkspaceService& service, std::string_view branch, const Audition& audition);

// What looking back must leave alone. Two equal states: nothing was stored on any branch and playback did not move.
struct BrowseState {
    std::string headToken, branchId;
    std::size_t undoDepth = 0;
    PlaybackPosition position;
    std::size_t versionCount = 0;                                    // versions on every branch of the song
    std::vector<std::pair<std::string, std::string>> branchHeads;    // every branch id with its head ("" = empty)
    bool operator==(const BrowseState&) const = default;
};
Result<BrowseState> browseState(WorkspaceService& service, std::string_view branch, PlaybackPosition now);
bool sameBrowseState(const BrowseState& a, const BrowseState& b);

}  // namespace mg::ws
