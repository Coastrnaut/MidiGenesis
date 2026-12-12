# Contract: lifecycle library (`include/midigenesis/generators/recipe_lifecycle.h`, namespace `mg::gen`)

Qt-free, file-free. All functions are deterministic. The header is the authority for exact member lists; this page
shows the shape (implement note: the evidence song carries the parsed manifest instead of copied fields).

```cpp
inline constexpr const char* kLifecycleSchema = "mg.recipe.lifecycle/1";
inline constexpr const char* kDecisionSchema  = "mg.recipe.decision/1";
inline constexpr const char* kCallersSchema   = "mg.recipe.callers/1";
inline constexpr const char* kMigrationSchema = "mg.recipe.migration/1";

struct LifecycleEntry { std::string recipe; int version; std::string useCase; std::vector<std::string> roles;
    std::string status, grade, label, recipeSha256; std::vector<std::string> strategies; std::string generator;
    std::string decisionFile, decisionSha256; };
struct LifecycleTable { std::vector<LifecycleEntry> entries; };

Result<LifecycleTable> parseLifecycleTable(const Json&);          // recipe.lifecycle.bad_table
Json lifecycleTableToJson(const LifecycleTable&);                   // canonical order
std::string recipeDocumentSha256(const Recipe&);                    // sha256 of recipeToJson(r).dump()
std::vector<std::string> recipeStrategyVersions(const Recipe&, const GeneratorRegistry& = builtin);
std::string gradeLabel(const std::string& grade);

struct EntryStatus { std::string status; std::string reason; };    // status, "stale" or "no decision"
EntryStatus entryStatus(const LifecycleTable&, const RecipeCatalog&, const std::string& recipe, int version,
                        const std::string& useCase);

struct RoleNotes { std::int64_t notes; int lowest, highest; };
struct EvidenceSong { std::string manifest, manifestSha256, midi, midiSha256; Json doc;  // doc = the parsed manifest
    std::map<std::string, RoleNotes> tracks; };                                          // from the MIDI bytes
struct Evidence { std::string listingSha256, indexSha256; std::int64_t indexRows; bool attemptsComplete;
    std::string integrityFinding; std::vector<EvidenceSong> songs; };

struct DecisionRequest { std::string kind, recipe; int version; std::string useCase; std::vector<std::string> roles;
    std::string grade, reviewer, date, reason, differences, limitations; std::optional<std::pair<std::string,int>> pairWith;
    std::optional<Json> callers, migration; std::string callersFile, callersSha256, migrationFile, migrationSha256;
    bool hasScore = false; };
struct DecisionOutcome { Json record; LifecycleTable table; };

Result<DecisionOutcome> decide(const LifecycleTable&, const RecipeCatalog&, const Evidence&, const DecisionRequest&,
                               const std::string& recordFile, const GeneratorRegistry& = builtin);
// Refusals: recipe.unknown and recipe.lifecycle.* (data-model.md). On success the record is complete except its own
// sha256, which the caller computes from the written bytes and stores in the returned table's entry.

Result<Json> parseMigrationApproval(const Json&, const RecipeCatalog&);  // bad_request
bool fileReferencesRecipe(const Json& doc, const std::string& recipe, int version, std::string* kind);
```

Order of checks in `decide` (first failure wins, so each planted defect has one code): request shape (bad_request,
no_delete, no_listening_evidence) → recipe resolves (recipe.unknown) → entry transition (no_entry, retired) →
version discipline (version_unchanged) → evidence present (no_evidence) → attempts complete and integrity (done by the
caller; summarised as `attemptsComplete`, else evidence_integrity) → staleness (stale_evidence) → technical checks
(checks_failed, or demotion) → pairs (unpaired, missing_rationale) → retirement (callers_unmigrated).
