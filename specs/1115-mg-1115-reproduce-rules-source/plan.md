# Implementation Plan: MG-1115 Reproduce rules source (F43-D1)

**Branch**: `round8/specs-wave5` (design); implementation on a Round 8 branch after the experiments end and MG-1113 | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

1. Base value: on the base commit run `evidence.r7_reproduce_tracks` and record `rules.sha256` (dev fixtures) as a
   constant in `tests/r6/r7/repro_harness.cpp --case tracks`.
2. Pin: in `tools/evidence/reproduce_track.h` add `kReproductionRulesCommit` (40 hex) and `kReproductionRulesSha256`
   beside `kReproductionRules` (path unchanged).
3. Read: `reproduce_track.cpp` gets the bytes from `--rules-file FILE` if given, else `git -C <root> show
   <commit>:<path>`; computes sha256; mismatch or missing object -> `EvidenceError(kExitValidation,
   "evidence.validation.rules_pin", ...)`; writes `rules: { path, commit, sha256 }`.
4. Schema: `kReproduceTrackSchema` from `midigenesis.r7.reproduce_track.v1` to `.v2`; repro_harness.cpp expects v2.
5. Tests: `repro_harness.cpp --tracks` new cases: pass with `--rules-file`, mismatch fail, working-tree file absent
   pass; base sha256 compare.
6. Reader guard: `governance.r8_reproduce_rules_readers` (C++ `mg_repo_check reproduce-rules-readers`) lists every hit of
   `v2/reproduction-rules.md` (holdout pruned, name lists filtered) and fails on any open of the working-tree path
   (a hit inside code that passes the path to a file-open call); cite-only hits are listed in a table.

## Technical Context

**Language/Version**: C++20 (mg_evidence, mg_repo_check), Python test harness (existing) | **Testing**:
`evidence.r7_reproduce`, `evidence.r7_reproduce_tracks`, new `governance.r8_reproduce_rules_readers`,
`docs.track_b_runbook` | **Target Platform**: Windows x64 record; Linux, macOS CI | **Constraints**: offline, local
git only; frozen and pinned JSON untouched; dev fixtures only | **Scale/Scope**: about 2-3 h

## Constitution Check

| Principle | Status |
|-----------|--------|
| I Native toolchains | PASS |
| II Offline (local git object only) | PASS |
| V Evidence (base hash, planted mismatch) | PASS |
| VII Provenance (commit + sha256 pin) | PASS |

Post-design: PASS.

## Project Structure

```text
tools/evidence/reproduce_track.h, reproduce_track.cpp
tests/r6/r7/repro_harness.cpp
tools/repo_check/checks/reproduce_rules_readers.cpp (+ registration), its CTest
```

## Complexity Tracking

None.
