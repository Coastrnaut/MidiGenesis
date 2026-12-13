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
// Make-up coverage (lead 2026-12-13: a test for each half of every MUST):
//   8. FR-001 kinds: a role the preset lacks is role_added (role and strategy named), a changed strategy and a changed
//      instrument are role_changed;
//   9. FR-004 order: two planted copies are reported in catalogue order;
//  10. FR-005 other fields: the built-in ids are the five first sketches, each at version 1;
//  11. FR-007: the checks give the same result twice.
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

    // 8. the other difference kinds.
    Recipe flat = base;
    flat.tempoMin = preset.value().tempoMin;
    flat.tempoMax = preset.value().tempoMax;
    flat.tempoDefault = std::clamp(flat.tempoDefault, flat.tempoMin, flat.tempoMax);
    CHECK(!flat.roles.empty());
    Recipe withBrass = flat;
    RecipeRole brass = flat.roles.front();
    brass.role = TrackRole::Brass;
    brass.strategy = "made_up_brass_line";
    withBrass.roles.push_back(brass);
    const auto brassDiffs = recipePresetDifferences(withBrass, preset.value());
    CHECK(!brassDiffs.empty() && brassDiffs.back().kind == "role_added" &&
          brassDiffs.back().tokens == (std::vector<std::string>{"brass", "made_up_brass_line"}));
    Recipe newStrategy = flat;
    newStrategy.roles.front().strategy = "made_up_strategy";
    const auto stratDiffs = recipePresetDifferences(newStrategy, preset.value());
    CHECK(stratDiffs.size() == 1 && stratDiffs[0].kind == "role_changed" && stratDiffs[0].tokens.back() == "made_up_strategy");
    Recipe newInstrument = flat;
    newInstrument.roles.front().instrument = "Made Up Instrument";
    const auto instDiffs = recipePresetDifferences(newInstrument, preset.value());
    CHECK(instDiffs.size() == 1 && instDiffs[0].kind == "role_changed" && instDiffs[0].tokens.size() == 1);

    // 9. catalogue order with two findings.
    std::vector<Recipe> two = builtin.recipes();
    CHECK(two.size() >= 2);
    for (std::size_t i = 0; i < 2; ++i) {
        auto pr = findPreset(two[i].preset);
        CHECK(pr.ok());
        two[i].description = pr.value().description;
    }
    auto twoCat = RecipeCatalog::make(two, {});
    CHECK(twoCat.ok());
    std::vector<std::string> fields;
    for (const auto& f : checkRecipeCatalogDescriptions(twoCat.value()))
        if (f.code == "recipe.description_copies_preset") fields.push_back(f.field);
    CHECK(fields == (std::vector<std::string>{"recipes[" + two[0].id + "].description", "recipes[" + two[1].id + "].description"}));

    // 10. only descriptions changed: ids and versions of the built-in recipes.
    std::vector<std::string> ids;
    for (const auto& r : builtin.recipes()) {
        ids.push_back(r.id);
        CHECK(r.version == 1);
    }
    CHECK(ids == (std::vector<std::string>{"pop_first_sketch", "rock_first_sketch", "lofi_first_sketch", "rnb_first_sketch", "trap_first_sketch"}));

    // 11. the same result twice.
    CHECK(codesOf(checkRecipeCatalogDescriptions(twoCat.value())) == codesOf(checkRecipeCatalogDescriptions(twoCat.value())));
    const auto again = recipePresetDifferences(withBrass, preset.value());
    CHECK(again.size() == brassDiffs.size());
    for (std::size_t i = 0; i < again.size(); ++i) CHECK(again[i].kind == brassDiffs[i].kind && again[i].tokens == brassDiffs[i].tokens);

    std::printf("recipe_description_check: OK\n");
    return 0;
}
