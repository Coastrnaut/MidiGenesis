// MG-1069 recipe lifecycle and promotion (contract: specs/1069-mg-1069-recipe-lifecycle-promotion/contracts/lifecycle-api.md).
// A separate lifecycle table (mg.recipe.lifecycle/1) records, per (recipe id, version, use case), the roles a decision
// covers, its status (candidate, promoted, demoted, retired) and evidence grade (technical, paired; listening is
// reserved and refused), with the recipe document hash and strategy versions the evidence was recorded against.
// Everything here is pure: no file I/O, no clock, no network. The kit commands (mg_evidence kit recipe-decide and
// recipe-callers) read the files, build the Evidence summary and write the outputs this library returns.
// Refusals use the recipe.lifecycle.* codes of the data model, plus recipe.unknown (MG-1068).
#pragma once

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/generators/recipes.h"

namespace mg::gen {

inline constexpr const char* kLifecycleSchema = "mg.recipe.lifecycle/1";
inline constexpr const char* kDecisionSchema = "mg.recipe.decision/1";
inline constexpr const char* kCallersSchema = "mg.recipe.callers/1";
inline constexpr const char* kMigrationSchema = "mg.recipe.migration/1";
inline constexpr const char* kRecipeStatusSchema = "mg.recipe.status/1";
inline constexpr std::size_t kMaxLifecycleEntries = 4096;

struct LifecycleEntry {
    std::string recipe;
    int version = 0;
    std::string useCase;
    std::vector<std::string> roles;       // recipe role order
    std::string status;                   // candidate | promoted | demoted | retired
    std::string grade;                    // technical | paired
    std::string label;                    // gradeLabel(grade)
    std::string recipeSha256;             // recipeDocumentSha256 at decision time
    std::vector<std::string> strategies;  // "role=strategy@version", recipe order
    std::string generator;                // build version, reference only
    std::string decisionFile, decisionSha256;
};

struct LifecycleTable {
    std::vector<LifecycleEntry> entries;  // sorted by (recipe, version, useCase)
};

Result<LifecycleTable> parseLifecycleTable(const Json& doc);  // recipe.lifecycle.bad_table
Json lifecycleTableToJson(const LifecycleTable& t);
Json lifecycleEntryToJson(const LifecycleEntry& e);

std::string recipeDocumentSha256(const Recipe& r);  // sha256 of recipeToJson(r).dump()
std::vector<std::string> recipeStrategyVersions(const Recipe& r, const GeneratorRegistry& reg = GeneratorRegistry::builtin());
std::string gradeLabel(const std::string& grade);  // "" for an unknown grade
bool validUseCase(const std::string& id);          // [a-z][a-z0-9_]*, 3..48

struct EntryStatus {
    std::string status;  // a stored status, "stale" or "no decision"
    std::string stored;  // the stored status ("" without an entry)
    std::string reason;  // why stale
    const LifecycleEntry* entry = nullptr;
};
EntryStatus entryStatus(const LifecycleTable& t, const RecipeCatalog& cat, const std::string& recipe, int version,
                        const std::string& useCase, const GeneratorRegistry& reg = GeneratorRegistry::builtin());

struct RoleNotes {
    std::int64_t notes = 0;
    int lowest = -1, highest = -1;
};

// One composed song of the evidence: its indexed manifest (mg.recipe.compose/1, parsed) and MIDI file, with the
// per-track note facts the kit read back from the MIDI bytes (track name = role name).
struct EvidenceSong {
    std::string manifest, manifestSha256, midi, midiSha256;  // paths relative to the run folder; sha256 of the files
    Json doc;                                                // the manifest
    std::map<std::string, RoleNotes> tracks;                 // from the MIDI file
};

struct Evidence {
    std::string listingSha256, indexSha256;
    std::int64_t indexRows = 0;
    bool attemptsComplete = true;
    std::string integrityFinding;  // first kit integrity finding ("" when clean)
    std::vector<EvidenceSong> songs;
};

struct DecisionRequest {
    std::string kind;  // candidate | promote | demote | retire
    std::string recipe;
    int version = 0;
    std::string useCase;
    std::vector<std::string> roles;
    std::string grade = "technical";
    std::string reviewer, date, reason, differences, limitations;
    std::optional<std::pair<std::string, int>> pairWith;  // old side (recipe, version)
    bool hasScore = false, hasDelete = false;
    std::optional<Json> callers;    // parsed mg.recipe.callers/1
    std::optional<Json> migration;  // parsed mg.recipe.migration/1
    std::string callersFile, callersSha256, migrationFile, migrationSha256;
    std::string generator;  // build version of the running tool (reference only)
};

struct DecisionOutcome {
    std::string kind;    // the recorded kind (promote may become demote, FR-011)
    Json record;         // mg.recipe.decision/1
    LifecycleTable table;  // with the decided entry; its decision.sha256 is set by the caller after writing
};

Result<DecisionOutcome> decide(const LifecycleTable& t, const RecipeCatalog& cat, const Evidence& ev, const DecisionRequest& req,
                               const std::string& recordFile, const GeneratorRegistry& reg = GeneratorRegistry::builtin());

// mg.recipe.migration/1: from != to, `to` resolves in the catalog, reason non-empty, reviewer and date well formed.
Result<Json> parseMigrationApproval(const Json& doc, const RecipeCatalog& cat);
// A manifest's `recipe` object {id, version} or a project's metadata `recipe` == "id@version". kind = manifest | project.
bool fileReferencesRecipe(const Json& doc, const std::string& recipe, int version, std::string* kind);

// mg.recipe.status/1 for `recipes status` (catalog order, then use case); useCase "" = all.
Json recipeStatusJson(const LifecycleTable& t, const RecipeCatalog& cat, const std::string& useCase,
                      const GeneratorRegistry& reg = GeneratorRegistry::builtin());

}  // namespace mg::gen
