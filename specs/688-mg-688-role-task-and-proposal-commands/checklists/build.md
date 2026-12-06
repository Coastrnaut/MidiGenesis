# Build Requirements Quality Checklist: Role task and proposal commands

**Purpose**: Merge-gate review of the requirements quality of MG-688 (domain: build)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Are all seven commands (role list, show, run; proposals list, show, accept, reject) named with their parameters and results? [Completeness, Spec §FR-001, contracts/studio-roles.md]
- [x] CHK002 Is the exit code of every refusal (unknown role, provider missing, provider failure, stale base, lock, not staged, missing base, unknown proposal) specified from the R6-061 table? [Completeness, Spec §User Stories 1-3, Edge Cases]
- [x] CHK003 Is the durable form of a proposal record (fields, states, where stored) defined? [Completeness, Spec §FR-008, data-model.md]
- [x] CHK004 Is the format of a `--events` line defined field by field? [Completeness, Spec §FR-007, data-model.md]
- [x] CHK005 Are the evidence files of the feature named? [Completeness, plan §Evidence]
- [x] CHK006 Are the three named tests mapped to user stories? [Traceability, Spec §User Stories]

## Requirement Clarity

- [x] CHK007 Is "the only commit path" unambiguous (which command commits, which never do)? [Clarity, Spec §FR-004, §FR-005]
- [x] CHK008 Is "stale base" defined against a named branch head? [Clarity, Spec §US3 AC3, plan §Design 4]
- [x] CHK009 Is it stated how a lock refusal names the lock? [Clarity, Spec §US3 AC4]
- [x] CHK010 Is the tool-call limit of a role run quantified (default and bounds)? [Clarity, plan §Design 2]
- [x] CHK011 Is "proposal id" defined (what identifies a proposal)? [Clarity, data-model.md]

## Requirement Consistency

- [x] CHK012 Do the spec's Clarifications and FR-003 agree on providers (mock and replay only, no silent fallback)? [Consistency, Spec §Clarifications, §FR-003]
- [x] CHK013 Are the exit codes in the contract table consistent with the user-story scenarios? [Consistency, contracts/studio-roles.md]
- [x] CHK014 Is the file placement (src/mcp/studio for role commands) consistent with the tool-service layer rule and recorded as a deviation from the prompt? [Consistency, plan §Assumptions]

## Acceptance Criteria Quality

- [x] CHK015 Are SC-001..SC-005 measurable (counts, percentages, named tests)? [Measurability, Spec §SC]
- [x] CHK016 Is "a role output commits without accept" detectable by a stated observable (main head unchanged)? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK017 Are exception flows covered: provider failure, loop limit, out-of-subset tool call? [Coverage, Spec §US2 AC4-5, Edge Cases]
- [x] CHK018 Are repeat decisions (accept or reject twice) covered? [Edge Case, Spec §US3 AC5, Edge Cases]
- [x] CHK019 Is dry-run behaviour of accept specified? [Edge Case, Spec §Edge Cases]
- [x] CHK020 Is in-memory (`--input`) behaviour of proposals specified? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK021 Are privacy, no-resend and no-silent-switch rules stated? [Security, Spec §Clarifications, §SC-004, plan §Constitution Check]
- [x] CHK022 Is the Qt-free / offline constraint of the handlers stated? [Constraint, plan §Technical Context]

## Dependencies and Assumptions

- [x] CHK023 Are the reused components (role profiles, tool sets, provider selection, promotion) named with their features? [Dependency, plan §Summary]
- [x] CHK024 Is the bulk-accept exclusion recorded as an assumption? [Assumption, Spec §Assumptions]
- [x] CHK025 Is the in-memory tool loop (instead of durable composer loops) recorded as a reversible decision with its reason? [Assumption, plan §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
