# Requirements Quality Checklist: MG-2313 audio evaluation residual

**Purpose**: Unit tests for the requirements of MG-2313 (reviewer: the group agent, before analyze)
**Created**: 2026-12-22
**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean code is done.

## Requirement Completeness

- [x] CHK001 Are all four statuses defined with their exact tests and precedence? [Completeness, Spec §FR-002]
- [x] CHK002 Is the silent threshold quantified (-60 dBFS peak, or no notes)? [Clarity, Spec §FR-002, research R1]
- [x] CHK003 Are all refusal codes of the A/B match named with their causes? [Completeness, Spec §FR-005]
- [x] CHK004 Is what the A/B result reports per side listed (label, gain, RMS before and after)? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK005 Is the report line and summary wording given exactly? [Clarity, Spec §FR-003, contract]
- [x] CHK006 Is the no-claim wording given verbatim? [Clarity, Spec §FR-006]
- [x] CHK007 Is the loudness measure named (whole-buffer RMS) and which side moves? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK008 Do the muted/silent rules agree between Edge Cases and FR-002? [Consistency]
- [x] CHK009 Does the limiter scenario agree with the clipped definition (clipped samples > 0)? [Consistency, Spec §US1-2]

## Acceptance Criteria Quality

- [x] CHK010 Is the matching tolerance quantified (0.1 dB)? [Measurability, Spec §US2]
- [x] CHK011 Is a planted fault named for each test? [Measurability, Spec §SC-003]
- [x] CHK012 Is byte-identity of render and describe stated as a requirement and a scenario? [Measurability, Spec §FR-007, §US1-3]

## Scenario and Edge Coverage

- [x] CHK013 Are out-of-bound notes, equal loudness and solo flags addressed? [Coverage, Spec §Edge Cases]
- [x] CHK014 Are format mismatches (rate and channels) covered? [Coverage, Spec §FR-005]

## Dependencies and Assumptions

- [x] CHK015 Is the CLI/studio/A/B player surfacing named as a later split? [Assumption, Spec §Assumptions]
- [x] CHK016 Is synthetic-fixtures-only and no listening claim stated? [Assumption, Spec §Assumptions]
