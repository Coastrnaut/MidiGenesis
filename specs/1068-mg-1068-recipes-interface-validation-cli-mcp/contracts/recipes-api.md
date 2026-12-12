# Contract: recipes interface (`include/midigenesis/generators/recipes.h`, namespace `mg::gen`)

The header is the published contract (committed before the implementation). Summary:

```cpp
inline constexpr const char* kRecipeSchema = "mg.recipe/1";
inline constexpr const char* kRecipeComposeSchema = "mg.recipe.compose/1";
inline constexpr std::size_t kMaxRecipeDocumentBytes = 256 * 1024;
inline constexpr std::size_t kMaxRecipeRoles = 12;

struct RecipeRange { int low = 0, high = 0; };
struct RecipeRole { TrackRole role; std::string strategy, instrument; std::optional<RecipeRange> range;
                    double minEnergy = 0.0; std::map<std::string, double> params; };
struct Recipe { std::string id; int version = 1; std::string name, useCase, description, preset;
                double tempoMin, tempoMax, tempoDefault; KeySignature key; int meterNumerator = 4, meterDenominator = 4;
                std::string form; std::vector<RecipeRole> roles; };
struct RecipeFinding { std::string code, field, message; };
struct RecipeMigration { std::string from, to, reason; };
struct ResolvedRecipe { Recipe recipe; std::optional<RecipeMigration> migration; };

class RecipeCatalog {
public:
    static const RecipeCatalog& builtin();
    static Result<RecipeCatalog> make(std::vector<Recipe> recipes, std::vector<RecipeMigration> migrations);  // recipe.bad_migration / recipe.bad_id
    const std::vector<Recipe>& recipes() const;
    const std::vector<RecipeMigration>& migrations() const;
    Result<ResolvedRecipe> resolve(std::string_view id) const;  // recipe.unknown
};

struct RecipeParse { std::optional<Recipe> recipe; std::vector<RecipeFinding> findings; };  // shape findings: recipe.bad_json
RecipeParse parseRecipe(const Json& document);
Json recipeToJson(const Recipe& r);            // round-trips through parseRecipe
std::vector<RecipeFinding> validateRecipe(const Recipe& r, const GeneratorRegistry& registry = GeneratorRegistry::builtin());
std::vector<RecipeFinding> validateRecipeDocument(const Json& document);   // parse + validate

struct RecipeComposeOptions { std::uint64_t seed = 1; std::optional<double> tempo; std::string title; };
struct RecipeComposeResult { Composition composition; ComposeReport report; double tempo = 0; };
// Refuses an invalid recipe (recipe.invalid, message = first finding) and a tempo outside the recipe range (recipe.tempo_range).
Result<RecipeComposeResult> composeRecipe(const Recipe& r, const RecipeComposeOptions& options);
// The mg.recipe.compose/1 manifest; midiBytes are the exact bytes written (count and sha256).
Json recipeComposeManifest(const Recipe& r, const std::optional<RecipeMigration>& migration,
                           const RecipeComposeOptions& options, const RecipeComposeResult& result,
                           const std::vector<std::uint8_t>& midiBytes);
```

Guarantees: no Qt, no network, no file I/O, no exceptions escape; validation order and catalog order are part of the
contract (spec clarifications); composing the same recipe with the same options gives the same composition.
