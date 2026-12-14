# Record-integrity Checklist: Candidate records

**Purpose**: Requirements quality for candidate records and their approval rules
**Created**: 2026-12-14
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text sufficient. Reviewed by the feature agent (BUILD-1000 autonomous rule).

## Completeness

- [x] CHK001 Are all record fields listed? [Completeness, Spec §FR-001, data-model]
- [x] CHK002 Is the hash input defined field by field, with the approval excluded? [Completeness, Spec §Clarifications]
- [x] CHK003 Are all refusal codes named, including duplicate? [Completeness, Spec §FR-005, §Edge Cases] (fixed: duplicate added)

## Clarity

- [x] CHK004 Is "stale" defined by token and event hash? [Clarity, Spec §FR-005] (fixed)
- [x] CHK005 Is "altered" defined, with how an altered candidate can arise? [Clarity, Spec §Clarifications, §FR-008]
- [x] CHK006 Is "one approved child" defined (siblings share a parent; roots have none)? [Clarity, Spec §Clarifications]
- [x] CHK007 Is the order of approval checks stated? [Clarity, Spec §FR-005] (fixed)

## Consistency

- [x] CHK008 Do the approval path statements agree with the existing workspace approval (store returns, caller commits)? [Consistency, Spec §Clarifications, plan R2]
- [x] CHK009 Do discard rules agree with the approved state? [Consistency, Spec §FR-004, US2]

## Acceptance criteria

- [x] CHK010 Are SC-001..003 countable from the store and event hashes? [Measurability, Spec §SC]

## Scenario and edge coverage

- [x] CHK011 Is behaviour after undo (re-approve, second undo) defined? [Recovery, Spec §Edge Cases] (fixed)
- [x] CHK012 Is a no-change proposal covered? [Edge Case, Spec §Edge Cases]

## Non-functional

- [x] CHK013 Is the privacy rule (no credentials, prompts, transcripts) stated? [Security, Spec §FR-007]
- [x] CHK014 Is persistence explicitly out of scope? [Assumption, Spec §Clarifications, §Assumptions]
