# MIDI Loopback Check Requirements Checklist: MG-2554

**Purpose**: Unit tests for the requirements of the MIDI loopback check: report completeness, verdict clarity,
safety and refusals, matching definitions, edge cases, measurability.
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met. Reviewed by the feature agent on 2026-12-20 under the
autonomous-run rule; items that failed first were fixed in spec.md (noted inline) before ticking.

## Requirement Completeness

- [x] CHK001 Are all report fields (sent, received, lost, reordered, late, p95, duplicates, other, devices) listed? [Completeness, Spec §FR-003, FR-004, contract]
- [x] CHK002 Are the test-note count, its range and the spacing stated? [Completeness, Spec §FR-002]
- [x] CHK003 Is every refusal condition listed, including an active recording? [Completeness, Spec §FR-005] (fixed: recording take added)
- [x] CHK004 Is the dialog entry point and its enabled state specified? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK005 Are "lost", "reordered" and "late" defined precisely (settle time, ordering rule, 20 ms)? [Clarity, Spec §FR-003, Clarifications]
- [x] CHK006 Is the 95th-percentile method (nearest rank, whole ms, none when empty) defined? [Clarity, Spec §FR-003]
- [x] CHK007 Is each verdict defined by exact conditions, and do duplicates/other messages affect it? [Clarity, Spec §FR-004] (fixed: they do not)
- [x] CHK008 Is test-note identity defined so every note is distinguishable? [Clarity, Assumptions]

## Requirement Consistency

- [x] CHK009 Is received + lost = sent consistent with late being a subset of received? [Consistency, Clarifications]
- [x] CHK010 Are the AC #1-#3 scenarios consistent with FR-004/FR-005 wording ("names the input", no "OK")? [Consistency, US1-US3]

## Acceptance Criteria Quality

- [x] CHK011 Are SC-001..003 measurable with mock ports (counts, presence of "OK", messages sent on refusal)? [Measurability, Spec §SC-001..003]

## Scenario and Edge Case Coverage

- [x] CHK012 Are partial failures (drops, reorders, delays) covered with exact counts? [Coverage, US2 scenario 2]
- [x] CHK013 Is device loss during a check specified, including how unreceived notes count and the verdict? [Edge Case, Spec §Edge Cases] (fixed)
- [x] CHK014 Are foreign messages, duplicates, a second start and an out-of-range N covered? [Edge Case, Spec §Edge Cases]

## Non-Functional and Safety

- [x] CHK015 Is it stated that no song, take, recorder or remembered device changes and the output ends with its safe reset? [Safety, Spec §FR-006]
- [x] CHK016 Is the timing basis (one monotonic app clock) and the mock-only evidence scope stated? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads these markers and does not change them.
