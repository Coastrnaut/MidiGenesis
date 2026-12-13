// MG-1060 study eligibility (see provenance_rights.h).
#include "midigenesis/core/provenance_rights.h"

namespace mg {

StudyEligibility studyEligibility(const Composition& c) {
    if (!readFromFile(c)) return {};
    auto rights = c.metadata.find(kSourceRightsKey);
    if (rights != c.metadata.end() && rights->second == kOwnedShareable) return {};
    return {false, "imported_without_rights"};
}

bool readFromFile(const Composition& c) {
    const auto source = c.metadata.find(kSourceKey);
    return source != c.metadata.end() && (source->second == "smf-import" || source->second == "song-text-import");
}

}  // namespace mg
