#include "midigenesis/mgl/renamed_parts.h"

#include <algorithm>

namespace mg::mgl {

RenamedParts renamedParts(const Composition& song, const Document& plan) {
    const auto namesOf = [](const auto& tracks) {
        std::vector<std::string> names;
        for (const auto& t : tracks) names.push_back(t.name);
        return names;
    };
    const auto notIn = [](const std::vector<std::string>& names, const std::vector<std::string>& others) {
        std::vector<std::string> left;
        for (const auto& n : names)
            if (std::find(others.begin(), others.end(), n) == others.end() && std::find(left.begin(), left.end(), n) == left.end()) left.push_back(n);
        return left;
    };
    const auto was = namesOf(song.tracks), now = namesOf(plan.tracks);
    RenamedParts r{notIn(was, now), notIn(now, was)};
    if (r.missing.empty() || r.added.empty()) return {};
    return r;
}

std::string joinedNames(const std::vector<std::string>& names) {
    std::string text;
    for (const auto& n : names) text += (text.empty() ? "" : ", ") + n;
    return text;
}

std::string renamedPartsNotice(const RenamedParts& parts) {
    if (parts.empty()) return {};
    const std::string added = joinedNames(parts.added);
    return "Renamed or replaced: the song has " + joinedNames(parts.missing) + ", this plan has " + added + " instead. The engine notes of " + added +
           " are drawn again.";
}

}  // namespace mg::mgl
