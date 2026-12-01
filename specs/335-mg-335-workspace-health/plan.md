# Implementation Plan: MG-335 Workspace health

**Branch**: `worktree-agent-a54e08f268e5d07b4` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free health module in `mg_core` (`include/midigenesis/workspace/health.h`): `assessHealth` turns host-supplied
facts (integrity problems or "unknown", free space, read-only cause) plus the service's newest version into a report
with typed issues and actions; `HealthGuardedStore` decorates any `WorkspaceStore` and refuses `write()` before any
change when integrity is not ok, free space is below the margin, or a previous write failed with a sticky store error
(`disk_full`, `io`, `corrupt`, `permission`) until `recheck()` passes. The command line adds `midigenesis_ws health`
and runs every write path (`command` writes, `import`) through the guard after a full integrity check at open; the
SQLite integrity probe is the adapter's `integrityProblems()`, free space comes from `std::filesystem::space` (the
caller's available bytes, S594).

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX
**Primary Dependencies**: mg_core (service, store port), mg_ws_cli + mg_workspace_qt (integrity, lock probe)
**Testing**: Qt-free `core.workspace_health_standalone` (memory store: injected commit failure, low-space probe,
corrupt blob, recheck); `test_ws_cli` health cases (clean, held by another session, damaged copy, `--min-free-mb`
beyond the drive, history unchanged, file bytes unchanged)
**Constraints**: no Qt in core; no migrations; health check never writes
**Scale/Scope**: ~300 lines core, ~120 lines CLI

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass: model and guard in core; probes in the host |
| V Test-first | Pass: red log |
| VI Honest | Pass: disk-full is simulated (probe and injected failure) and reported as simulated; no power-loss claim |
| Studio 2.0 | Pass: the guard wraps the single store; no second write path |

## Design

```cpp
namespace mg::ws {
inline constexpr std::uint64_t kDefaultMinFreeBytes = 64ull * 1024 * 1024;
enum class IntegrityState { Ok, Problems, Unknown };
enum class ReadOnlyCause { None, HeldByOtherSession, OpenedReadOnly, FileNotWritable };
struct HealthIssue { std::string code, message, action; };
struct HealthFacts {                                   // supplied by the host
    IntegrityState integrity = IntegrityState::Unknown; std::vector<std::string> problems;
    std::optional<std::uint64_t> freeBytes; std::uint64_t minFreeBytes = kDefaultMinFreeBytes;
    ReadOnlyCause readOnly = ReadOnlyCause::None; std::string readOnlyDetail;
    std::optional<Error> lastSaveFailure; };
struct LastCommit { std::uint64_t sequence; RevisionId id; UtcTime at; std::string author; std::string branch; };
struct HealthReport { IntegrityState integrity; std::vector<std::string> problems; std::optional<LastCommit> lastCommit;
    std::optional<std::uint64_t> freeBytes; std::uint64_t minFreeBytes; ReadOnlyCause readOnly; bool writesAllowed;
    std::vector<HealthIssue> issues; };
HealthReport assessHealth(WorkspaceService* svc, const HealthFacts& facts);  // svc may be null (cannot open)
Json healthToJson(const HealthReport&);
bool isStickyStoreError(std::string_view code);       // disk_full, io, corrupt, permission
class HealthGuardedStore final : public WorkspaceStore {
public:
    using SpaceProbe = std::function<std::optional<std::uint64_t>()>;
    HealthGuardedStore(WorkspaceStore& inner, SpaceProbe space, std::uint64_t minFreeBytes);
    void setIntegrity(IntegrityState s, std::vector<std::string> problems);
    Result<std::unique_ptr<StoreReader>> read() override;   // passes through
    Result<std::unique_ptr<StoreTransaction>> write() override;  // gate, then inner
    void observe(const Error&); template <class T> Result<T> watch(Result<T>);  // hosts report write outcomes
    bool readOnly() const override;
    Status recheck(IntegrityState integrity);           // clears the sticky failure when space and integrity are ok
    const std::optional<Error>& stickyFailure() const;
};
}
```

Refusal codes: `ws.health.corrupt`, `ws.health.integrity_unknown`, `ws.health.low_space`, `ws.health.save_failed`.
Implementation note (decided during implement): the transaction is not wrapped (a forwarding wrapper would have to
change whenever the storage port grows, which other features are extending); instead the guard records a sticky
error from a failed inner `write()` and hosts report write outcomes with `observe(error)` / `watch(result)`. Exit codes for refusals: 7 (low space, save failed), 5 (corrupt/unknown).

## Fixtures / oracles

Core: memory store with `failNextCommitForTest` (store error on commit) wrapped by the guard: commit fails, history
identical (version ids and head token), next write refused `ws.health.save_failed`, `recheck` with enough space
clears it, then commit succeeds; space probe returning 1 MiB: refused `ws.health.low_space`, history identical;
`setIntegrity(Problems)`: refused `ws.health.corrupt`. CLI: damaged copy (bytes after the first pages overwritten,
first page intact so it opens) -> `health` exit 5 and listed problems, write command refused, file bytes identical;
`--min-free-mb` larger than the drive -> write refused 7, history identical; lock held -> read-only cause reported.

## Project Structure

```text
include/midigenesis/workspace/health.h   src/workspace/health.cpp
src/cli_ws/ws_cli.cpp (health subcommand, guarded writes)
tests/core_standalone/workspace_health_check.cpp   tests/workspace_import.cmake
tests/workspace_qt/test_ws_cli.cpp (health cases)   docs/guides/workspace-cli.md
```

## Complexity Tracking

None.
