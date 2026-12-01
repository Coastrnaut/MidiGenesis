# Implementation Plan: MG-334 Library integration

**Branch**: `worktree-agent-a54e08f268e5d07b4` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free library model in `mg_core` (`include/midigenesis/workspace/library_index.h`) keeps one entry per workspace
identity and implements rebuild (from scan sightings plus the previous index), resolve (moved/copied/replaced
locations), recents, forget and the interrupted-session rule; it is stored as a rebuildable JSON file
(`mg.workspace.library/1`, atomic write). Sightings are produced read-only: `sightWorkspace(WorkspaceService&)` in the
core computes counts and the composer-session attention from the checkpoint drafts; the workspace command line scans
folders (no symlinks, bounded depth), opens each database read-only (MG-332 path), adds the crashed-session diagnosis
from the non-writing lock probe, and offers `midigenesis_ws library rebuild|list|resolve|opened|forget`. The MG-105
file library (mg_qtsupport) is not touched.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX
**Primary Dependencies**: mg_core (service, session record, draft bundle, core text I/O); mg_ws_cli + mg_workspace_qt
**Storage**: library JSON file chosen by the caller; workspaces read-only
**Testing**: Qt-free `core.workspace_library_standalone` (memory stores, synthetic sightings); `test_ws_cli` library
cases on real folders (move, copy, replacement at the old path, crash description, damaged workspace, byte identity)
**Target Platform**: Windows x64
**Constraints**: never write to a workspace; no Qt in core; no new migrations
**Scale/Scope**: depth 4, up to 10 000 directories visited per root (bounded scan)

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass: model and sighting logic in mg_core; scanning/probing in mg_ws_cli |
| V Test-first | Pass: red log first |
| VI Honest | Pass: interrupted marks derived from stored facts only |
| VII Privacy | Pass: the library file holds paths the musician chose to index; no credentials; not exported |
| Studio 2.0 | Pass: library is an index only; songs stay in workspaces |

## Design

```cpp
namespace mg::ws {
inline constexpr const char* kLibrarySchema = "mg.workspace.library/1";
enum class EntryState { Ok, Missing, Ambiguous };      // ok | missing | ambiguous
struct WorkspaceSighting {                              // one workspace seen at one location
    std::string path; WorkspaceId id; std::string title;
    std::uint64_t headSequence = 0; std::size_t versions = 0, branches = 0; UtcTime lastCommit;
    bool interrupted = false; std::string interruptedReason; };
struct UnreadableLocation { std::string path; std::string error; };
struct LibraryEntry {
    WorkspaceId id; std::string title; std::string path; std::vector<std::string> otherPaths;
    EntryState state = EntryState::Ok; std::uint64_t headSequence = 0; std::size_t versions = 0, branches = 0;
    std::optional<UtcTime> lastCommit, lastOpened; bool interrupted = false; std::string interruptedReason; };
struct LibraryIndex { UtcTime builtAt; std::vector<LibraryEntry> entries; std::vector<UnreadableLocation> unreadable; };
Json libraryToJson(const LibraryIndex&);
Result<LibraryIndex> libraryFromJson(const Json&);         // ws.library.schema
Result<LibraryIndex> loadLibrary(const std::string& path);  // ws.library.missing | ws.library.corrupt
Status saveLibrary(const std::string& path, const LibraryIndex&);  // temp + rename
LibraryIndex rebuildLibrary(const std::vector<WorkspaceSighting>&, const std::vector<UnreadableLocation>&,
                            const std::optional<LibraryIndex>& previous, UtcTime now);
enum class ResolveKind { Found, Moved, Ambiguous, Missing, Unknown };
struct Resolution { ResolveKind kind; std::string path; std::vector<std::string> candidates; bool oldPathRejected; std::string message; };
using IdAtPath = std::function<std::optional<WorkspaceId>(const std::string&)>;
Resolution resolveWorkspace(LibraryIndex&, const WorkspaceId&, const IdAtPath&, const std::vector<WorkspaceSighting>&);
void recordOpened(LibraryIndex&, const WorkspaceSighting&, UtcTime);
std::vector<LibraryEntry> recentEntries(const LibraryIndex&, std::size_t limit);
bool forgetEntry(LibraryIndex&, const WorkspaceId&);
struct SessionAttention { bool needed = false; std::string reason; };
SessionAttention sessionAttention(const SessionRecord&);
Result<WorkspaceSighting> sightWorkspace(WorkspaceService&, std::string path);  // read-only
}
```

Rules: rebuild groups sightings by identity; one location -> Ok; several -> Ambiguous (path = previous path if among
them, else empty; otherPaths = all); previous entries not sighted -> Missing (kept, counts kept); lastOpened carried
over by identity. Resolve: remembered path still holds the identity -> Found; else sightings with that identity:
exactly one -> Moved (entry updated, state Ok); several -> Ambiguous (no path); none -> Missing; `oldPathRejected`
when the remembered path holds another identity. Entries sorted by title then identity (deterministic file).

## Fixtures / oracles

Core: memory-store workspaces (versions on two branches; a session record in the drafts with a running task and a
staged proposal) and synthetic sightings for move/copy/replace. CLI: real folders under a temporary root; moved with a
directory rename; copied with a recursive copy; another workspace created at the old path; a crashed session simulated
by writing a lock description with state "held" while no process holds the lock; SHA-256 of every workspace file
before/after; library file deleted and damaged.

## Project Structure

```text
include/midigenesis/workspace/library_index.h   src/workspace/library_index.cpp
src/cli_ws/ws_cli.cpp (library subcommands, folder scan)
tests/core_standalone/workspace_library_check.cpp   tests/workspace_import.cmake (registration)
tests/workspace_qt/test_ws_cli.cpp (library cases)   docs/guides/workspace-cli.md
```

## Complexity Tracking

None.
