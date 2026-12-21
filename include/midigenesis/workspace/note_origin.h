#pragma once
// MG-2802: where each note of a phrase came from: the version that last wrote it and, when a person accepted it from an assistant's
// candidate (in part, MG-508, or whole, MG-388), that candidate. Worked out from the stored versions; nothing is stored and no prompt is
// read. Contract: specs/2802-mg-2802-additions-mg-508-eng/contracts/note-origins.md. Qt-free.
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/workspace/service.h"

namespace mg::ws {

struct NoteOrigin {
    StableId note = 0;
    Tick start = 0;
    int bar = 1;  // 1-based, the bar in which it starts
    int pitch = 0;
    std::string version, author;  // the version that last wrote the note
    // Set together, only when an acceptance names the candidate and the candidate holds the note as it was accepted.
    std::string candidate, candidateHash, acceptedIn;
    bool changedSince = false;  // changed after it was accepted (by `version`)
    std::string unknown;        // not empty: "<version>: <reason>", a version on the way back cannot be read; nothing else is claimed
    bool operator==(const NoteOrigin&) const = default;
};

// Every note of the track that starts in the bars (1-based, both included), by start, pitch and number. Errors: ws.lineage.track,
// ws.lineage.bars.
Result<std::vector<NoteOrigin>> noteOrigins(WorkspaceService& service, const Snapshot& shown, StableId track, int firstBar, int lastBar);
Json noteOriginsJson(const std::vector<NoteOrigin>& origins);

}  // namespace mg::ws
