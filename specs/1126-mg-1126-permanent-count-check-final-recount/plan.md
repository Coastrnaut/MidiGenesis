# Implementation Plan: MG-1126 Permanent count check and final recount (F43-G)

**Branch**: `round8/specs-wave5` (design); implementation on a Round 8 branch after X06 and the F43 predecessors | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

1. Rules file `tools/repo_check/data/docs-count-rules.tsv` (counting rule v2):
   - It ports v1's out-of-count classes as narrow patterns:
     - `.claude/skills/**` and the other R01 tool-config subfolders by name;
     - `.specify/templates/**` and `.specify/scripts/**`, keeping the constitution counted;
     - `.github/workflows/*.yml` (not a document extension anyway);
     - named `tools/<t>/data/` files;
     - test inputs under named `tests/` subfolders, each with a reason.
   - Prose-like files in `tests/` or `tools/*/data/` are listed only when reads.tsv shows a reader.
   - No pattern matches a whole top-level folder (MG-1053 input-error rule).
2. Ratchet file `tools/repo_check/data/docs-count-max.txt` (one integer, from the latest count record).
3. `docs_count.cpp` additions:
   - `--max-file FILE`;
   - `--record TSV`, which compares the counted list with a record's in-count rows and prints `ONLY-LIVE` and
     `ONLY-RECORD` lines;
   - `--ratchet-prev N`, which fails if the max value is above N.
4. CTest:
   - Driver `tests/repo_check/docs_count_live.cmake` builds the tracked list without `specs/` and holdout paths, then
     runs the gating count. It runs the full list as an informational second pass.
   - `governance.r8_docs_count_live` is the live test.
   - `governance.r8_docs_count_live_planted` covers 6 cases on planted roots under the test work folder.
   - Both are registered in `tests/repo_check/batches/mg-1126-count.cmake`.
5. Version 2 record: on the first landing commit, write count record 2 with the rule-by-rule difference from v1 and the
   paths whose class changed.
6. Final recount: after the last F43 wave, set the ratchet to 39, write the final record (path, owner, class,
   headroom), and run `governance.r8_docs_count_live` (pass) and `--record` (0 differences).

## Technical Context

**Language/Version**: C++20 (`mg_repo_check`), CMake 3.25
**Testing**: the two new tests, `governance.r8_docs_count_selftest`, `governance.r8_docs_spec_absence_fixture`, and the
`^(governance|docs)\.` tests
**Target Platform**: Windows x64 record; Linux and macOS CI
**Constraints**: the tool starts no process and opens no connection; holdout prune; no folder-wide exemption
**Scale/Scope**: about 4 h for the check and rules; the final recount after the waves

## Constitution Check

| Principle | Status |
|-----------|--------|
| I Native toolchains (C++ check, CMake driver) | PASS |
| II Offline (no network) | PASS |
| V Evidence (planted cases, records) | PASS |

Post-design: PASS.

## Project Structure

```text
tools/repo_check/checks/docs_count.cpp (flags added)
tools/repo_check/data/docs-count-rules.tsv, docs-count-max.txt (new)
tests/repo_check/docs_count_live.cmake, batches/mg-1126-count.cmake (new)
```

## Complexity Tracking

| Item | Why | Simpler alternative rejected |
|------|-----|------------------------------|
| ratchet file | lets the permanent test gate now while totals fall | disabled test until the end (rejected: no protection during the waves) |
