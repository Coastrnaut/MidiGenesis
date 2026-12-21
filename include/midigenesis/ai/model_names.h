#pragma once
// MG-3798: served and pinned model names. Served = the model the provider says answered; pinned = the exact model the
// person or the run asked for. An output that describes a call must carry both (contracts/model-names.md of the feature).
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

}  // namespace mg::ai
