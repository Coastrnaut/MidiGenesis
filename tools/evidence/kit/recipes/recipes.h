// MG-1069 (Round 8 F19-b): recipe lifecycle commands of the kit, the only writers of recipe lifecycle state.
//   kit recipe-decide   record a candidate, promote, demote or retire decision from a run folder's evidence
//   kit recipe-callers  list the manifests and projects under a folder that reference a recipe version
// Qt-free, network-free; the rules live in midigenesis/generators/recipe_lifecycle.h (mg_core).
#pragma once

#include "../records/record.h"

#include <vector>

namespace mgevidence::kit::recipes {

std::vector<Command> recipeCommands();  // recipe-decide, recipe-callers

}  // namespace mgevidence::kit::recipes
