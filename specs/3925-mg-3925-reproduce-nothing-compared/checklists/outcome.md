# Outcome Requirements Checklist: reproduce nothing compared (MG-3925)

**Purpose**: Requirement quality for the reproduce outcome, exit code, reason and unchanged records
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met (the note names the section); it does not
mean implementation is complete.

## Requirement Completeness

- [x] CHK001 Is the condition for nothing_compared stated in countable terms (compared entries and differences)? [Completeness, Spec §FR-001] Met: FR-001 (0 compared entries and no difference). (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK002 Is the content of the reason (compared count and skipped count) specified? [Completeness, Spec §FR-002] Met: FR-002 and data-model.md (0 compared, N skipped). (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK003 Is the exit code required for both the plain and the tracked run? [Completeness, Spec §FR-004] Met: FR-004 (with or without --track) and Story 1 scenario 2. (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)

## Requirement Clarity

- [x] CHK004 Is "compared entry" defined so that the count is unambiguous? [Clarity, Spec §Assumptions] Met: Assumptions (an entry with a result on at least one side, as compared.entries counts). (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK005 Is the exit code value for nothing_compared named, not only "not 0"? [Clarity, Spec §Clarifications] Met: Clarifications Q1 (the validation exit used by differs) and contract table (5). (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)

## Requirement Consistency

- [x] CHK006 Do FR-001 and FR-005 leave no overlap between nothing_compared, reproduced and differs? [Consistency, Spec §FR-001, §FR-005] Met: FR-001 needs no difference and 0 entries; FR-005 covers >=1 entry or differences; the contract table rows are disjoint. (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK007 Is the outcome table in the contract consistent with the functional requirements? [Consistency, contracts/reproduce-outcome.md] Met: contracts/reproduce-outcome.md rows match FR-001, FR-004 and FR-005. (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)

## Scenario and Edge Coverage

- [x] CHK008 Is the case "0 compared entries but differences found" addressed? [Edge Case, Spec §Edge Cases] Met: Edge Cases first bullet (stays differs) and contract row 2. (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK009 Is the one-entry reproduced case kept as an acceptance scenario? [Coverage, Spec §User Story 1 scenario 3] Met: User Story 1 scenario 3 and SC-002. (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)

## Records and Readers

- [x] CHK010 Is it stated that no recorded report or committed file changes, and that other outcomes keep their bytes? [Spec §FR-006, §Clarifications] Met: FR-006, Clarifications Q2 and data-model.md last line. (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [ ] CHK011 Are readers of the outcome (release assembly, track labels) named with the expected effect? [Dependency, Spec §Assumptions] Met: Assumptions second bullet (release assembly and track labels accept only reproduced; no change). (wrong, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: The assumption says every reader of the outcome accepts only `reproduced` and "no reader needs a change". `release check` does not: tools/evidence/release.cpp:970 reports a defect for `differs`, `wrong_build`, or anythin) -> Assumption repaired as the lead wrote (2026-12-23): `release check` reports a differing comparison as a defect only for a release of record, as built; open for a second look (corrected by the lead (2026-12-23): release check called a release that is not of record verified although nothing was compared; Assumption and FR-004 now say it reports nothing_compared as a defect for every release with the reason (a7d59 changes the code with a test); open for a second look)
- [x] CHK012 Is the record schema change (new outcome value, new field) named in the plan? [Traceability, plan.md §Files] Met: plan.md Files row for record-schemas.json. (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)

## Notes

- `/speckit-implement` reads checklist state but does not change the markers.
