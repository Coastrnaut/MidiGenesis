#pragma once
// MG-1546 strategies written for one instrument family (brass, guitar, winds) and the family profiles that list them.
// The six strategies here join the MG-247 idiom of each family; each serves exactly one role. General instrumental
// practice, original implementation. Pure C++20, no Qt. See specs/1546-mg-1546-lab-tool-studio-lab-musician-create.
#include <string>
#include <vector>

#include "midigenesis/generators/math.h"

namespace mg::gen::fam {

struct FamilyProfile {
    TrackRole role = TrackRole::Other;
    std::string name;                     // "brass", "guitar", "winds"
    std::vector<std::string> strategies;  // the family's own strategies; the first is the default of `own`
};

const std::vector<FamilyProfile>& familyProfiles();
const FamilyProfile* familyProfile(TrackRole role);  // null for a role without a profile

// One text per fault; empty when the profile is in order: fewer than two strategies, a strategy that is not in the
// registry, is disabled, or does not declare exactly the family's role (a generic strategy).
std::vector<std::string> familyProfileGaps(const FamilyProfile& profile, const GeneratorRegistry& registry);

// True for the six strategies of this file: a role or an option that chooses a strategy by itself (by seed or by name
// order) skips them, so its choices for an existing request stay the same. Naming one works everywhere.
bool pickedOnlyByName(const std::string& strategy);

// Appends the six strategies of this file. Called at the end of registerBuiltinStrategies.
void registerFamilyStrategies(GeneratorRegistry& r);

}  // namespace mg::gen::fam
