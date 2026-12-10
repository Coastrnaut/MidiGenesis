# Implementation Plan: Retire obsolete checks and relabel (MG-1087)

**Branch**: `round8/mg-1086-1087-lifecycle` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1087-mg-1087-retire-obsolete-checks-relabel/spec.md`

## Summary

Add the retirement record and its native policy. `tests/governance/retirement.json` (`mg.r8.retirement/1`) records
retired governance tests (former disposition, historical paths, protected invariant, replacement, approval, MG id)
and relabels (old name → new name). `mg_repo_check retirement` reads the live CTest json-v1 list, the retirement table
and the MG-1004 disposition table and reports retired tests still registered, unguarded invariants, stale disposition
rows, relabel targets not registered and stale references to retired/old names in registration, gate, preset and
workflow files; absent historical paths are counted, never a defect (R8F03-AC01). The TL-009 snapshot rule drops
exactly the recorded names through a CMake helper `tests/r6/process/retired_names.cmake`. The real table is empty, so
no real check is retired or relabelled before X06.

## Technical Context

**Language/Version**: C++20 (mg_repo_check, portable standard library, `mg::Json`), CMake 3.28+ scripts.
**Primary Dependencies**: repo_check helpers (`readJson`, `listFiles`, `TempTree`, `runCaptured`, `Cases`), MG-1004
disposition table, `ctest --show-only=json-v1`.
**Storage**: tests/governance/retirement.json (new, data only).
**Testing**: `governance.r8_retirement` (live list, real root), `governance.r8_retirement_selftest` (planted roots),
`governance.r8_retirement_tl009` (planted snapshot/listing for the TL-009 helper); the existing
`governance.r6_test_lists_per_area` keeps passing.
**Target Platform**: Windows x64 primary; Linux/macOS through the same portable code.
**Project Type**: tooling (repo_check subcommand + CMake helper).
**Performance Goals**: one pass over the tracked file list; no timing target.
**Constraints**: read-only, no process start inside mg_repo_check, no network, the stale-reference scan never reads
`docs/`, `specs/` or `out/`; no change to presets, gate regexes, real labels or real registrations (FR-007).
**Scale/Scope**: ~330 governance tests in the live list; real table empty.

## Constitution Check

- Principle I (platforms): portable C++20 and CMake. PASS.
- Qt-free core: tooling only. PASS.
- Tooling in C++/CMake, no new Python. PASS.
- Offline default: no network. PASS.
- Provenance and records (Principle VII): no gated spec, frozen/registration/deviation record or pinned doc edited; no
  real check retired. PASS.
- Test-first (Principle V): every defect code has a planted case; the AC01 negative (UNGUARDED) is planted. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1087-mg-1087-retire-obsolete-checks-relabel/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/cli.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tools/repo_check/checks/retirement.cpp      # mg_repo_check retirement (+ --self-test)
tools/repo_check/CMakeLists.txt             # only if checks are listed explicitly (they are globbed or listed)
tests/governance/retirement.json            # the record (real: empty lists)
tests/governance/r8/retirement_list.cmake   # live json-v1 list -> mg_repo_check retirement (governance.r8_retirement)
tests/r6/process/retired_names.cmake        # mg_retired_names(table out): recorded retired + relabel-from names
tests/r6/process/test_lists_per_area.cmake  # TL-009 drops the recorded names (include of the helper)
tests/governance/r8/retirement_tl009.cmake  # planted proof of the helper and the TL-009 rule
tests/repo_check/batches/r8-g19.cmake       # registrations of the three tests
tests/governance/dispositions.json          # keep rows for the three new governance tests
```

**Structure Decision**: one new repo_check check beside MG-1004's dispositions, one CMake helper next to the TL-009
script; the group's own batch file avoids editing shared registration lists.

## Complexity Tracking

None.
