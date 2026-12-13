// MG-1060 study eligibility (see provenance_rights.h).
#include "midigenesis/core/provenance_rights.h"

namespace mg {

StudyEligibility studyEligibility(const Composition& c) {
    auto src = c.metadata.find(kSourceKey);
    if (src == c.metadata.end() || (src->second != "smf-import" && src->second != "song-text-import")) return {};
    auto rights = c.metadata.find(kSourceRightsKey);
    if (rights != c.metadata.end() && rights->second == kOwnedShareable) return {};
    return {false, "imported_without_rights"};
}

}  // namespace mg
