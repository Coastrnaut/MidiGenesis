# Build Requirements Checklist: Validity studio commands (MG-722)

**Purpose**: Requirements-quality review of the CLI contract, exit codes, determinism, offline behaviour and catalog/audit regeneration before tasks
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text adequate, not that it is implemented.

## Requirement Completeness

- [x] CHK001 - Are all three subcommands named with their command-table names and their song requirement (song needed or not)? [Completeness, Spec §FR-001, Edge Cases]
- [x] CHK002 - Are every option, its accepted values and its default specified for each subcommand? [Completeness, Spec §FR-003, Contract]
- [x] CHK003 - Are the per-pair fields of a metamorphic row listed (counts, first violation, bound, counterexample)? [Completeness, Spec §FR-002]
- [x] CHK004 - Are the levels and matrix table shapes (columns, pieces, song) defined, including how unknown values are written? [Completeness, Spec §FR-006, §FR-007]
- [x] CHK005 - Are the manifest fields enumerated, including which build fields are null and why? [Completeness, Spec §FR-009]
- [x] CHK006 - Are catalog, command-catalog page, studio action audit and count-marker regeneration required? [Completeness, Spec §FR-001, SC-005]

## Requirement Clarity

- [x] CHK007 - Is the outcome rule (violations > incomplete > pass) defined without ambiguity for each subcommand? [Clarity, Spec §FR-008, Edge Cases]
- [x] CHK008 - Is "consistent label" for levels defined with checkable conditions? [Clarity, Spec §FR-006]
- [x] CHK009 - Is the counterexample file naming defined, including relation keys with a colon? [Clarity, Spec §FR-005]
- [x] CHK010 - Is the batch row order defined independently of the order the user typed? [Clarity, Clarifications]
- [x] CHK011 - Is "canary" defined as a harness self-check distinct from registered metrics? [Clarity, Spec §FR-004]

## Requirement Consistency

- [x] CHK012 - Do the exit codes in the spec match the one R6-061 table (no command-specific code)? [Consistency, Spec §FR-008, Contract]
- [x] CHK013 - Is the audio-family handling consistent between the Clarifications (default run) and Edge Cases (requested by name)? [Consistency]
- [x] CHK014 - Is the batch mechanism consistent with the scope's `studio run --script` (MG-697) wording? [Consistency, Assumptions]

## Acceptance Criteria Quality

- [x] CHK015 - Can byte identity be checked objectively (same seed, same binary, two runs)? [Measurability, SC-001]
- [x] CHK016 - Is every success criterion tied to a named test? [Measurability, SC-005]
- [x] CHK017 - Are the evidence logs of the named tests identified? [Traceability, Gap]

## Scenario and Edge Case Coverage

- [x] CHK018 - Are usage errors enumerated (unknown metric/relation/component/construct, out-of-range cases/levels, empty lists, metrics with canary, missing song)? [Coverage, Spec US3, Edge Cases]
- [x] CHK019 - Are output-folder failures (missing folder, existing file, dry run) specified? [Edge Case, Edge Cases]
- [x] CHK020 - Are pairs with no checkable case and known-change/undeclared declarations covered? [Edge Case]

## Non-Functional Requirements

- [x] CHK021 - Are the offline guarantees (no provider, network, process launch) stated with how they are checked? [Security, Spec §FR-011]
- [x] CHK022 - Is privacy of the output (no paths, user names, clock) required? [Privacy, Clarifications, §FR-009]
- [x] CHK023 - Are bounds that keep a call finite (case count, metric set) specified? [Performance, Edge Cases]
- [x] CHK024 - Is the Qt-free core constraint stated for the new core function? [Constitution, Plan]

## Dependencies & Assumptions

- [x] CHK025 - Are dependencies on MG-711, MG-712, MG-717 and MG-662 named with what is reused? [Dependency, Plan]
- [x] CHK026 - Is the assumption that the preset is unknown in-process documented with who records it? [Assumption]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
