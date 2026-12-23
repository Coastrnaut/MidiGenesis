#pragma once
// MG-1567 (CAP-0200 AC-1): who wrote each note, person or model, folded from the stored version history. A version gives
// its author only to the notes it added or changed (track, start, length, pitch, velocity, articulation, motif); every
// other note keeps the author it had. Display state only: nothing is written to the song or the workspace, and no
// provider is contacted. Part of mg_core: no Qt.

#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/workspace/approval_author.h"

namespace mg::ws {
class WorkspaceService;
}

namespace mg::roll {

enum class NoteAuthor { Unknown, Person, Model };

// One version of the song, oldest first in a list. `restores`: index of an earlier list entry whose content this version
// brings back (restore, undo, redo); restored notes take the author they had there. MG-4428: `personNotes`: notes that the
// person wrote or changed in a version that is otherwise the model's; of these, the ones this version adds or changes are
// the person's.
struct AuthoredVersion {
    Composition song;
    NoteAuthor author = NoteAuthor::Unknown;
    std::optional<std::size_t> restores;
    std::vector<StableId> personNotes = {};
};

struct NoteAuthorship {
    bool known = false;      // false: no version history (detached song); nothing is marked
    bool truncated = false;  // more versions exist than were read (the newest 1000)
    std::map<StableId, NoteAuthor> notes;  // notes of the newest version only
    NoteAuthor of(StableId note) const;     // Unknown when not listed
    bool operator==(const NoteAuthorship&) const = default;
};

struct TrackAuthorship {
    int person = 0, model = 0, unknown = 0;
    bool operator==(const TrackAuthorship&) const = default;
};

// MG-4428: the notes of `after`, ascending, that a version storing it over `before` adds or changes (the rule of the marks:
// track, start, length, pitch, velocity, articulation, motif; a lock is no change).
std::vector<StableId> changedNotes(const Composition& before, const Composition& after);

// Folds `oldestFirst` (at least one entry; empty gives known = false).
NoteAuthorship noteAuthorship(const std::vector<AuthoredVersion>& oldestFirst, bool truncated = false);
TrackAuthorship trackAuthorship(const NoteAuthorship& a, const Composition& song, StableId track);

// "AI" (model), "?" (unknown), "" (person): the text mark before a note's label.
std::string_view authorMark(NoteAuthor a);
// "written by a model", "written by a person", "author unknown".
std::string_view authorWords(NoteAuthor a);
// "Track Lead: 13 notes by a person, 3 by a model" (zero counts left out, "no notes" when empty), plus
// " (read from the newest 1000 versions)" when truncated; without history "Authorship unknown: the song has no
// version history".
std::string trackAuthorshipText(const NoteAuthorship& a, const Composition& song, StableId track);

// Reads the first-parent history of `branch` (newest 1000 at most) through the service's read calls and folds it.
// Agent versions and versions recording a provider model are the model's; person (User) versions the person's; system
// versions (imports, creation) unknown. Caches the fold per head revision: unchanged head, no read; a head whose
// history contains the cached head reads only the new versions.
class AuthorshipTracker {
public:
    static constexpr std::size_t kMaxVersions = 1000;
    // `shown`: the song on screen when it differs from the stored head (the person's edit not yet stored); it is folded
    // as one more person version on top (never cached).
    // MG-4146 (AC-5): `lookup` (optional) reads the person's approvals stored without a provider (a model's work applied
    // before the model was named): Model, Person or Unknown from the kept candidate; asked once per version folded.
    // MG-4428: it also names the person's notes of an edited candidate; without an answer such a version's notes are Unknown.
    Result<NoteAuthorship> update(ws::WorkspaceService& service, std::string_view branch, const Composition* shown = nullptr,
                                  const ws::ApprovalAuthorLookup& lookup = {});
    void reset();

private:
    std::string head_;                      // revision id of the folded head
    std::vector<std::string> ids_;          // folded revision ids, oldest first
    std::vector<AuthoredVersion> versions_;  // folded versions (songs kept for restore targets)
    NoteAuthorship result_;
};

}  // namespace mg::roll
