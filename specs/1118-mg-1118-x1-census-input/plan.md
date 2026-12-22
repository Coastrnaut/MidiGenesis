# Implementation Plan: MG-1118 X1 census input (F43-D4)

**Branch**: `round8/specs-wave5` (design); implementation on a Round 8 branch after the experiments end and MG-1113 | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

1. Copy `docs/lab/paper/exp/briefs.json` byte-unchanged to `tests/fixtures/x1_census/briefs.json`; check its sha256 is
   `3b1a61af473c1be0c3090b3daa37a0fc33b7ee4049acc3cdb88ad2ff5a124c72` (the `artifact-manifest.json` pin).
2. `tests/cmake/x1_census.cmake`: `set(BRIEFS tests/fixtures/x1_census/briefs.json)`, add `BRIEFS_SHA256` and a
   `file(SHA256 ...)` guard before any command runs (`x1_census: briefs sha256 <actual> != pinned <expected>`, FATAL);
   the header comment cites the runner and the source as `<base commit>:docs/lab/paper/exp/x12_run.py` and
   `<base commit>:docs/lab/paper/exp/briefs.json`.
3. `tests/cmake/x1_census_negative.cmake`: add two cases: (a) a copy root holding the MGL fixture folders and
   `tests/fixtures/x1_census/briefs.json` but no `docs/lab/paper/exp/` passes the census; (b) the same root with one
   byte of the briefs copy changed fails with the sha256 message.
4. `hashes_v2.tsv` stays byte-unchanged (brief rows key on brief id and prose hash, not the file path).

## Technical Context

**Language/Version**: CMake 3.25 script mode | **Testing**: `regression.x1_census`, `regression.x1_census_negative`
| **Target Platform**: Windows x64 record; Linux, macOS CI | **Constraints**: no version-control process in the
scripts; no edit under `docs/lab/paper/`; `hashes_v2.tsv` unchanged | **Scale/Scope**: about 1 h (plus the 900 s
census runs)

## Constitution Check

| Principle | Status |
|-----------|--------|
| I Native toolchains (portable CMake) | PASS |
| II Offline | PASS |
| V Evidence (sha256 guard, planted byte) | PASS |
| VII Provenance (commit-path citation, manifest pin) | PASS |

Post-design: PASS.

## Project Structure

```text
tests/fixtures/x1_census/briefs.json (new, byte copy)
tests/cmake/x1_census.cmake
tests/cmake/x1_census_negative.cmake
```

## Complexity Tracking

None.

## Results (2026-12-22, slot-2, Release Ninja build)

- regression.x1_census and regression.x1_census_negative (copy-root and planted-byte cases) pass against the pinned tests/fixtures/x1_census/briefs.json; no file under docs/lab/paper changed against origin/main.
