#pragma once
// MG-3798: served and pinned model names. Served = the model the provider says answered; pinned = the exact model the
// person or the run asked for. An output that describes a call must carry both (contracts/model-names.md of the feature).
#include <cstddef>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"

namespace mg::ai {

struct ModelNameFinding {
    std::string output;   // name of the output, as given by the caller
    std::string place;    // for example "records[2]"; "" = the top object
    std::string missing;  // "served" or "pinned"
    bool operator==(const ModelNameFinding&) const = default;
};
// Walks the whole document and reports every call entry that carries only one of the two names. Never repeats a value.
std::vector<ModelNameFinding> modelNameFindings(const std::string& output, const Json& document);

// "A" when only one name is known or both are equal, else "C, pinned A".
std::string modelNamesText(const std::string& served, const std::string& pinned);

// A model name as a provider reported it, cut to at most kModelNameMaxBytes bytes at a character boundary.
inline constexpr std::size_t kModelNameMaxBytes = 128;
std::string clipModelName(const std::string& name);

// MG-1329 FR-012: the line shown with a paid answer that was kept although another model wrote it (or the answer named
// none): both names, or that the model was not reported; the asked model is never given as the one that answered.
std::string otherModelText(const std::string& served, const std::string& asked);

}  // namespace mg::ai
