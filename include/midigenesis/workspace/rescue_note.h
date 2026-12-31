// MG-1624 (CAP-0225 AC-6): what a one-version export (project file, MIDI, score text) leaves behind in the song workspace:
// the other stored versions (each counted once, on whichever branch), the drafts and other branches, the saved song-text
// drafts that no version holds, and the proposals waiting for review. The person may delete the folder after reading it, so
// it never says that nothing is left when something could not be read or counted. Read-only; nothing is stored. The
// whole-song archive keeps all of it and carries no note.
#pragma once

#include <cstddef>
#include <optional>
#include <string>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/workspace/service.h"

namespace mg::ws {

struct RescueNote {
    std::size_t otherVersions = 0;     // distinct stored versions except the exported one, the empty first one included
    std::size_t otherBranches = 0;     // branches other than main, not archived
    std::size_t pendingProposals = 0;  // proposals waiting for review
    std::size_t savedDrafts = 0;       // branches whose newest song-text draft is not the plan of the version there
    std::size_t unreadableDrafts = 0;  // saved drafts that can't be read, on any branch and of any age
    bool complete = true;              // false: more may be stored than was counted (the text says so)
    std::string text;                  // plain sentences; never empty
};

// `exported`: the stored version the file holds; nullopt when the file holds a change that no version holds yet. The empty
// version every song starts with is counted, but as the only other version it is not named: nothing is lost with it.
// Errors: the service's and store's read errors.
Result<RescueNote> rescueNote(WorkspaceService& service, const std::optional<RevisionId>& exported);
// {"other_versions": a, "other_branches": b, "pending_proposals": c, "saved_drafts": d, "unreadable_drafts": e,
//  "complete": true, "text": "..."}
Json rescueNoteJson(const RescueNote& note);
// FR-003 (never silent): the line printed when the note itself could not be built: "could not be built: <message>".
std::string rescueNoteFailedText(const Error& error);
// The note's JSON when it was built, else {"error": code, "text": rescueNoteFailedText(error)}.
Json rescueNoteResultJson(const Result<RescueNote>& note);

}  // namespace mg::ws
