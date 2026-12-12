# Implementation Plan: MG-1122 Research files outside the paper (F43-D7)

**Branch**: `round8/specs-wave5` (design); implementation on a Round 8 branch after research's second map | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

1. Wording note: copy the second map's rows into `specs/1122-.../map-rows.tsv` (path, action, target) at the map's commit.
2. Reader table: `mg_repo_check research-map-readers --rows map-rows.tsv --table` writes `reader-table.tsv`
   (path, reader file:line or `none`, new source, test). Search scope and holdout prune as in Clarifications.
3. For each reader: repoint to a fixture under `tests/` (bytes unchanged) or a pin `{commit, path, sha256}` read
   with `git show`; record the reader test's result before and after.
4. Guard: CTest `governance.r8_research_map_readers` = the same check in verify mode: fails on any working-tree read of
   a moved or retired row path, on a planted reader, and on any byte change in the protected set (registration files,
   8 records, `deviations.md`).
5. Research then moves, merges or retires the files; engineering lands them through gates.

## Technical Context

**Language/Version**: C++20 (`mg_repo_check`), CMake 3.25 | **Testing**: new `governance.r8_research_map_readers`,
each reader's own test, `mg_ledger registration-unchanged` | **Target Platform**: Windows x64 record; Linux, macOS CI |
**Constraints**: offline; never `out/` or the holdout; no research text edits | **Scale/Scope**: unknown until the map;
split by rule 7 if over 3 h (a wording note lists the split)

## Constitution Check

| Principle | Status |
|-----------|--------|
| I Native toolchains | PASS |
| II Offline | PASS |
| V Evidence (before/after reader results) | PASS |
| VII Provenance (pins with sha256) | PASS |

Post-design: PASS.

## Project Structure

```text
specs/1122-mg-1122-research-files-outside-paper/map-rows.tsv, reader-table.tsv (implement time)
tools/repo_check/checks/research_map_readers.cpp (+ registration), its CTest and planted fixture
repointed readers under tests/, tools/, scripts/ as the table names
```

## Complexity Tracking

None.
