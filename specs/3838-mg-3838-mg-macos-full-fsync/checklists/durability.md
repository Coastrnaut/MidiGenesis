# Requirements Quality Checklist: macOS durable flush (MG-3838)

**Purpose**: Unit tests for the requirements: platform scope, fallback, test observability, unchanged behaviour
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the requirement quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Are all flush points of the durable save named (temporary file, flushFileDurably, folder)? [Completeness, Spec §FR-001]
- [ ] CHK002 Is the fallback after a refused full flush specified, including which result decides success? [Completeness, Spec §FR-002]
- [ ] CHK003 Is what is counted, and that counting changes nothing, specified? [Completeness, Spec §FR-003]

## Requirement Clarity

- [ ] CHK004 Is "refused" defined? [Clarity, Clarifications]
- [ ] CHK005 Is the planted fsync-only build defined so that it can run inside the normal test build? [Clarity, Spec §FR-006, Clarifications]
- [ ] CHK006 Is the cut-off write defined by a measurable cause (a file size limit) and outcome (original identical, no partial file)? [Clarity, Spec §FR-007]

## Requirement Consistency

- [ ] CHK007 Do the Linux and Windows requirements agree with the "byte-identical" statement of the ledger? [Consistency, Spec §FR-004, §FR-005]
- [ ] CHK008 Is the durable append's exclusion consistent across clarifications and requirements? [Consistency, Spec §FR-009]

## Acceptance Criteria Quality

- [ ] CHK009 Are the counts in SC-001 and SC-002 objective numbers? [Measurability, Spec §SC-001, §SC-002]
- [ ] CHK010 Is it stated which criteria need a macOS run and cannot be shown on Windows? [Measurability, Spec §Assumptions]

## Scenario and Edge Case Coverage

- [ ] CHK011 Are a refused full flush and a folder that cannot be flushed both covered? [Coverage, Spec §US1, §Edge Cases]
- [ ] CHK012 Is the Windows behaviour of the cut-off test (skipped, said so) specified? [Coverage, Spec §Edge Cases]

## Non-Functional Requirements

- [ ] CHK013 Is it stated that crash and kill behaviour does not change? [Non-functional, Spec §FR-008]

## Notes

- `/speckit-implement` reads this file; it does not change the markers.
