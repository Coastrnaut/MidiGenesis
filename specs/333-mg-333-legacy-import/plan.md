# Implementation Plan: MG-333 Legacy import

**Branch**: `worktree-agent-a54e08f268e5d07b4` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free import module in `mg_core` (`include/midigenesis/workspace/legacy_import.h`) reads a legacy source with
the existing legacy readers (`loadProject`, `readSmf`/`smfToComposition`, `mgl::parseAny`/`mgl::compile`,
`RecoveryJournal::recoverLatest`), computes the dropped-field report and the source SHA-256, and commits the result
into a freshly created workspace through `WorkspaceService` (no new storage path). `midigenesis_ws import` (MG-332
program) validates every source first, then creates the target workspace (lock held) and imports; on failure it
removes only what it created. Sources are opened read-only.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; CMake presets
**Primary Dependencies**: mg_core (legacy readers, workspace service); mg_ws_cli + mg_workspace_qt for the command
**Storage**: new workspace directory through the SQLite adapter (CLI) or MemoryWorkspaceStore (core test)
**Testing**: Qt-free `core.workspace_legacy_import_standalone` (memory store, temp files via std::filesystem); QtTest
`test_ws_cli` additions (real SQLite, byte-identical roundtrip export, sources unchanged, cleanup on refusal)
**Target Platform**: Windows x64
**Project Type**: library + CLI
**Performance Goals**: none beyond legacy reader limits (project text 256 MiB, MIDI 64 MiB)
**Constraints**: no Qt/network in core; never write sources; no migrations
**Scale/Scope**: ~400 lines core, ~120 lines CLI

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass: module in mg_core, uses only existing core file readers |
| IV MIDI correctness | Pass: reuses the MG-0xx importer unchanged; report mirrors its counters |
| V Test-first | Pass: red log before implementation |
| VII Provenance/privacy | Pass: only the file name (not the path) and SHA-256 are recorded |
| Studio 2.0 one authority | Pass: commits through WorkspaceService as the person |

## Design

### Interfaces (core)

```cpp
namespace mg::ws {
enum class LegacyFormat { Project, Midi, Mgl, Journal };
std::string_view legacyFormatName(LegacyFormat);                 // mgproj | midi | mgl | journal
std::optional<LegacyFormat> legacyFormatFromName(std::string_view);
std::optional<LegacyFormat> legacyFormatForPath(const std::string& path);  // by extension; journal never inferred
struct DroppedItem { std::string where; std::string what; };     // JSON path or importer code; description
struct LegacyRead {
    LegacyFormat format; std::string fileName; std::string sourceSha256;
    std::string title; RevisionEnvelope envelope; std::string scoreHash;
    std::vector<DroppedItem> dropped; std::vector<std::string> warnings;
};
Result<LegacyRead> readLegacy(const std::string& path, LegacyFormat format, std::uint64_t seed = 1);
std::vector<std::string> droppedJsonPaths(const Json& original, const Json& kept);  // keys in original missing in kept
std::string importScope(const LegacyRead& r);                    // bounded <= 2000 bytes
struct ImportOutcome { CommitResult main; std::optional<CommitResult> recovered; };
// `svc` must hold only the initial version. main = primary (or the journal when primary is absent);
// a journal with a primary goes to draft branch "recovered-journal" forked from the initial version.
Result<ImportOutcome> importLegacy(WorkspaceService& svc, const std::optional<LegacyRead>& primary,
                                   const std::optional<LegacyRead>& journal, const Actor& caller);
}
```

Error codes: `ws.import.format` (unknown/undetectable), `ws.import.read` (legacy reader error, message passed
through), `ws.import.plan` (MGL errors with diagnostics), `ws.import.journal` (no complete snapshot),
`ws.import.not_empty` (workspace already has versions), `ws.import.none` (no source).

### Change kind

The service requires kind `lock_change` for any lock-summary change; an imported score that carries locks is
therefore committed as `lock_change` by the person; otherwise `mgl_compile` for plans and `manual_edit` for scores.
The reason is `import <format> <file name>`; the scope is `importScope`.

### Command

`midigenesis_ws import [SOURCE] --into DIR [--journal FILE] [--format mgproj|midi|mgl] [--title T] [--seed N] [--json]`.
Order: resolve formats, refuse if SOURCE/journal inside DIR or DIR non-empty; read all sources (no target touched);
create DIR (remember whether it existed); open writable with lock; `WorkspaceService::create`; `importLegacy`; on any
error after creation close store and lock, then remove the files this import created (the whole DIR if it created it).
Exit codes as MG-332 (`ws.import.read`/`format` -> 3/2, `plan`/`journal` -> 5, not-empty -> 7).

## Fixture / oracle

Generated in tests: a v1 project written by `saveProject` (canonical) and a copy with an added unknown key
(`/tracks/0/colour`, `/legacyExtra`); a MIDI file from `writeSmf(compositionToSmf(...))` and a hand-built SMF with a
SysEx event and an unmatched note-off; an MGL text plan from the existing examples (`mgl::examples`) or fixtures; a
journal with two `MGJ1` records plus a torn tail. Oracles: legacy reader + `contentHash(Score, toJson(score).dump())`;
SHA-256 of sources before/after; `projectText` of the imported version equals the canonical source bytes.

## Project Structure

```text
include/midigenesis/workspace/legacy_import.h   src/workspace/legacy_import.cpp
src/cli_ws/ws_cli.cpp (import subcommand)        docs/guides/workspace-cli.md (import + unsupported fields)
tests/core_standalone/workspace_legacy_import_check.cpp   tests/workspace_cli.cmake
tests/workspace_qt/test_ws_cli.cpp (import cases)
```

## Complexity Tracking

None.
