# Migration Checklist: Retire the ledger-family Python scripts, part B

**Purpose**: Unit tests for the requirements of the MG-873 retirement (callers, test names, parity, fixtures, guard)
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the
implementation is done. `/speckit-implement` reads checklist state but does not modify markers.

## Requirement Completeness

- [x] CHK001 - Are all four part B scripts named explicitly, with their mg_ledger successor commands? [Completeness, Spec §Context]
- [x] CHK002 - Is every kind of caller that must move (CTest registrations, CMake files, drivers, printed hints, docs) enumerated? [Completeness, Spec §FR-002, FR-009, FR-011]
- [x] CHK003 - Are the texts that deliberately keep a script name (historical records, committed renders, premerge message prefixes) listed with a reason? [Completeness, Spec §Clarifications]
- [x] CHK004 - Is the guard's final state (no temporary entries, four names in the deleted-script rule) specified? [Completeness, Spec §FR-010]
- [x] CHK005 - Is the handling of CLAUDE.md wording (lead-owned) specified? [Completeness, Spec §FR-011]

## Requirement Clarity

- [x] CHK006 - Is "fixture" defined with its exact content per driver (exit, stdout, stderr, files)? [Clarity, Spec §Context]
- [x] CHK007 - Is "normalized output" defined with every masked element (paths, line endings, seconds, commit ids, start time)? [Clarity, Spec §Context]
- [x] CHK008 - Is "base commit" pinned to a concrete revision for the test-name comparison? [Clarity, Spec §Context, FR-003]
- [x] CHK009 - Is "parity record" defined with its location, row content and the location of its logs? [Clarity, Spec §Context, FR-004]
- [x] CHK010 - Is it clear which files under a bind scratch root are hashed and which are compared by name only? [Clarity, Spec §Context]

## Requirement Consistency

- [x] CHK011 - Is the "port to C++/CMake" wording of the plan scope reconciled with the existing ports (divergence stated)? [Consistency, Spec §Context]
- [x] CHK012 - Do FR-006 (no fixture for repository-state cases) and FR-005 (fixtures for planted cases) partition the cases without overlap? [Consistency, Spec §FR-005, FR-006]
- [x] CHK013 - Is the bind driver's remaining use of Python consistent with the no-Python-tooling rule (vendored Spec Kit only)? [Consistency, Spec §FR-007, Clarifications]
- [x] CHK014 - Are the hint changes of FR-009 consistent with the "historical text unchanged" rule of FR-002? [Consistency, Spec §FR-002, FR-009]

## Acceptance Criteria Quality

- [x] CHK015 - Is the test-name preservation measurable (list diff, 0 removed) and is its evidence location named? [Measurability, Spec §SC-002, FR-003]
- [x] CHK016 - Is the strength of the converted drivers measurable (one-byte fixture perturbation fails)? [Measurability, Spec §SC-005]
- [x] CHK017 - Are the acceptance test names of the ledger entry all present in the success criteria? [Traceability, Spec §SC-004]
- [x] CHK018 - Does each user story have Given/When/Then scenarios? [Acceptance Criteria, Spec §User Scenarios]

## Scenario and Edge Case Coverage

- [x] CHK019 - Is behaviour without a Python interpreter specified for every converted driver? [Edge Case, Spec §Edge Cases]
- [x] CHK020 - Is the non-determinism of planted git commit ids addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK021 - Is the regeneration of the baseline page after its header change required (otherwise its staleness check fails)? [Edge Case, Spec §Edge Cases, FR-009]
- [x] CHK022 - Is the update path for fixtures (record mode as the only writer) specified? [Coverage, Spec §User Story 2]

## Non-Functional and Constraints

- [x] CHK023 - Is the portable rule (standard C++20, CMake, CTest; no Win32/cmd/powershell; Qt-free; offline) stated for new and changed code? [Non-Functional, Spec §FR-012]
- [x] CHK024 - Is the local-evidence rule (logs gitignored, hashes in the tracked record) stated? [Non-Functional, Spec §Context]

## Dependencies and Assumptions

- [x] CHK025 - Are the assumptions that the ports are complete and the drivers green on the base commit stated? [Assumption, Spec §Assumptions]
- [x] CHK026 - Is the dependency on the lead-appended ledger record (bind only) stated? [Dependency, Spec §Assumptions]

## Notes

- Items are evaluated after generation by the feature agent (CLAUDE.md lesson 2026-12-03); unmet items get spec or
  plan fixes before `/speckit-analyze`.
