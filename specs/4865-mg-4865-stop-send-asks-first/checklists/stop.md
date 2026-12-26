# Stop Checklist: Closing the window during a Claude Code send asks first

**Purpose**: Requirements quality for stopping, closing and what is said about the call
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Ownership**: an outside judge ticks these boxes; `[x]` means that the requirement is written well enough, not that the work is done.

## Requirement Completeness

- [ ] CHK001 Are all ways of closing the window during a send named (Escape, close button, and the Cancel button that is off)? [Completeness, Spec §FR-001]
- [ ] CHK002 Is the preset answer defined for Enter and for Escape? [Completeness, Spec §FR-001]
- [ ] CHK003 Is it specified what is kept of a stopped send (outcome, call number, saved file)? [Completeness, Spec §FR-004, §FR-006]
- [ ] CHK004 Are new visible words listed for the owner? [Completeness, Spec §Assumptions]

## Requirement Clarity

- [ ] CHK005 Is it clear when the window closes after the choice to stop? [Clarity, Spec §FR-002, §Clarifications]
- [ ] CHK006 Is it clear which saved file is named when there are two? [Clarity, Spec §Clarifications]
- [ ] CHK007 Is the order of "had been sent" and "nothing will be resent" defined? [Clarity, Spec §US2.1]

## Requirement Consistency

- [ ] CHK008 Do the Stop button and the question at closing have different, stated rules? [Consistency, Spec §Clarifications]
- [ ] CHK009 Is the feature consistent with "no automatic resend"? [Consistency, Spec §FR-002, §SC-003]
- [ ] CHK010 Is it stated that the consent text doesn't change? [Consistency, Spec §FR-007]

## Scenario and Edge Case Coverage

- [ ] CHK011 Is the case covered in which the send ends while the question is open? [Coverage, Spec §FR-003]
- [ ] CHK012 Is the case covered in which stop comes before Claude Code has started? [Edge Case, Spec §Edge Cases]
- [ ] CHK013 Is the case covered in which nothing had been sent? [Coverage, Spec §US2.3]
- [ ] CHK014 Is the cancelled Claude API request covered? [Coverage, Spec §US2.4]

## Acceptance Criteria and Dependencies

- [ ] CHK015 Can each success criterion be measured? [Measurability, Spec §SC-001 to §SC-004]
- [ ] CHK016 Are the neighbouring features and their borders named? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads these boxes and never changes them.
