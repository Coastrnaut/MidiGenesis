// MG-1444 core.recipes.differs_from_preset_stated: every recipe description states where the recipe differs from its
// base genre preset, and a copy of the preset text is caught (specs/1444-mg-1444-brief-adherence-report-musician-present).
// Checks:
//   1. 0 findings on the built-in catalogue;
//   2. planted AC-1 failure: a recipe whose description is its preset's description -> recipe.description_copies_preset;
//   3. a description naming no difference -> recipe.description_no_difference;
//   4. a recipe differing only in tempo range passes when its text names "100-120 BPM" (any case);
//   5. role names match whole words only ("padding" does not name the pad role);
//   6. the catalogue check puts the recipe id in the field path;
//   7. validateRecipe gives the same findings for the planted recipes as for the built-in they copy (no new code there).
// Written and compiled; run in the owner's final test run (2026-12-12 direction). Usage: recipe_description_check.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/generators/recipes.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::gen;

namespace {

bool hasCode(const std::vector<RecipeFinding>& v, const std::string& code) {
    return std::any_of(v.begin(), v.end(), [&](const RecipeFinding& f) { return f.code == code; });
}

std::vector<std::string> codesOf(const std::vector<RecipeFinding>& v) {
    std::vector<std::string> out;
    for (const auto& f : v) out.push_back(f.code + "@" + f.field);
    return out;
}

}  // namespace

MG_TEST_MAIN(recipe_description_check) {
    const RecipeCatalog& builtin = RecipeCatalog::builtin();
    CHECK(builtin.recipes().size() == 5);

    // 1. the built-in catalogue passes.
    const auto all = checkRecipeCatalogDescriptions(builtin);
    for (const auto& f : all) std::fprintf(stderr, "finding %s %s: %s\n", f.code.c_str(), f.field.c_str(), f.message.c_str());
    CHECK(all.empty());

    auto pop = builtin.resolve("pop_first_sketch");
    CHECK(pop.ok());
    const Recipe base = pop.value().recipe;
    auto preset = findPreset(base.preset);
    CHECK(preset.ok());
    const auto diffs = recipePresetDifferences(base, preset.value());
    CHECK(!diffs.empty() && diffs.back().kind == "tempo_range" && diffs.back().tokens == std::vector<std::string>{"100-120 bpm"});

    // 2. planted failure: the preset description copied word for word.
    Recipe copied = base;
    copied.description = preset.value().description;
    const auto cf = checkRecipeDescription(copied);
    CHECK(hasCode(cf, "recipe.description_copies_preset"));
    CHECK(cf.front().code == "recipe.description_copies_preset" && cf.front().field == "description");

    // 3. no difference named.
    Recipe silent = base;
    silent.description = "Short pop sketch with drums, a hook and chords. Technical combination only; no listening claim.";
    const auto sf = checkRecipeDescription(silent);
    CHECK(hasCode(sf, "recipe.description_no_difference") && !hasCode(sf, "recipe.description_copies_preset"));

    // 3b. (make-up T009) an empty description names nothing and copies nothing.
    Recipe empty = base;
    empty.description.clear();
    const auto ef = checkRecipeDescription(empty);
    CHECK(ef.size() == 1 && ef.front().code == "recipe.description_no_difference");

    // 4. tempo range named, any case.
    Recipe tempo = silent;
    tempo.description = "Short pop sketch at 100-120 bpm. Technical combination only; no listening claim.";
    CHECK(checkRecipeDescription(tempo).empty());

    // 5. whole words only: an added pad role is not named by "padding".
    Recipe added = base;
    added.roles.erase(std::remove_if(added.roles.begin(), added.roles.end(), [](const RecipeRole& r) { return r.role == TrackRole::Pad; }),
                      added.roles.end());
    added.tempoMin = preset.value().tempoMin;
    added.tempoMax = preset.value().tempoMax;
    added.tempoDefault = std::clamp(added.tempoDefault, added.tempoMin, added.tempoMax);
    const auto addedDiffs = recipePresetDifferences(added, preset.value());
    CHECK(addedDiffs.size() == 1 && addedDiffs[0].kind == "role_dropped" && addedDiffs[0].tokens == std::vector<std::string>{"pad"});
    added.description = "Short pop sketch with extra padding in the verses. Technical combination only.";
    CHECK(hasCode(checkRecipeDescription(added), "recipe.description_no_difference"));
    added.description = "Short pop sketch without the Pad of the preset. Technical combination only.";
    CHECK(checkRecipeDescription(added).empty());

    // 6. the catalogue check names the recipe.
    std::vector<Recipe> recipes = builtin.recipes();
    recipes[0].description = copied.description;
    auto cat = RecipeCatalog::make(recipes, {});
    CHECK(cat.ok());
    const auto catFindings = checkRecipeCatalogDescriptions(cat.value());
    CHECK(!catFindings.empty() && catFindings.front().field == "recipes[pop_first_sketch].description");
    CHECK(catFindings.front().code == "recipe.description_copies_preset");

    // 7. validateRecipe is unchanged by the description check.
    CHECK(codesOf(validateRecipe(copied)) == codesOf(validateRecipe(base)));
    CHECK(codesOf(validateRecipe(silent)) == codesOf(validateRecipe(base)));

    std::printf("recipe_description_check: OK\n");
    return 0;
}
