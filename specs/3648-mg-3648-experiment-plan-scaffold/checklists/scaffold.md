# Scaffold Requirements Quality Checklist: Experiment plan scaffold

**Purpose**: Unit tests for the requirements of MG-3648 (reproduction exactness, refusals, kit and mix validation,
`$fields` documentation, verification reporting, docs)
**Created**: 2026-12-17
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied, not that code is done.
Review (lead agent, 2026-12-17, autonomous run): each item checked against spec.md, plan.md, data-model.md and
contracts/scaffold-cli.md; items that failed were fixed in the spec (FR-001 `--max-wait` and `--out`, FR-010 refusal
output, FR-013 canonical plan bytes) before ticking.

## Requirement Completeness

- [x] CHK001 Are all command options, their defaults and which are required specified? [Completeness, Spec §FR-001]
- [x] CHK002 Is the source of section numbers and lane codes defined (which sections, which lanes)? [Completeness, Spec §FR-002, Clarifications]
- [x] CHK003 Is every reference field the plan pins listed, including how paths are expressed? [Completeness, Spec §FR-004]
- [x] CHK004 Is the behaviour defined when the parent's MIDI is missing? [Completeness, Spec §FR-005]
- [x] CHK005 Is the full set of fields that `$fields` must describe enumerated? [Completeness, Spec §US2 scenario 2, §FR-007]
- [x] CHK006 Are the README contents required (command, options, schema, kit/mix) listed? [Completeness, Spec §FR-012]

## Requirement Clarity

- [x] CHK007 Is "reproduces exactly" defined by a measurable comparison (sha256 of the candidate chart vs the step)? [Clarity, Spec §FR-009, §SC-001]
- [x] CHK008 Are the allowed kit and mix forms stated precisely (64-hex lowercase sha256 or `symbolic`)? [Clarity, Spec §FR-006]
- [x] CHK009 Is it clear whether `start` values are section-relative or absolute? [Clarity, Clarifications, Spec §FR-002]
- [x] CHK010 Is the order of edit items in the bundle defined? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK011 Do the exit codes in FR-010 agree with the contract and the user-story scenarios (0, 2, 3)? [Consistency, Spec §FR-010, contracts/scaffold-cli.md]
- [x] CHK012 Is the scope of the kit/mix refusal consistent between FR-006, the Assumptions and Clarification 1 (scaffold only, not the runner)? [Consistency]
- [x] CHK013 Are the plan budget and question defaults the same in the spec and the data model? [Consistency, Spec §FR-009, data-model.md]

## Scenario and Edge Case Coverage

- [x] CHK014 Are refusals defined for added/removed notes, equal charts, different section counts and more than 4096 changes? [Coverage, Spec §FR-008]
- [x] CHK015 Is the outcome defined when verification stops (QUIET, pressure) rather than finishing? [Edge Case, Spec §Edge Cases, §FR-009]
- [x] CHK016 Is the case of byte differences outside note values (tempo, comments) addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK017 Is a lane and section empty on one side only addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK018 Is the behaviour defined when `--out` already exists? [Edge Case, Spec §FR-001]

## Non-Functional, Safety and Determinism

- [x] CHK019 Is it required that parent, step and their MIDI files are never modified and that no other workspace is written? [Safety, Spec §FR-011]
- [x] CHK020 Is the plan's byte-level determinism specified? [Determinism, Spec §FR-013]
- [x] CHK021 Is the refusal output format (where, what it names) specified? [Clarity, Spec §FR-010]

## Dependencies and Assumptions

- [x] CHK022 Are the dependencies on the runner (index reading, 4096 cap, QUIET and pressure wait, kept rows) stated? [Dependency, Spec §Assumptions, plan.md]
- [x] CHK023 Is the decision to leave `track` out of the plan recorded with its reason? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads this checklist's state; it does not change the markers.
