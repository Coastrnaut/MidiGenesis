# Contract: file I/O and path helpers (MG-1025)

## include/midigenesis/core/platform.h (namespace mg::platform)

```text
enum class SaveStep { None, Create, Write, Flush, Backup, Replace };
struct SaveOptions { bool keepBackup = false; SaveStep failAt = SaveStep::None; bool pauseBeforeReplace = false; };
mg::Status saveAtomic(const std::filesystem::path& target, std::string_view bytes, const SaveOptions& = {});
mg::Result<std::string> readLimited(const std::filesystem::path& path, std::size_t maxBytes);
```
Never throw. Error messages name the path; the system message (if any) follows ": ".

## include/midigenesis/core/fs.h
`std::string pathToGenericUtf8(const std::filesystem::path&)` (generic `/` form, UTF-8).

## include/midigenesis/core/paths.h (namespace mg)
```text
enum class CaseRule { Exact, Insensitive };
bool isInsideDir(const std::filesystem::path& target, const std::filesystem::path& dir, CaseRule);
mg::Result<std::filesystem::path> findRepoRoot(const std::filesystem::path& start, std::string_view marker);
```
`isInsideDir`: weakly_canonical(absolute(x)) of both, component-wise prefix, empty components skipped, the folder
itself is inside. `findRepoRoot`: absolute + lexically_normal start, walk up until `<dir>/<marker>` is a regular file;
`io.not_found` at the file-system root.

## Forwards (unchanged signatures, codes and messages)
- `mg::writeTextAtomic`, `mg::readText` (src/core/project.cpp)
- `mg::midi::writeFileAtomic`, `mg::midi::readFileBytes` (src/midi/smf.cpp)

## Tests (CTest)
| Test | Covers |
|---|---|
| core.util_save_atomic_faults | FR-001, FR-002, FR-004, SC-001 |
| core.util_save_atomic_kill | FR-002, SC-002 (child killed before replace) |
| core.util_save_atomic_race | SC-002 (20 rounds, 2 writers) |
| core.util_read_limited | FR-006, SC-003 |
| core.util_paths | FR-007, FR-008, SC-003 |
| existing project/MIDI/golden tests | FR-005, FR-011, SC-004 |
