# Implementation Plan: One set of hash helpers and an oracle-contamination guard

**Branch**: `round8/mg-1023-1027-errors-helpers` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1026-mg-1026-hash-helpers/spec.md`

## Summary

- New header-only `include/midigenesis/core/hash.h` (Qt-free, no new source file, so no S6 edit):
  `kMgFnvBasis = 1469598103934665603`, `kStdFnvBasis = 14695981039346656037`, `kFnvPrime = 1099511628211`,
  `fnv1a64Update(h, bytes)`, `fnv1a64(bytes, basis)`; `crc32Update(crc, data, size)` (constexpr table, IEEE reflected)
  and `crc32(bytes)`; `sha256HexLf(text)` (drops CR before LF, then `sha256Hex`). SHA-256 itself stays in
  src/core/project.cpp (declared in core/project.h); hash.h re-exports those declarations by including project.h.
- `sha256File` (project.cpp:86): add a regular-file check before opening (folder/missing -> `io.read`, "the file cannot
  be opened" kept for open failure; "not a regular file" for a folder). On Windows a folder already fails to open; on
  POSIX `ifstream` can open a folder, so this closes the empty-digest path.
- Moves (outputs unchanged):
  - `mg::fnv1a64(text)` in src/core/random.cpp forwards to `fnv1a64(text, kMgFnvBasis)`.
  - src/pianoroll/proposal.cpp:16 `Fnv` struct, src/orchestration/pairwise_judge.cpp:39 (keeps its seeded basis
    argument), src/mcp/studio/studio_toolsafety_fuzz.cpp:55, include/midigenesis/workspace/ids.h:152 (project basis),
    src/mgl/motif.cpp:38 (standard basis) -> `fnv1a64Update`/`fnv1a64`.
  - src/workspace/archive_container.cpp:75 `crc32Update` becomes a forward to the core one (declaration in
    workspace/archive_container.h kept for its callers); tools/repo_check/checks/shot_util.cpp:75 `crc32` forwards.
  - src/analysis/corpus.cpp:99 `sha256LfOf` uses `sha256HexLf`.
  - tools/repo_check: shot_util.cpp:31 `sha256Hex` and ux_inventory.cpp:53 `sha256Hex` forward to `mg::sha256Hex`;
    release_util.h:298 `rel::sha256Hex` and r6_283_util.h:248 call `mg::sha256Hex`; includes of
    tests/oracles/fileformat/sha256.h removed; tools/repo_check/CMakeLists.txt:46 drops the oracle sha256.cpp (smf.cpp
    stays, MG-862 exception).
  - Moved as well (found while removing the oracle source from the checker, T025): the six other checker users of
    the oracle `sha256Hex` (claims_docs.cpp, daw_reports.cpp, protocol.cpp, r6_284_util.h, release_readiness.cpp,
    studio_cli.cpp) call `mg::sha256Hex`; daw_reports.cpp keeps its smf.h include (MG-862 exception).
- Kept with reason: src/analysis/analysis.cpp:596 and src/pianoroll/render_cache.cpp:21 (hash whole values, not bytes);
  tools/ledger/sha256.cpp (no mg_core link, S2); tools/evidence/zipstore.cpp:33 (RC1 binary, S9); tests/oracles sha256
  (independence); checker SHA-1 (out of scope).
- Guard: `tests/governance/r8/oracle_contamination.cmake` (cmake -P), exception list
  `tests/governance/r8/oracle_contamination_allow.txt` (`tools/repo_check/CMakeLists.txt tests/oracles/fileformat/smf.cpp
  MG-862 independent DAW-report MIDI reader`), plantings under `tests/governance/r8/planted/oracle_contamination/`
  (`build/CMakeLists.txt` naming an oracle source, `include/bad.cpp` including an oracle header). CTest
  `governance.r8_oracle_contamination` appended to tests/governance/CMakeLists.txt (S11 after MG-1004 and MG-1021).
- Tests: `tests/core/util/hash_check.cpp` with `core.util_hash_vectors`, `core.util_hash_large_file` (RUN_SERIAL),
  `core.util_hash_errors`, `core.util_crc_fnv`.

## Technical Context

**Language/Version**: C++20; CMake 3.25 script mode for the guard

**Primary Dependencies**: none new

**Storage**: N/A (test writes one 300 MiB temp file in its build folder)

**Testing**: CTest; existing tests of moved callers (pianoroll, pairwise judge, mgl motif, workspace ids/archive,
corpus, repo_check shot/ux/release) are the zero-change regression

**Target Platform**: Windows x64 (record), Linux, macOS

**Project Type**: core library + tools

**Performance Goals**: none measured (paid window)

**Constraints**: outputs and fixture hashes unchanged; Qt-free; no new source file in src/; RC1/S2 files untouched

**Scale/Scope**: 1 header, ~11 forward edits, 1 CMake line removed, 1 guard script + 2 plantings, 1 test file

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I Native toolchains: portable C++ and CMake only. PASS
- II Deterministic: every value unchanged; published vectors typed by hand. PASS
- III Modular / Qt-free core: header-only in core, no Qt. PASS
- V Test-first: vectors and caller regressions before moves. PASS
- VI Honest quality: oracle independence strengthened (product stops compiling oracle code). PASS
- Scope: S1/S11 append only; S2, S6, S9 untouched. PASS

Post-design re-check: unchanged, all PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1026-mg-1026-hash-helpers/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/hash-helpers.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/core/hash.h                 NEW (header-only)
src/core/project.cpp                            sha256File regular-file check
src/core/random.cpp                             fnv1a64 forward
src/pianoroll/proposal.cpp, src/orchestration/pairwise_judge.cpp, src/mcp/studio/studio_toolsafety_fuzz.cpp,
src/mgl/motif.cpp, include/midigenesis/workspace/ids.h      FNV moves
src/workspace/archive_container.cpp             crc32Update forward
src/analysis/corpus.cpp                         sha256HexLf
tools/repo_check/checks/{shot_util.cpp,ux_inventory.cpp,release_util.h,r6_283_util.h}
tools/repo_check/CMakeLists.txt                 drop oracle sha256.cpp (S1)
tests/core/util/hash_check.cpp                  NEW
tests/core/CMakeLists.txt                       append
tests/governance/r8/oracle_contamination.cmake, _allow.txt, planted/oracle_contamination/   NEW
tests/governance/CMakeLists.txt                 append (S11)
```

**Structure Decision**: header-only core helpers; guard as a CMake script beside the other governance checks.

## Complexity Tracking

No constitution violations.
