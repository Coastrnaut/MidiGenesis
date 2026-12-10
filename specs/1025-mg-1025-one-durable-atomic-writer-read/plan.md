# Implementation Plan: One durable atomic writer, one reader and shared path helpers

**Branch**: `round8/mg-1023-1027-errors-helpers` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1025-mg-1025-one-durable-atomic-writer-read/spec.md`

## Summary

Add file and path helpers to the platform seam (`include/midigenesis/core/platform.h`, `src/platform/platform.cpp`
for the portable part, `platform_windows.cpp` / `platform_posix.cpp` for the device flush and replace), so mg_core,
tools and later mg_ledger share them:

- `mg::platform::saveAtomic(path, bytes, SaveOptions{keepBackup, faultStep, pauseBeforeReplace})` -> `mg::Status`:
  unique temp `.<name>.<pid>-<counter>.tmp` in the target folder, write, flush to device (Windows `FlushFileBuffers`
  on the file handle; POSIX `fsync`), optional `.bak` copy, replace (Windows `MoveFileExW(MOVEFILE_REPLACE_EXISTING |
  MOVEFILE_WRITE_THROUGH)`; POSIX `rename` then `fsync` of the folder), temp removed on every failure. Codes:
  `io.open`, `io.write` (write and flush), `io.backup`, `io.rename`.
- `mg::platform::readLimited(path, maxBytes)` -> `mg::Result<std::string>` (`io.not_found`, `io.too_large`, `io.open`,
  `io.read`); never "" for failure.
- `mg::pathToGenericUtf8(path)` in `core/fs.h` beside `pathToUtf8`; `mg::isInsideDir(target, dir, CaseRule)` and
  `mg::findRepoRoot(start, marker)` in a new header-only `include/midigenesis/core/paths.h` (std::filesystem only).
- `writeTextAtomic` (src/core/project.cpp:105) and `midi::writeFileAtomic` (src/midi/smf.cpp:751) become forwards that
  translate the shared result back to their exact current codes and messages; `readText` (project.cpp:141) and
  `midi::readFileBytes` (smf.cpp:737) likewise.
- Callers moved (identical semantics): `insideDir` in src/cli/studio_core.cpp:298 and src/cli/studio_album_export.cpp:86
  -> `isInsideDir(..., CaseRule::Exact)`; `findRoot` in tools/repo_check/helpers/paths.cpp:25 -> `findRepoRoot(start,
  "CMakePresets.json")` if the code review confirms identical behaviour (absolute + lexically_normal + walk up).
- Kept with reason (research R6): platform.cpp `readBytes`/`writeBytes` (callers rely on ""/false), ws_cli.cpp:390
  (always case-insensitive, user-visible rule), mcp/workspace.cpp:24 (no canonicalization; MCP sandbox semantics),
  studio_theory_fixtures.cpp:61, disk_fault.cpp:72 (`inside` with weakly_canonical but no `absolute`), corpus.cpp:647
  (strict proper ancestor), candidate_export.cpp:45 (hard link, no overwrite).
- `io.open`, `io.backup` appended to the MG-1023 registry.
- Tests `tests/core/util/file_io_check.cpp`: `core.util_save_atomic_faults`, `core.util_save_atomic_kill`,
  `core.util_save_atomic_race`, `core.util_read_limited`, `core.util_paths`.

## Technical Context

**Language/Version**: C++20 (MSVC record; GCC/Clang/Apple Clang dev)

**Primary Dependencies**: std::filesystem, std::fstream; Win32 (`CreateFileW`, `WriteFile`, `FlushFileBuffers`,
`MoveFileExW`) in platform_windows.cpp; POSIX (`open`, `write`, `fsync`, `rename`) in platform_posix.cpp

**Storage**: local files

**Testing**: one CTest program in `mg_core_tests`; the kill case re-invokes the runner as a child
(`$<TARGET_FILE:mg_core_tests>` passed as an argument) and uses the existing test harness runner
(tests/harness/subprocess.h `mgh::run`, timeout kills the child tree); existing project/MIDI/golden tests are the
byte-identity regression

**Target Platform**: Windows x64 (record), Linux, macOS (dev)

**Project Type**: platform seam and core library

**Performance Goals**: none measured (paid window); one extra device flush per save (assumption: saves are small)

**Constraints**: written bytes, codes and messages unchanged; Qt-free; no new library or source file in src/ (the
platform files already exist; S6 untouched); tools/evidence, tools/ledger and test helpers not edited

**Scale/Scope**: ~4 platform functions, 1 new header, 4 forwards, 3 caller moves, 1 test file

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I Native toolchains: Windows code in platform_windows.cpp only, POSIX in platform_posix.cpp (platform seam rule,
  platform.h header comment). PASS
- II Local-first, deterministic: no network; content written unchanged. PASS
- III Modular: forwards keep every public name; new helpers additive. PASS
- IV MIDI correctness: MIDI bytes unchanged; golden tests are the regression. PASS
- V Test-first: fault/kill/race tests precede the switch-over of the forwards (tasks order). PASS
- VI Honest quality: no durability timing claim; the POSIX folder-flush exception is documented (FR-003). PASS
- VII Privacy: messages name paths only, never content. PASS
- Scope: S12 first writer; S6, S2, S9 untouched; RC1 paths untouched. PASS

Post-design re-check: unchanged, all PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1025-mg-1025-one-durable-atomic-writer-read/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/file-io-paths.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/core/platform.h     saveAtomic, SaveOptions, SaveStep, readLimited
src/platform/platform.cpp               portable parts (temp name, backup, read, cleanup)
src/platform/platform_windows.cpp       device flush + write-through replace
src/platform/platform_posix.cpp         fsync + rename + folder fsync
include/midigenesis/core/fs.h           pathToGenericUtf8
include/midigenesis/core/paths.h        NEW isInsideDir, CaseRule, findRepoRoot (header-only)
include/midigenesis/core/errors.h       append io.open, io.backup
src/core/project.cpp                    writeTextAtomic/readText forwards
src/midi/smf.cpp                        writeFileAtomic/readFileBytes forwards
src/cli/studio_core.cpp, src/cli/studio_album_export.cpp   insideDir -> isInsideDir
tools/repo_check/helpers/paths.cpp      findRoot -> findRepoRoot (if identical)
tests/core/util/file_io_check.cpp       NEW
tests/core/CMakeLists.txt               append registration
```

**Structure Decision**: OS-specific code stays behind the existing platform seam files; path helpers are header-only.

## Complexity Tracking

No constitution violations.
