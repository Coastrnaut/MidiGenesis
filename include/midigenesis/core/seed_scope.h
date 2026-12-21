// MG-3832: what a seed covers and what it does not, one sentence each. The report of `studio reproduce` and the export
// manifest use the same sentences.
#pragma once

#include <string>
#include <vector>

#include "midigenesis/core/json.h"

namespace mg {

inline const std::vector<std::string>& seedGoverns() {
    static const std::vector<std::string> texts = {"the notes that the engines draw for the stored plan",
                                                   "the small moves in time and loudness of a stored drum feel"};
    return texts;
}

inline const std::vector<std::string>& seedDoesNotGovern() {
    static const std::vector<std::string> texts = {"the text of the plan", "the answer of a model that wrote the plan",
                                                   "notes that are written in the plan", "the result of another build of the program"};
    return texts;
}

inline Json textList(const std::vector<std::string>& texts) {
    Json a = Json::array();
    for (const auto& t : texts) a.push(Json(t));
    return a;
}

}  // namespace mg
