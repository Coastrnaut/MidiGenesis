# Implementation Plan: MG-3493 Repair refused for a role without permission

**Branch**: `feat/spec-ahead-4` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

`requestRepair(song, finding)` (include/midigenesis/shell/findings_repair.h:36; refusal order in the header comment:
unavailable -> no_target -> copy -> no_change -> locked -> outside_scope) gains an overload with a requester:
`requestRepair(song, finding, const RepairRequester&)`. The check runs first: a role is permitted only when
`orch::findRoleProfile(role)` (orchestration/role.h:29) exists and has `proposesChanges == true`; otherwise the result
is `refused` / `repair.not_permitted` with the original hash and no copy. The two-argument form stays and means the
person (old route unchanged). Today the permitted roles are the 14 composer and specialist roles; the 6 with
`proposesChanges = false` (independent_critic, harmonic_analyst, rhythmic_analyst, mix_texture_reviewer, reviewer,
coordinator; src/orchestration/roles/role.cpp:134-275) are refused. `toJson(RepairResult)` is unchanged in shape (the
code field carries the new value). Both files are in mg_core (src/CMakeLists.txt:12, module `shell`).

## Technical Context

**Language/Version**: C++20 · **Primary Dependencies**: mg_core (shell, orchestration, analysis) · **Storage**: none ·
**Testing**: new mode in a new program `tests/core_standalone/repair_permission_check.cpp` on mg_core_tests, beside
tests/core_standalone/findings_repair_check.cpp · **Target Platform**: all · **Project Type**: library ·
**Performance Goals**: n/a · **Constraints**: Qt-free, offline, deterministic · **Scale/Scope**: ~1.5 h

## Constitution Check

- Qt-free core: shell and orchestration are mg_core modules. PASS
- Role limits ("a role never approves or mutates", role.h header): strengthened. PASS
- Tests with planted cases; no provider; no metric rows. PASS. Post-design: PASS.

## Project Structure

```text
include/midigenesis/shell/findings_repair.h       # RepairRequester, overload, kRepairNotPermitted, order comment
src/shell/findings_repair.cpp                     # permission check first
tests/core_standalone/repair_permission_check.cpp # new: modes ac01, ac02
tests/findings_repair.cmake                       # registers backlog.mg3493.ac01, backlog.mg3493.ac02
```

## Test plan

- Feature regex: `^backlog\.mg3493\.ac0[12]$`
- Regression: `^core\.findings_repair$|finding_audition|^backlog\.cap_`  (MG-1057 and MG-3779 checks unchanged)
- Planted: `planted-open-check` (a permission function that allows every role: ac01 must fail it),
  `planted-closed-check` (one that refuses every role: ac02 must fail it). The oracle is an expected table written in
  the test (the 6 refused role ids, the 14 permitted ones, an unknown id). The product's results are compared with it;
  each planted stand-in is a test-side function producing results for the same requests, run through the same
  comparison, and the test passes only when the comparison reports it unequal. No test switch is added to product code.

## Splits

None (no GUI part: no role reaches repair in the studio yet).

## Complexity Tracking

None.
