#pragma once
// MG-1068 (Round 8 F19-a) recipes: small, named, versioned, curated combinations of existing registered generator
// strategies (roles, strategy and instrument per role, pitch range per pitched role, tempo range, key, meter, form).
// A recipe adds no generation algorithm: composeRecipe runs the existing song engine through its opt-in roleSpecs seam.
// Contract: specs/1068-mg-1068-recipes-interface-validation-cli-mcp/contracts/recipes-api.md; document format
// mg.recipe/1 (data-model.md). Part of mg_core: no Qt, no network, no file I/O; no exception escapes.
//
// Stable ids: resolve() returns the recipe with exactly that id, or the target of an explicit migration entry
// (reported), else recipe.unknown. No case folding, trimming or similarity matching; no hidden replacement.
// Validation returns every finding (code, field path, message) in document field order; valid = no findings.
// Recipes carry no quality or listening claim (lifecycle, evidence grades and promotion are MG-1069).
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/generators/song.h"

namespace mg::gen {

inline constexpr const char* kRecipeSchema = "mg.recipe/1";
inline constexpr const char* kRecipeComposeSchema = "mg.recipe.compose/1";
inline constexpr std::size_t kMaxRecipeDocumentBytes = 256u * 1024u;
inline constexpr std::size_t kMaxRecipeRoles = 12;
inline constexpr std::size_t kMaxRecipeParams = 32;

struct RecipeRange {
    int low = 0, high = 0;
};

struct RecipeRole {
    TrackRole role = TrackRole::Lead;
    std::string strategy;                   // registered strategy id, used exactly (never replaced)
    std::string instrument;                 // theory instrument name; empty = role default
    std::optional<RecipeRange> range;       // pitched roles: required; drums and percussion: absent
    double minEnergy = 0.0;                 // section energy below which the role rests (0..1)
    std::map<std::string, double> params;   // strategy parameter values (declared by the strategy)
};

struct Recipe {
    std::string id;            // [a-z][a-z0-9_]{2,47}
    int version = 1;           // 1..999
    std::string name;          // 1..80 printable ASCII
    std::string useCase;       // 1..160 printable ASCII
    std::string description;   // 1..512 printable ASCII
    std::string preset;        // base genre preset: harmonic grammar, bars per chord, groove, humanization
    double tempoMin = 0, tempoMax = 0, tempoDefault = 0;  // 40 <= min <= default <= max <= 200
    KeySignature key;
    int meterNumerator = 4, meterDenominator = 4;
    std::string form;          // form template id, inline "label:bars,...", or a non-historical arrangement template
    std::vector<RecipeRole> roles;
};

struct RecipeFinding {
    std::string code;     // recipe.* (spec FR-006)
    std::string field;    // field path, e.g. "tempo", "roles[2].strategy", "roles[0].params.density"
    std::string message;
};

struct RecipeMigration {
    std::string from, to, reason;
};

struct ResolvedRecipe {
    Recipe recipe;
    std::optional<RecipeMigration> migration;  // set when the id was a migration source
};

class RecipeCatalog {
public:
    // The built-in catalog (spec FR-003; data-model.md "Built-in recipes"), validated, in catalog order.
    static const RecipeCatalog& builtin();
    // Refuses a malformed or duplicated recipe id (recipe.bad_id) and a migration whose source is a recipe id, whose
    // target is missing, whose source repeats or whose reason is empty (recipe.bad_migration).
    static Result<RecipeCatalog> make(std::vector<Recipe> recipes, std::vector<RecipeMigration> migrations);
    const std::vector<Recipe>& recipes() const { return recipes_; }
    const std::vector<RecipeMigration>& migrations() const { return migrations_; }
    Result<ResolvedRecipe> resolve(std::string_view id) const;  // recipe.unknown

private:
    std::vector<Recipe> recipes_;
    std::vector<RecipeMigration> migrations_;
};

// Strict mg.recipe/1 reader: shape findings (wrong type, unknown, missing or malformed member) use recipe.bad_json;
// when any shape finding exists, recipe is empty.
struct RecipeParse {
    std::optional<Recipe> recipe;
    std::vector<RecipeFinding> findings;
};
RecipeParse parseRecipe(const Json& document);
Json recipeToJson(const Recipe& r);  // parseRecipe(recipeToJson(r)) gives r back
std::vector<RecipeFinding> validateRecipe(const Recipe& r, const GeneratorRegistry& registry = GeneratorRegistry::builtin());
std::vector<RecipeFinding> validateRecipeDocument(const Json& document);  // parse, then validate
Json recipeFindingsJson(const std::vector<RecipeFinding>& findings);      // [{code, field, message}]

struct RecipeComposeOptions {
    std::uint64_t seed = 1;
    std::optional<double> tempo;  // inside [tempoMin, tempoMax], else recipe.tempo_range
    std::string title;            // empty = the recipe name
    bool guardPadBass = false;    // MG-1544: ComposeRequest::guardPadBass; the manifest names it and every repair when on
    std::vector<TrackRole> oneNoteRiff;
};
struct RecipeComposeResult {
    Composition composition;
    ComposeReport report;
    double tempo = 0;
};
// Refuses an invalid recipe (recipe.invalid, message = the first finding) and a tempo outside the recipe range.
Result<RecipeComposeResult> composeRecipe(const Recipe& r, const RecipeComposeOptions& options);
// The mg.recipe.compose/1 manifest; midiBytes are the exact bytes written (byte count and sha256).
// MG-1444: how a recipe departs from its base genre preset, and whether its description says so
// (contract: specs/1444-mg-1444-brief-adherence-report-musician-present/contracts/description-check.md). A separate check:
// validateRecipe is unchanged. Differences: recipe roles added or changed (strategy or instrument) in recipe order, preset
// roles dropped in preset order, then a different tempo range. Tokens name a difference in a description: the role name
// (whole word), the strategy id, or "<min>-<max> BPM"; matching ignores case.
struct PresetDifference {
    std::string kind;                 // role_added | role_changed | role_dropped | tempo_range
    std::vector<std::string> tokens;  // lower case
};
std::vector<PresetDifference> recipePresetDifferences(const Recipe& r, const GenrePreset& preset);
// Findings (field "description"): recipe.description_copies_preset when the description contains the preset's
// description; recipe.description_no_difference when it names no difference (or there is none). Unknown preset: none.
std::vector<RecipeFinding> checkRecipeDescription(const Recipe& r);
// Every recipe of the catalogue in order; field "recipes[<id>].description".
std::vector<RecipeFinding> checkRecipeCatalogDescriptions(const RecipeCatalog& catalog);

Json recipeComposeManifest(const Recipe& r, const std::optional<RecipeMigration>& migration, const RecipeComposeOptions& options,
                           const RecipeComposeResult& result, const std::vector<std::uint8_t>& midiBytes);

}  // namespace mg::gen
