# Implementation Plan: Sanitizer runs, exact-candidate platform matrix, dependency review and walkthrough record

**Branch**: `specs/r8-next` (spec folder `specs/1094-mg-1094-sanitizers-platform-matrix-review`) | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1094-mg-1094-sanitizers-platform-matrix-review/spec.md`

## Summary

Request from F27 the `MIDIGENESIS_SANITIZE` option and three sanitizer CI jobs (R1); label the representative tests
`sanitize` from a committed set (R2); keep an empty-by-default suppressions file with a reason rule (R3); record the
sanitizer cells, the four-toolchain matrix and the dependency/walkthrough review under
`docs/lab/engineering/release/r8-candidate/`, checked by `mg_repo_check candidate-matrix` (R4); and plant one defect in
a test-only target to prove the AddressSanitizer job fails (R5).

## Technical Context

**Language/Version**: CMake 3.28 (option, labels), GitHub Actions YAML, C++20 (`tools/repo_check` check, test-only planted target)

**Primary Dependencies**: MG-1011/1012/1014 (CI files, order S3), MG-1092/1093 (stress tests), MG-1084, MG-1078, MG-1091

**Storage**: `tests/reliability/sanitize_set.txt`, `tests/reliability/sanitizer_suppressions.txt`, `docs/lab/engineering/release/r8-candidate/{sanitizers.tsv,platform-matrix.tsv,review.md}`

**Testing**: `governance.r8_candidate_matrix`, `governance.r8_candidate_matrix_selftest`, `governance.r8_sanitize_set`; sanitizer CI jobs

**Target Platform**: Windows MSVC (manual ASan), Linux GCC and Clang (ASan+UBSan, TSan on Clang), macOS AppleClang (matrix row)

**Project Type**: build option, CI jobs and release records

**Performance Goals**: each sanitizer job under the CI job limit (sharded if needed); normal CI time unchanged

**Constraints**: off by default; refused in Release/gate; no frozen bin-root, freeze worktree, reserve binaries or run folders; no quiet-window runs; no human study

**Scale/Scope**: about 30-60 labelled tests; 4 toolchains; 3 dependency checks

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| I Native toolchains | PASS | Windows of record unchanged; Linux/macOS development rows; option off by default |
| V Test-first evidence | PASS | planted defect proves the job catches errors |
| VI Honest claims | PASS | every cell has a state; walkthrough not fabricated |
| VII Provenance | PASS | matrix rows name one commit and logs |

## Project Structure

```text
specs/1094-mg-1094-sanitizers-platform-matrix-review/ (plan, research, data-model, quickstart, contracts/candidate-matrix.md, tasks)
cmake/MidiGenesisCompilerFlags.cmake            (option, by F27 request)
.github/workflows/linux-ci.yml, windows-ci.yml  (sanitizer jobs, by F27 request)
tests/reliability/sanitize_set.txt, sanitizer_suppressions.txt, planted_asan/ (test-only target)
tools/repo_check/checks/candidate_matrix.cpp    (new)
docs/lab/engineering/release/r8-candidate/      (records)
```

**Structure Decision**: build and CI edits are F27-owned files written on request in S3 order; records are
engineering-owned release documents.

## Phase outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/candidate-matrix.md](contracts/candidate-matrix.md), [quickstart.md](quickstart.md)

## Post-design Constitution Check

Unchanged, all PASS.

## Complexity Tracking

None.
