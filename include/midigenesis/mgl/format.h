#pragma once
// MGL canonical formatter and version migration (MG-156). Contract: specs/156-mg-156-canonical-formatter/contracts/
// formatter.md and mgl-ast-v1.md §9.5. formatText prints one canonical text layout such that
// parseText(formatText(d)) is the same AST and formatting is idempotent; values the text cannot express are refused.
// migrateJson detects the format version and applies registered single-step migrations up to the current version;
// newer, unknown or malformed versions are refused. Part of mg_core: no Qt, no I/O.
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/diagnostic.h"
#include "midigenesis/mgl/parser.h"

namespace mg::mgl {

enum class OutputForm { Text, Json };

struct FormatResult {
    std::optional<std::string> text;  // canonical text or canonical JSON; set iff no error diagnostics
    std::vector<Diagnostic> diagnostics;
    bool ok() const { return text.has_value(); }
};

// Canonical text of a document (refuses unrepresentable values with mgl.fmt.unrepresentable).
FormatResult formatText(const Document& doc);

// Parses text or JSON (JSON is migrated to the current version first) and prints the canonical form.
// Reports mgl.fmt.comments_dropped (note) when the text source contained comments, and migration notes.
FormatResult formatSource(std::string_view source, OutputForm form, const ParseLimits& limits = {});

// ---------------- version migration ----------------

inline constexpr int kLegacyPlanVersion = 0;  // round-1 song-plan JSON (ai::SongPlan), predecessor of MGL 1

struct MigrationStep {
    int from = 0;  // the step converts version `from` to `from + 1`
    std::string name;
    // Returns the converted document or an error; may append note diagnostics (e.g. mgl.migrate.dropped_field).
    std::function<Result<Json>(const Json&, std::vector<Diagnostic>&)> apply;
};

struct MigrationRegistry {
    std::vector<MigrationStep> steps;
    static const MigrationRegistry& builtin();  // { 0 -> 1: round1_song_plan_to_mgl1 }
};

struct VersionInfo {
    std::optional<int> version;  // detected version (0 = legacy plan)
    std::optional<Diagnostic> error;
};
VersionInfo detectVersion(const Json& j, int current = kMglVersion);

struct MigrationResult {
    std::optional<Json> json;  // document at the target version, iff ok
    int fromVersion = -1;
    std::vector<std::string> applied;  // step names in order
    std::vector<Diagnostic> diagnostics;
    bool ok() const { return json.has_value(); }
};

MigrationResult migrateJson(const Json& j, const MigrationRegistry& registry = MigrationRegistry::builtin(), int target = kMglVersion);

}  // namespace mg::mgl
