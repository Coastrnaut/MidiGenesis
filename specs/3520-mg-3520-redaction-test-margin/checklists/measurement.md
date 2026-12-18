# Measurement Checklist: Long redaction test has enough time on shared CI machines

**Purpose**: Unit tests for the requirements of MG-3520 (sample size, method, margin rule, inputs unchanged)
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Does the record name each CI system with its number of runs read and its longest time? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the run that gave each longest time identified so it can be looked up? [Completeness, Spec §Measurement record]
- [x] CHK003 - Are all individual times listed, not only the maximum? [Completeness, Spec §Measurement record]

## Requirement Clarity

- [x] CHK004 - Is "the test's time" defined (which number from which log line)? [Clarity, Spec §Clarifications]
- [x] CHK005 - Is the method stated precisely enough to repeat (commands, run filter, date range)? [Clarity, Spec §Measurement record]
- [x] CHK006 - Is the margin rule stated as a ratio with its threshold (at least 2)? [Clarity, Spec §FR-002]

## Requirement Consistency

- [x] CHK007 - Do the limit in the record and the registered limit name the same value? [Consistency, Spec §FR-002]
- [x] CHK008 - Do the input sizes in User Story 2 and SC-003 agree in count and value? [Consistency, Spec §US2, §SC-003]

## Acceptance Criteria Quality

- [x] CHK009 - Is the at-least-five-runs requirement met for every system, including the one with fewest runs? [Measurability, Spec §SC-001]

## Edge Case Coverage

- [x] CHK010 - Is the handling of runs that never reached the test defined? [Edge Case, Spec §Edge Cases]
- [x] CHK011 - Is it said what happens if a later time exceeds half the limit? [Edge Case, Spec §Edge Cases]

## Dependencies & Assumptions

- [x] CHK012 - Is the reason the RP-453 figure no longer applies recorded (MG-1031 scanner)? [Assumption, Spec §Assumptions]
