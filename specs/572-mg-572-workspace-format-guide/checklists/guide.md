# Guide Requirements Quality Checklist: MG-572 Workspace format guide

**Purpose**: Reviewer audit of the MG-572 requirements (examples, restore procedure, invariants, privacy, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the work is
done. Generated unchecked; `/speckit-implement` reads but never changes these markers.

## Requirement Completeness

- [x] CHK001 Are all workspace folder entries (database, lock file, backups, migration safety copies) required to be named as the product names them? [Completeness, Spec §FR-001]
- [x] CHK002 Is every schema migration required to appear with its number and created tables, including additive ones that only add columns or indexes? [Completeness, Spec §FR-002]
- [x] CHK003 Are the restore sources (backup folder, portable archive, migration safety copy) all covered by the restore procedure requirement? [Coverage, Spec §FR-007]
- [x] CHK004 Is the state of the damaged folder after a restore specified? [Completeness, Spec §US1]

## Requirement Clarity

- [x] CHK005 Is "verified example" defined precisely (runner, scratch folder, exit code, in-order output matching)? [Clarity, Spec §FR-008, Clarifications]
- [x] CHK006 Is it clear which steps are verified by the command line and which by cited tests? [Clarity, Spec §FR-008]
- [x] CHK007 Is "never stored" enumerated (credentials, keys, account e-mail, personal paths)? [Clarity, Spec §FR-010]

## Requirement Consistency

- [x] CHK008 Are the lock and stale-revision statements consistent with the existing workspace command-line guide (exit 7, reads take no lock)? [Consistency, Spec §FR-003, §FR-011]
- [x] CHK009 Do the transcript exclusion statements agree with the portable transcript option (excluded by default)? [Consistency, Spec §FR-010]

## Acceptance Criteria Quality

- [x] CHK010 Are SC-001..SC-004 objectively measurable by the guide check and the documentation check? [Measurability, Spec §SC-001..SC-004]
- [x] CHK011 Is the 8-step limit of the restore procedure justified and testable? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK012 Are exception flows specified for tampered manifests, truncated files, path-escaping archive entries and existing restore targets? [Edge Case, Spec §Edge Cases]
- [x] CHK013 Is the newer-schema case specified as a refusal rather than a read-only guess? [Edge Case, Spec §FR-006]
- [x] CHK014 Are concurrent studio and command-line access cases addressed (lock holder named, nothing written)? [Coverage, Spec §Edge Cases]
- [x] CHK015 Is the disk-full or read-only save failure path documented with the pause of billable work? [Coverage, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK016 Is the no-network property of the checker and the documented commands stated? [Gap, Plan §Constraints]
- [x] CHK017 Are keyboard paths required for every menu entry the guide names? [Coverage, Spec §FR-009]
- [x] CHK018 Are honesty limits required (no power-cut, second-machine or third-party ZIP tool claims)? [Spec §FR-012]

## Dependencies and Assumptions

- [x] CHK019 Is the divergence from the formal predecessor MG-571 recorded with its rationale? [Dependency, Spec §Sequencing divergence]
- [x] CHK020 Is the assumption that a Release build provides the workspace command line documented with the fallback when it is absent? [Assumption, Spec §Assumptions]
- [x] CHK021 Is regression coverage preserved (docs.check keeps its existing examples and summary line)? [Gap, Plan §Summary]

## Notes

- 21 items, all unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; automated evidence only; owner-pending human checks labelled; divergences recorded in each feature's evidence
