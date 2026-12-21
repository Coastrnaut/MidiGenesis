# Harmony and Compatibility Checklist: Harmonize a melody whose key changes

**Purpose**: Test the quality of the requirements on keys, compatibility and refusals
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written; it says nothing about the implementation.

## Requirement Completeness

- [x] CHK001 Is it stated which key holds when a change lies before the melody's first bar? [Completeness, Spec §US1.2]
- [x] CHK002 Is it stated what happens to a chord that would sound across the change? [Completeness, Spec §FR-002]
- [x] CHK003 Is it stated what the person reads when the song declares no first key but has a later key change? [Gap]

## Requirement Clarity

- [x] CHK004 Is "chord of the key" defined so that two people judge a chord alike? [Clarity, Spec §FR-001]
- [x] CHK005 Is the case "one key only" defined precisely enough for a byte comparison? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK006 Do the requirements for the command and for the tool ask for the same chords and the same key text? [Consistency, Spec §FR-004, §FR-005]

## Acceptance Criteria Quality

- [x] CHK007 Can the share of chord tones be measured for each stretch alone? [Measurability, Spec §SC-002]
- [x] CHK008 Is the planted fault named? [Measurability, Spec §SC-004]

## Edge Case Coverage

- [x] CHK009 Are several changes, two changes at one bar, mode-only changes and unknown scales covered? [Coverage, Spec §Edge Cases]
- [x] CHK010 Is the state of the song after a refusal stated? [Coverage, Spec §FR-007]

## Dependencies and Assumptions

- [x] CHK011 Is it stated that the accompaniment command stays as it is? [Assumption, Spec §Assumptions]

## Review

2026-12-21: all items met. CHK003 and CHK004 were not met at first; the spec got an edge case and a definition for them.
