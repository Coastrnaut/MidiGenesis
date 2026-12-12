# Security and Permissions Requirements Checklist: Lock override records the real actor

**Purpose**: Unit tests for the requirements text on who may unlock and how the unlock is recorded
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text adequate; it does not mean implemented.

## Requirement Completeness

- [ ] CHK001 Are all callers that may change locks named, with which of them may clear a lock and under what flag? [Completeness, Spec §FR-007, §FR-008]
- [ ] CHK002 Are all three caller drivers and their stored author labels listed exhaustively? [Completeness, Spec §FR-003]
- [ ] CHK003 Is the source of the caller classification restricted (never a request payload)? [Completeness, Spec §FR-001]
- [ ] CHK004 Is it stated what is stored about the detection (label only, never environment values)? [Gap]

## Requirement Clarity

- [ ] CHK005 Is "agent session" defined by concrete, checkable markers and values? [Clarity, Spec §FR-002]
- [ ] CHK006 Is "interactive person" defined by a concrete test (standard input terminal)? [Clarity, Spec §FR-002]
- [ ] CHK007 Is "a lock clear plus an edit of the locked unit" defined precisely enough to test? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK008 Do the author-type rule (person for all override labels) and the badge rule (system / unknown provider) agree without contradiction? [Consistency, Spec §FR-005, §FR-006]
- [ ] CHK009 Is the combined-commit rule consistent with the existing "unlock and edit are two versions" rule for lock_change? [Consistency, Spec §FR-007]

## Acceptance Criteria Quality

- [ ] CHK010 Does each acceptance criterion name its planted failure and how the check would detect it? [Measurability, Spec §SC-001, §SC-002]
- [ ] CHK011 Is "nothing written" measurable (head and version count unchanged)? [Measurability, Spec §SC-002]

## Scenario and Edge Coverage

- [ ] CHK012 Are precedence rules defined when an agent marker and a terminal are both present? [Edge Case, Spec §Edge Cases]
- [ ] CHK013 Are pre-existing records with the old label covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 Is the default for a library caller that states no driver defined and safe? [Edge Case, Spec §FR-004]

## Dependencies and Assumptions

- [ ] CHK015 Is the best-effort nature of detection (a program can fake a terminal or hide a marker) stated as an accepted limitation? [Assumption, Spec §Assumptions]
- [ ] CHK016 Is it stated that the MCP host path is unchanged and cannot clear locks? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
