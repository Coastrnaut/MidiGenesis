# Implementation Plan: MG-1121 Paper merge by research's map (F43-D0)

**Branch**: `round8/specs-wave5` (design); implementation on a Round 8 branch after X06 and research's closing verdict | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

Engineering builds two checks and lands research's merge commits in small waves behind them.

1. Fixtures from the base commit (the last commit before research's first merge commit lands):
   `tests/fixtures/r8_paper_merge/outline-census.tsv` (header: base commit; rows `claim\treason\tE\tcitekey\tlocator`,
   sorted) and `final-set.txt` (header: base commit and research map commit e34ec8af3; 19 paths, then the 8 record
   paths with their base sha256 and `deviations.md` with its base sha256 and byte length). Both `-text`.
2. `mg_repo_check outline-census` (new `tools/repo_check/checks/outline_census.cpp`): parse `## C<nn>`, `### C<nn>-R<n>`
   and `- E<n>: [<citekey>] <locator>: <finding>` (locator = text between `] ` and the first `: ` that follows a page or
   section reference; the parser rule is fixed against the base file so all 392 base lines parse); compare with the
   fixture; print missing, extra and changed keys; `--self-test` plants a dropped E-line, a renamed reason id and a
   changed locator.
3. `mg_repo_check paper-final-set` (new `paper_final_set.cpp`): tracked files under `docs/lab/paper` from the file list
   (`git ls-files` output passed in by the CTest driver, filtered with `grep -iv holdout`-equivalent exclusion of any
   path containing `holdout`, case-insensitive) equal the 17; the 2 outside paths exist; the 8 records hash to the
   fixture; `deviations.md` starts with the base bytes.
4. CTest `governance.r8_outline_census` and `governance.r8_paper_final_set` in a new batch file
   `tests/repo_check/batches/mg-1121-paper.cmake`. `governance.r8_paper_final_set` is registered `DISABLED` until
   research's final merge wave lands (before then the paper still has 562 files); `governance.r8_outline_census` runs
   from the start (the outline is unchanged until research touches it).
5. Landing procedure (lead, per wave): research's wave commit; check it removes no path that an open D1-D6 feature
   reads (the six features' reader lists); run the two checks plus the six reader tests; batch gate; record. Waves with
   hash-pinned deletions also need X06, amendment 11 a and MG-1123's locator verifier green.

## Technical Context

**Language/Version**: C++20 (`mg_repo_check`), CMake 3.25 | **Testing**: `governance.r8_outline_census`,
`governance.r8_paper_final_set`, the six D1-D6 reader tests, `governance.r8_locator_rows` (MG-1123) | **Target
Platform**: Windows x64 record; Linux, macOS CI | **Constraints**: engineering writes no paper text; offline; holdout
names filtered from every list | **Scale/Scope**: checks about 3 h; landing waves by research's schedule

## Constitution Check

| Principle | Status |
|-----------|--------|
| I Native toolchains (C++ checks) | PASS |
| II Offline | PASS |
| V Evidence (census fixture, planted defects) | PASS |
| VII Provenance (base commit in fixture headers, locator rows) | PASS |
| Research ownership (CLAUDE.md research section) | PASS: engineering lands, does not author |

Post-design: PASS.

## Project Structure

```text
tools/repo_check/checks/outline_census.cpp, paper_final_set.cpp (new)
tests/fixtures/r8_paper_merge/outline-census.tsv, final-set.txt (new, -text)
tests/repo_check/batches/mg-1121-paper.cmake (new)
```

## Complexity Tracking

| Item | Why | Simpler alternative rejected |
|------|-----|------------------------------|
| `paper-final-set` registered DISABLED until the last wave | the 562 -> 17 transition spans several waves | a per-wave expected list (rejected: one list per wave is churn; the census guards the outline throughout) |
