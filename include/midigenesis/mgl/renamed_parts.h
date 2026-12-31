#pragma once
// MG-5373, MG-5374: which parts a plan renames or replaces when it is compiled over a song. Every part draws its engine
// notes from its name, so a renamed part gets other notes; a part that is added, taken out or moved changes no other part.
// Part of mg_core: no Qt, no I/O.
#include <string>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/mgl/ast.h"

namespace mg::mgl {

struct RenamedParts {
    std::vector<std::string> missing;  // names of the song that the plan doesn't have, in the order of the song
    std::vector<std::string> added;    // names of the plan that the song doesn't have, in the order of the plan
    bool empty() const { return missing.empty(); }
};

// Both lists are empty unless both have a name: only then a part may have been renamed or replaced.
RenamedParts renamedParts(const Composition& song, const Document& plan);

std::string joinedNames(const std::vector<std::string>& names);  // "DRUMS, BASS"

// The sentence of the MGL window and the workbench; "" when there is nothing to say.
std::string renamedPartsNotice(const RenamedParts& parts);

}  // namespace mg::mgl
