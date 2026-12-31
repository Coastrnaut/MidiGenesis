# Negative-coverage Requirements Checklist: MG-2738

**Purpose**: requirements quality of the negative-coverage rule and the AC trace
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the requirement well written; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Is "negative case" defined by a recorded field rather than by name? [Completeness, Spec §FR-001]
- [x] CHK002 Is "failure reason recorded" defined for both exit 1 and exit 2? [Completeness, Spec §FR-002]
- [x] CHK003 Is the single exception named with its evidence (deleted file, commit, successor self-test)? [Completeness, Spec §Edge Cases]
- [x] CHK004 Are all three AC items traced to a place where they are met? [Traceability, Spec §SC-003]

## Requirement Clarity

- [x] CHK005 Is the empty digest given as a literal value? [Clarity, Spec §FR-002]
- [x] CHK006 Is the scope (MG-866 records only) stated, with the reason other records are left out? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK007 Do the counts in the acceptance scenario match the research findings? [Consistency, Spec §US1]
- [x] CHK008 Is the "no record or registration edited" constraint consistent with where the exception lives? [Consistency, Spec §FR-005]; ticked 2026-12-31: met, FR-005, the clarification, plan.md:18 and batch_parity.cpp:57-64 say the same (C:/GIT/MidiGenesis-tmp/closeout/reads-low-6.fixed-705ae3b724.md, sha256 705ae3b724, independent reader, part 1 MG-2738 CHK008, read at 04fea56c46)
  (Tick taken out 2026-12-30: FR-005 said that no registration changes, but one was added for SC-001 in 6227c9f348. FR-005 and the plan now name the two added registrations; a reader looks again.)

## Scenario and Edge Case Coverage

- [x] CHK009 Are the selftest-only check (known-answers) and the exit-2 cases covered? [Coverage, Spec §Edge Cases]
- [x] CHK010 Is a record from another feature defined as not subject? [Coverage, Spec §US1 scenario 4]

## Notes

- All items evaluated 2026-12-12 against spec.md, plan.md and research.md.
