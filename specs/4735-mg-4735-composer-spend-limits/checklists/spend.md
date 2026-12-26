# Spending Requirements Checklist: one limit and one count for the flow and the composer session

**Purpose**: judge whether the requirements on the shared limit, the count, the held amount, resume, restart and the refusal message are
complete, clear and testable
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Review Ownership**: a reader who did not write the spec judges these boxes.
**Marker Semantics**: `[x]` means the requirement is well written, not that the work is done.

## Requirement Completeness

- [x] CHK001 Are the members of the shared count listed, and are the pages left out named with a reason? [Completeness, Spec FR-002, Clarifications, Assumptions]
- [x] CHK002 Is it stated for each kind of limit (requests, tokens, cost) which page it comes from and which value holds? [Completeness, Spec FR-001, Key Entities]
- [x] CHK003 Is it stated what is held before a request is sent, and what replaces it afterwards? [Completeness, Spec FR-003, FR-005]
- [x] CHK004 Is it specified what the person reads when a limit refuses a request? [Completeness, Spec FR-006]

## Requirement Clarity

- [x] CHK005 Is the beginning and the end of the count unambiguous? [Clarity, Spec FR-004]
- [x] CHK006 Is it clear that a request waits for nothing when the rest is held by another one? [Clarity, Spec Clarifications, User Story 3]
- [x] CHK007 Is "largest possible use" defined well enough to be computed? [Clarity, Spec FR-003]

## Requirement Consistency

- [x] CHK008 Do the rules agree with MG-4354's decision that each page keeps its own count, or is the difference named? [Consistency, Spec Assumptions]
- [x] CHK009 Do FR-004 and the edge case about a closed program say the same about a new window? [Consistency, Spec FR-004, Edge Cases]
- [x] CHK010 Is the rule for a request without a known price the same as before this feature? [Consistency, Spec Edge Cases, FR-007]

## Acceptance Criteria Quality

- [x] CHK011 Can every success criterion be decided by a count or an amount? [Measurability, Spec SC-001 to SC-004]
- [x] CHK012 Does every requirement have an acceptance scenario or an edge case? [Coverage, Spec FR-001 to FR-010]

## Scenario and Edge Case Coverage

- [x] CHK013 Are resume in the same window and resume after a restart both defined? [Coverage, Spec User Story 1, Edge Cases]
- [x] CHK014 Are both orders defined, flow first and composer session first? [Coverage, Spec User Story 2]
- [x] CHK015 Are a cancelled, a failed and an unreported request defined? [Edge Case, Spec Edge Cases]
- [x] CHK016 Is the behaviour of a local model defined, with and without a limit set by the person? [Edge Case, Spec Clarifications, Edge Cases]

## Dependencies & Assumptions

- [x] CHK017 Is it named what other features still have to do (a changed limit in an open connection, the Models panel's limit)? [Dependency, Spec Assumptions]

## Notes

- Judged by research, an outside reader: report J4735b (specs at a921eac3f9). 15 boxes ticked as approved there; Third reading J4735c (specs at 8118f5e8f3): CHK005 ticked, CHK012 opened again (FR-012 had no scenario), CHK017 stays open. Second outside reading at 61f33a0e3c (judge-4783-4749-second.md, section 6): CHK012 and CHK017 met.
- Mark items `[x]` only after review confirms the requirement-quality criterion is satisfied.
- `/speckit-implement` reads the boxes and does not change them.
