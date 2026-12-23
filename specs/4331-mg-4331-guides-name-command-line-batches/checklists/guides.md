# Guides Checklist: The guides name the batches that Offline doesn't stop (MG-4331)

**Purpose**: is it specified so that a person finds the exception where they look for it, and so that nothing else changes?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reader approved how the requirement is written, not that it is built. The boxes are open; a reader who did not write
the specification judges them.

## Requirement Completeness

- [ ] CHK001 Is the exact sentence given, and each place where it stands? [Completeness, Spec §FR-001]
- [ ] CHK002 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §Assumptions]
- [ ] CHK003 Is it stated how a person stops such a batch? [Completeness, Spec §FR-001, §SC-004]

## Requirement Clarity

- [ ] CHK004 Is it clear which batches are meant: started from the command line, not in the studio? [Clarity, Spec §FR-004, §Edge Cases]
- [ ] CHK005 Can a person without technical knowledge follow the sentence? [Clarity, Spec §Input]

## Requirement Consistency

- [ ] CHK006 Does the sentence fit with what the guides say about `studio critique` and a stored Offline? [Consistency, Spec §Edge Cases]
- [ ] CHK007 Do "no text in the program changes" and the tooltip that goes too far fit together? [Consistency, Spec §FR-005, §Assumptions]

## Acceptance Criteria Quality

- [ ] CHK008 Can "the behaviour does not change" be measured for both modes? [Measurability, Spec §SC-002, §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK009 Is it covered what happens to a song that was already sent when the batch is stopped? [Coverage, Spec §Edge Cases]

## Dependencies and Assumptions

- [ ] CHK010 Is it stated that a later change of the behaviour is not decided here? [Assumption, Spec §Assumptions]
