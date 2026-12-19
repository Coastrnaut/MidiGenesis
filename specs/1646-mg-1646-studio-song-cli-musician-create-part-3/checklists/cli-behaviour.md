# Command-line Behaviour Checklist: One rule for a repeated option

**Purpose**: Requirements-quality review of the refusal rule, the documentation of repeatable options and the absence of side effects
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text to meet the item; it says nothing about the code.

## Requirement Completeness

- [x] CHK001 - Are all programs covered by "every CLI command" named, and the excluded tools named? [Completeness, Spec §FR-001, Assumptions]
- [x] CHK002 - Is the exit code of the refusal specified? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the content of the refusal message specified (option, command, reason)? [Completeness, Spec §FR-002]
- [x] CHK004 - Are the repeatable options outside the studio listed by name? [Completeness, Spec §Clarifications]
- [x] CHK005 - Is the source of truth for studio repeatable options defined? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK006 - Is "repeated" defined independently of the values (equal values included)? [Clarity, Spec §FR-003]
- [x] CHK007 - Is it clear that flags and yes/no options follow the same rule as value options? [Clarity, Spec §FR-003]
- [x] CHK008 - Is "documented as repeatable" defined with a concrete place of documentation? [Clarity, Spec §FR-005, §FR-007]
- [x] CHK009 - Is the moment of the check (before anything is read) stated? [Clarity, Spec §FR-001, §Clarifications]

## Requirement Consistency

- [x] CHK010 - Do the `--brief`/`--prompt` requirements match the general rule without exceptions? [Consistency, Spec §FR-004]
- [x] CHK011 - Does the `--help` exception agree with the general rule and the edge cases? [Consistency, Spec §FR-006, Edge Cases]
- [x] CHK012 - Is the unknown-and-repeated edge case consistent with "the check runs first"? [Consistency, Edge Cases]

## Acceptance Criteria Quality

- [x] CHK013 - Are the success criteria countable per program (refused and accepted cases)? [Measurability, Spec §SC-001, §SC-002]
- [x] CHK014 - Is "nothing runs" measurable through an observable artefact (output files absent)? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK015 - Are both the refusal flow and the repeatable (accepted) flow given Given/When/Then scenarios? [Coverage, Spec §US1, §US2]
- [x] CHK016 - Are program-wide studio options (`--json`, `--project`, `--seed`, ...) addressed? [Coverage, Edge Cases]
- [x] CHK017 - Is the `--name=value` spelling addressed? [Edge Case, Edge Cases]

## Non-Functional, Dependencies and Assumptions

- [x] CHK018 - Is it stated that the message never prints a value (values may be secrets)? [Security, Plan §Constitution VII]
- [x] CHK019 - Is the effect on scripts that relied on the last value, and on the frozen binaries, stated? [Assumption, Spec §Assumptions]

## Notes

- CHK012 failed on the first reading (the spec said the unknown option is reported first, which the plan's front-door
  check does not guarantee); the edge case was reworded and the item then ticked.
- CHK018 was met in the plan only; the spec's FR-002 says the message names the option, and the plan states that values
  are never printed.
