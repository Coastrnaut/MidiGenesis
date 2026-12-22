# Requirements Quality Checklist: MG-2719 form-aware regeneration

**Purpose**: Unit tests for the requirements of MG-2719 (reviewer: the group agent, before analyze)
**Created**: 2026-12-22
**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean code is done.

## Requirement Completeness

- [x] CHK001 Is the "named section boundary" defined exactly (span end equals a section end, another section starts there)? [Completeness, Spec §FR-003, research R3]
- [x] CHK002 Is the section lookup rule stated for overlaps and gaps? [Completeness, Spec §Clarifications]
- [x] CHK003 Are all four report reasons enumerated with their wording? [Completeness, Spec §FR-004]
- [x] CHK004 Is the content of the cue named (index, count, tension, no cadences)? [Completeness, Spec §FR-002]

## Requirement Clarity

- [x] CHK005 Is "flag off is byte-identical" stated for outputs, report fields and log? [Clarity, Spec §FR-001, §FR-004]
- [x] CHK006 Is the section name source (label, else type) defined? [Clarity, Spec §FR-004]
- [x] CHK007 Is "the last bar of the span" tied to the MG-766 step's own bar rule (bar holding end - 1)? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK008 Do the pitched-role rules agree with MG-766 given no cadence cue (pickup always applies)? [Consistency, Spec §Clarifications]
- [x] CHK009 Do the lock rules agree between Edge Cases, FR-007 and the plan's constitution check? [Consistency]

## Acceptance Criteria Quality

- [x] CHK010 Does each story name its test id (backlog.r8_446.ac01..ac03)? [Measurability, Spec §US1-3]
- [x] CHK011 Is a planted fault named for each test? [Measurability, Spec §SC-003]
- [x] CHK012 Is "goldens unchanged" measurable (0 changed)? [Measurability, Spec §SC-002]

## Scenario and Edge Coverage

- [x] CHK013 Are no-sections, multi-section spans, last-section ends and neutral tension covered? [Coverage, Spec §Edge Cases]
- [x] CHK014 Is held-out guard coverage of the new sources and the calling path stated? [Coverage, Spec §FR-005, plan]

## Dependencies and Assumptions

- [x] CHK015 Is it stated that CLI/MCP/studio exposure is out of scope? [Assumption, Spec §Assumptions]
- [x] CHK016 Is the no-metric-registry and no-CHART constraint stated? [Dependency, plan §Technical Context]
