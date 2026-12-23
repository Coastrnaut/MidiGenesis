# Usage State Requirements Checklist: Usage state per login

**Purpose**: Requirements quality for per-login usage state, the takeover of the previous file and unreadable state
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement text to meet the item; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Is every part of a login's state (last reading, failure counts, start record, folder limit, folder stop, extra-usage note) named as kept per login? [Completeness, Spec §FR-001]
- [x] CHK002 Is the behaviour defined for a login with no own file and no previous file? [Completeness, Spec §Edge Cases]
- [x] CHK003 Are all classes of the previous file (names this login, names another login, unreadable or no login) given an outcome? [Completeness, Spec §FR-003, §FR-004]
- [x] CHK004 Is the outcome for a login's own file that exists but cannot be read defined, including that it is never overwritten? [Completeness, Spec §FR-005]
- [x] CHK005 Is the clearing command's scope with per-login files and with an unreadable file stated? [Completeness, Spec §FR-007]
- [x] CHK006 Is the reply-reading write path (a song reply's rate-limit event) bound to the replying login's file? [Completeness, Spec §FR-009]

## Requirement Clarity

- [x] CHK007 Is "cannot be read" spelled out with the same causes and the same 2-second retry for the own file and the previous file? [Clarity, Spec §FR-004, §FR-005]
- [x] CHK008 Is the file name given exactly, with the hash length and what it is a hash of? [Clarity, Spec §FR-002, Data model]
- [x] CHK009 Is the refusal named by a stable code and does its message say which file and what a person can do? [Clarity, Spec §FR-004, Data model §Refusal]

## Requirement Consistency

- [x] CHK010 Do the takeover requirements agree with the MG-4108 rule that the previous program's file is never written, renamed or removed? [Consistency, Spec §FR-003, Assumptions]
- [x] CHK011 Are the turn and lock rules consistent between the spec (FR-006, Clarifications) and the plan's research R4? [Consistency]

## Acceptance Criteria Quality

- [x] CHK012 Are research's cases 5a-5c stated with their counts (0 readings and 0 songs in 5c) and the planted fault? [Measurability, Spec §SC-001]
- [x] CHK013 Is "one reading per login with two logins" stated with a lane count and an exact read count? [Measurability, Spec §SC-004, US3]

## Edge Cases and Non-Functional

- [x] CHK014 Are concurrent takeovers by several runs of one login addressed? [Edge Case, Spec §Edge Cases, §FR-003]
- [x] CHK015 Are privacy requirements explicit: no account name, address or path in the file name or logs, and no read of Claude Code's credential or settings files? [Security, Spec §FR-002, §FR-008, §SC-005]
- [x] CHK016 Is the waiting factory run's behaviour on the new refusal defined (asks again, no read starts)? [Coverage, Spec §Clarifications, §FR-004]

## Notes

- Reviewed against spec.md, plan.md, research.md, data-model.md and contracts/usage-state-files.md on 2026-12-22. Fixes
  made during the review: FR-005 now names the causes of "cannot be read" like FR-004 (CHK007), FR-004 has the same
  2-second retry (CHK007), and an edge case covers a login with no own and no previous file (CHK002).
