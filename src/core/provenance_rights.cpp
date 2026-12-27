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

std::optional<std::string> importOrigin(const Composition& c) {
    const auto source = c.metadata.find(kSourceKey);
    if (source == c.metadata.end()) return std::nullopt;
    return source->second.empty() ? std::string(kUnknownSource) : source->second;
}

void keepImportOrigin(Composition& to, const Composition& from) {
    const auto source = from.metadata.find(kSourceKey);
    if (source == from.metadata.end() || to.metadata.count(kSourceKey)) return;
    to.metadata[kSourceKey] = source->second;
    if (const auto rights = from.metadata.find(kSourceRightsKey); rights != from.metadata.end()) to.metadata[kSourceRightsKey] = rights->second;
}

}  // namespace mg
