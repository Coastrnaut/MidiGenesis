# Dead-Section Rules Checklist: dead-section findings

**Purpose**: review the requirement wording for what makes a bar dead, the lead-gap exclusion, the examined range, the
finding form and the read-only promise before implementation
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement wording to meet the item; it does not mean the code is done.

## Requirement Clarity

- [x] CHK001 Is "sounds" defined by note start, duration, velocity and the muted flag? [Clarity, Spec §FR-002]
- [x] CHK002 Is the unit (whole bars, following the metre map) stated? [Clarity, Spec §Assumptions]
- [x] CHK003 Is the examined range stated exactly, including a note that ends on a bar line? [Clarity, Spec §FR-004]
- [x] CHK004 Are the finding's code, severity, status and location fields named? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK005 Do FR-005 and acceptance scenario 1 say the same thing about a lead gap? [Consistency, Spec §FR-005, §US1]
- [x] CHK006 Does the drums clarification agree with FR-002 ("any part")? [Consistency, Spec §Clarifications]
- [x] CHK007 Do the leading-silence edge case and FR-004 agree (from bar 1)? [Consistency, Spec §Edge Cases, §FR-004]
- [x] CHK008 Does the result form (FR-008) match the contract and data model? [Consistency, contracts/song-dead-sections.md]

## Scenario and Edge Case Coverage

- [x] CHK009 Are held notes across a bar line covered? [Edge Case, Spec §Edge Cases, §SC-003]
- [x] CHK010 Are muted parts and velocity-0 notes covered? [Edge Case, Spec §Edge Cases]
- [x] CHK011 Is the empty song covered? [Edge Case, Spec §Edge Cases]
- [x] CHK012 Is the no-finding outcome covered? [Coverage, Spec §US1 scenario 3]
- [x] CHK013 Is the refusal of unknown parameters given a code and exit value? [Exception Flow, Spec §FR-007]

## Acceptance Criteria Quality

- [x] CHK014 Are SC-001..003 countable on a planted song? [Measurability, Spec §SC]
- [x] CHK015 Does the acceptance test name match the ledger (`backlog.cap_0234.ac02_lead_gap_not_dead_section`)? [Traceability, Spec §Input]

## Non-Functional

- [x] CHK016 Is the read-only, offline, deterministic promise stated? [Completeness, Spec §FR-006]
- [x] CHK017 Is the no-quality-claim limit stated (advisory, the musician decides)? [Assumption, Spec §Assumptions]

## Notes

- Review 2026-12-18: CHK003 failed (a note ending on a bar line would have added an empty bar to the examined range and
  reported it dead); FR-004 and the data model now use the last sounding tick.
