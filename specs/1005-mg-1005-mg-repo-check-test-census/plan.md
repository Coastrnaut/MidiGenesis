# Implementation Plan: Test census from the CTest json-v1 listing

**Branch**: `round8/mg-1005-1010-census` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1005-mg-1005-mg-repo-check-test-census/spec.md`

## Summary

Add `mg_repo_check test-census`: it reads `ctest --show-only=json-v1` listings (one per configuration, written by a
CMake driver), resolves each test's registration chain, runner key, properties, named files, Python use and timing
(from existing LastTest.log or CTestCostData.txt files, kind recorded), and writes one TSV row per test and
configuration (schema `mg.test_census/1`), a per-configuration summary (registrations, runner families, cases and
assertions `unknown`, digest) and a scope log. Re-review with `--previous` carries sign-off only across an unchanged
fingerprint and marks changed, added, uncertain and critical rows `needs-review` (Q-R8-2). A bounded inventory walk
(`--inventory-root`) lists registration files no row points at, never following links and never descending into the
fixed exclusion names (`r6-holdout*`, root `out`, `.git`, `.claude`, `build`, `node_modules`). The json-v1 reader and
the argument helper move into `tools/repo_check/helpers/ctest_json.cpp`; `windows-only-labels` and `test-honesty`
switch to it with unchanged verdicts.

## Technical Context

**Language/Version**: C++20 (MSVC 14.5x on Windows of record; GCC/Clang/Apple Clang on the dev platforms)

**Primary Dependencies**: standard library; mg_core's Qt-free JSON reader (`include/midigenesis/core/json.h`) as every
mg_repo_check check; the in-tree sha256 already linked into mg_repo_check (`tests/oracles/fileformat/sha256.cpp`)

**Storage**: files only: input listings and timing files, output `census.tsv`, `summary.txt`, `scope.log` in `--out`

**Testing**: planted self-test cases (`--self-test`) and CTest registrations in `tests/repo_check/batches/r8-g2.cmake`;
CMake driver `tests/governance/r8/test_census.cmake` writes the build's own listing (`--show-only`, no test runs)

**Target Platform**: Windows x64 (record), Linux and macOS (dev); no platform-specific call (std::filesystem only)

**Project Type**: command-line repository tool (subcommand of an existing program)

**Performance Goals**: census of a 2,008-test, ~7 MB listing in well under the 300 s CTest default; no timing claim is
made (paid window: no timing measurements)

**Constraints**: starts no process, opens no network; reads only the given files and the inventory roots; never
reads below an excluded name; deterministic output; paths in output root-relative (`<src>`, `<build>`)

**Scale/Scope**: about 2,008 tests x up to 4 configurations per run (~9,000 rows)

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I Native toolchains: C++20 inside the existing mg_repo_check target; std::filesystem only, no Windows-only call. PASS
- II Local-first, offline, deterministic: no process, no network; byte-identical output for identical inputs (FR-016).
  PASS
- III Modular: the check registers itself (MG_REPO_CHECK); the group batch file is globbed; the one shared helper is
  a new file in helpers/ plus one CMake source line. PASS
- IV MIDI correctness: not touched. N/A
- V Test-first, evidence: planted self-test cases first (tasks order), CTest registrations named in the contract. PASS
- VI Honest quality: cases/assertions never invented (SC-004); timing kind always stated, unknown never zero; no
  timing sample taken (paid window). PASS
- VII Provenance and privacy: home and checkout paths replaced by placeholders; holdout never walked (FR-012). PASS
- Scope constraints: mg_core untouched; no ledger write; no gated spec edited; tests/governance/CMakeLists.txt (S11)
  not edited (registration lives in the group batch file, S1 append-only). PASS

Post-design re-check (after Phase 1): unchanged, all PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1005-mg-1005-mg-repo-check-test-census/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/test-census-cli.md
└── tasks.md            (/speckit-tasks)
```

### Source Code (repository root)

```text
tools/repo_check/
├── CMakeLists.txt                     # + helpers/ctest_json.cpp (S1)
├── repo_check.h                       # + shared listing reader declarations (argValue, CTest listing types)
├── helpers/ctest_json.cpp             # new: json-v1 reader, backtrace chain, program key, argValue
└── checks/
    ├── test_census.cpp                # new: test-census run + self-test
    ├── windows_only_labels.cpp        # reader swap only
    └── test_honesty.cpp               # reader swap only
tests/
├── governance/r8/test_census.cmake    # new: driver writes the listing, runs the census and the self-test
└── repo_check/
    ├── batches/r8-g2.cmake            # new: G2 group registrations
    └── parity/r8-g2.json              # new: parity record (new checks, replaces no file)
```

**Structure Decision**: one new check file plus one new helper in the existing mg_repo_check program; group
registrations in a G2 batch file (globbed), so no shared registration list is edited.

## Complexity Tracking

No violations.
