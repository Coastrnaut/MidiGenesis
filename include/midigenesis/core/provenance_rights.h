#pragma once
// MG-1060 (Round 8 F14-b) FR-008: study eligibility of a song from its provenance. An imported MIDI file (metadata
// `source` = `smf-import`) or song text (`song-text-import`, MG-3545) is not eligible for a study or a run of record
// unless a person marked its rights as `owned-shareable` (`source.rights`). Nothing sets that value automatically. Qt-free.
#include <string>

#include "midigenesis/core/score.h"

namespace mg {

inline constexpr const char* kSourceKey = "source";
inline constexpr const char* kSourceRightsKey = "source.rights";
inline constexpr const char* kOwnedShareable = "owned-shareable";

struct StudyEligibility {
    bool eligible = true;
    std::string reason;  // "" or imported_without_rights
};

StudyEligibility studyEligibility(const Composition& c);

// The song was read from a MIDI file or a song text (and may have been changed since).
bool readFromFile(const Composition& c);

}  // namespace mg
