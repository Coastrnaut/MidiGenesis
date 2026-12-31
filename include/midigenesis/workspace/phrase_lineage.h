#pragma once
// MG-3048: where a phrase (one track, some bars) of a song version came from: every earlier version in which its notes changed, who
// made it and how, the references declared for the song, and whether every version on the way back could be read. Nothing is stored;
// no prompt or transcript is read. Contract: specs/3048-mg-3048-cap-provenance-audit-revision-provenance-record-eng/contracts/. Qt-free.
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/reference_licence.h"
#include "midigenesis/workspace/service.h"

namespace mg::ws {

struct LineageStep {
    std::string revision;
    std::uint64_t sequence = 0;
    std::string author, authorType, role, model, operation, reason, createdAt;
    std::vector<std::string> parents;
    int notesAdded = 0, notesRemoved = 0;  // against the first parent
    bool operator==(const LineageStep&) const = default;
};

// MG-1628: who produced the phrase, read only from the steps the record lists: every assistant role once, in the order it
// first changed the phrase, and whether a person, an import (author type user, author "import") or the system changed it.
struct PhraseAuthors {
    std::vector<std::string> roles;
    bool person = false, imported = false, system = false;
    bool operator==(const PhraseAuthors&) const = default;
};
PhraseAuthors phraseAuthorsOf(const std::vector<LineageStep>& steps);

struct PhraseLineage {
    std::string revision, token;
    StableId track = 0;
    std::string trackName;
    int firstBar = 1, lastBar = 1;  // 1-based, both included
    int notes = 0;                  // of the phrase in this version
    std::vector<LineageStep> steps;  // oldest first
    PhraseAuthors authors;           // MG-1628: from `steps` only
    std::vector<LicenceDeclaration> references;
    int walked = 0;       // versions read
    bool closed = false;  // every version on the way back could be read and matched its recorded content
    std::string openAt, problem;  // when not closed: the version and what is wrong
};

// Errors: ws.lineage.track (the shown version has no such track), ws.lineage.bars (not in the song), ws.licence.unreadable. An earlier
// version that cannot be read is no error: the record is then open and names it.
Result<PhraseLineage> phraseLineage(WorkspaceService& service, const Snapshot& shown, StableId track, int firstBar, int lastBar);
// Checks a record against the workspace. Codes: lineage.step, .count, .references, .closed, .phrase, .roles (MG-1628: the
// authors are not the ones of the listed steps); the message names the version.
Status verifyPhraseLineage(WorkspaceService& service, const PhraseLineage& record);
Json phraseLineageJson(const PhraseLineage& record);

}  // namespace mg::ws
