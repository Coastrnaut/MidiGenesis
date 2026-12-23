#pragma once
// MG-1060 (Round 8 F14-b) FR-008: study eligibility of a song from its provenance. An imported MIDI file (metadata
// `source` = `smf-import`) or song text (`song-text-import`, MG-3545) is not eligible for a study or a run of record
// unless a person marked its rights as `owned-shareable` (`source.rights`). Nothing sets that value automatically. Qt-free.
#include <optional>
#include <string>

#include "midigenesis/core/score.h"

namespace mg {

inline constexpr const char* kSourceKey = "source";
inline constexpr const char* kSourceRightsKey = "source.rights";
inline constexpr const char* kOwnedShareable = "owned-shareable";
inline constexpr const char* kUnknownSource = "unknown";  // MG-4036: the origin named for a `source` that cannot be read

struct StudyEligibility {
    bool eligible = true;
    std::string reason;  // "" or imported_without_rights
};

StudyEligibility studyEligibility(const Composition& c);

// The song was read from a MIDI file or a song text (and may have been changed since).
bool readFromFile(const Composition& c);

// MG-4036: where the song came from, for the question before a send: unset = the person's own song (no `source`); else the
// value of `source`. A `source` that is there but says nothing (empty, or no text in the file) gives kUnknownSource: a song
// whose origin cannot be read counts as imported.
std::optional<std::string> importOrigin(const Composition& c);

// MG-4036: `to` holds notes of `from`. When `from` is imported and `to` has no `source`, `to` takes the `source` and the
// `source.rights` of `from`. Else nothing changes: an own song keeps its bytes, and an imported song keeps its own origin.
// Every place that builds a new song and keeps notes of an old one calls this.
void keepImportOrigin(Composition& to, const Composition& from);

}  // namespace mg
