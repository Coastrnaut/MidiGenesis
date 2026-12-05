# Build Requirements Quality Checklist: Checks batch governance core (MG-848, R6-272)

**Purpose**: Unit tests for the requirements of the governance core checks batch (merge gate)
**Created**: 2026-12-05
**Audience**: autonomous feature agent and the lead at merge; depth: merge gate; scope: this feature (out of scope per preamble P2)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean implementation work
is complete.

## Completeness

- [ ] CHK001 Does every one of the seven ported scripts have a named subcommand and its CTest names listed? [Completeness, Spec §Context]
- [ ] CHK002 Does every behaviour of each guard (current-tree pass and planted defects) have a Given/When/Then scenario? [Completeness, Spec §US1, §US2]
- [ ] CHK003 Are negative scenarios specified for each of the fifteen tests that guards a defect class (Qt include, architecture, forward declaration, database access, claims, privacy, threat register)? [Coverage, Spec §US2]
- [ ] CHK004 Are the requirements for scripts outside the batch that depend on a deleted script specified? [Completeness, Spec §US3-4, §FR-007]
- [ ] CHK005 Is the parity procedure (current tree plus every planted fixture, recorded before deletion) stated as a requirement? [Completeness, Spec §FR-006]
- [ ] CHK006 Is the deletion of the harnesses (not only the scripts) required, and in which commit? [Completeness, Spec §FR-007]

## Clarity

- [ ] CHK007 Are success criteria measurable (counts of tests, percentage of parity cases, byte differences, name differences)? [Clarity, Spec §SC-001..004]
- [ ] CHK008 Is "same verdict" defined (exit code, defect count, defect digest)? [Clarity, Spec §US3-1, data-model]
- [ ] CHK009 Is "planted case" defined so the self-test and the parity run use the same fixture? [Clarity, Spec §Key Entities]
- [ ] CHK010 Are the pass lines of each test stated precisely enough to keep the old pass expressions? [Clarity, Spec §US1, contracts/cli.md]

## Consistency

- [ ] CHK011 Do the requirements agree with the Clarifications (offline, zero outbound connections, 0 USD)? [Consistency, Spec §Clarifications, §FR-009]
- [ ] CHK012 Do the plan Assumptions (threat model header kept, private copies, docs/lab left to research) agree with the spec Assumptions? [Consistency, plan §Assumptions]
- [ ] CHK013 Is the count of tests consistent between SC-001, the Context table and FR-004 (12 named plus 3 further, 15 in total)? [Consistency, Spec §SC-001, §FR-004]

## Error and exit-code semantics

- [ ] CHK014 Are the exit codes (0 pass, 1 defects, 2 unreadable input or layout error) specified per subcommand without new codes? [Clarity, Spec §FR-002, contracts/cli.md]
- [ ] CHK015 Are unreadable input and layout drift edge cases specified with their exit code? [Edge Case, Spec §Edge Cases]

## Traceability

- [ ] CHK016 Does every acceptance scenario map to a named test and an evidence file? [Traceability, Spec §Traceability]
- [ ] CHK017 Are the evidence files named (parity.md, parity record, ctest-names lists and diff, red-planted.log)? [Traceability, Spec §US3, plan §Design 6-7]

## Constraints

- [ ] CHK018 Is the Qt-free core guard strength requirement explicit (same names, planted violation still fails, configure-time link check unchanged)? [Constraint, Spec §FR-008]
- [ ] CHK019 Are portability constraints stated (standard C++20, CMake and CTest; no Windows-only calls, cmd or powershell)? [Constraint, Spec §FR-009]
- [ ] CHK020 Are privacy constraints on evidence stated (no home paths, credentials or e-mail addresses)? [Constraint, Spec §FR-009]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
