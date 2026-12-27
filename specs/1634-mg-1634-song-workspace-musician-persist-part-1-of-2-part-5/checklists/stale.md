# Stale Promote Requirements Checklist: MG-1634

**Purpose**: Unit tests for the requirements on refusing a promote with a stale base
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 Are both promote routes named? [Completeness, Spec §FR-001] (met: FR-001: song tool and assistant's tool)
- [x] CHK002 Is "nothing written" defined in countable terms? [Completeness, Spec §FR-002] (met: FR-002 and SC-001: newest version and version count unchanged, 0 versions added)

## Requirement Clarity

- [x] CHK003 Is "stale" defined (what the base is compared against)? [Clarity, Spec §FR-001] (met: FR-001 fixed in review: compared with the newest version of the target branch)
- [x] CHK004 Is the AC's test name fixed despite the ledger giving only a prefix? [Clarity, Smallest testable reading, Clarifications] (met: Clarifications Q1: backlog.cap_0254.ac01_promote_refuses_stale_revision, lead may rename)

## Requirement Consistency

- [x] CHK005 Do FR-004 ("cover both routes") and the clarification on one name over two routes agree? [Consistency, Spec §FR-004, Clarifications] (met: FR-004 fixed in review: assistant route under the AC name, song tool route by its existing test)
- [x] CHK006 Does the On main paragraph agree with the Assumptions on product changes? [Consistency] (met: On main: shared path; Assumptions: no change expected, else one stale check)

## Scenario and Edge Coverage

- [x] CHK007 Is the recovery (retry with the new base) covered? [Coverage, Scenario 3, §FR-003] (met: Scenario 3 and FR-003)
- [x] CHK008 Are a missing base and another branch's base covered? [Coverage, Edge Cases] (met: Edge Cases: other-branch base and missing base)

## Dependencies and Constraints

- [x] CHK009 Is the merge of CAP-0228 AC-5 into CAP-0254 AC-1 recorded? [Assumption] (met: Assumptions last bullet: merged by the lead, no acceptance of its own)
- [x] CHK010 Are song kinds, offline, no model and no spend stated? [Assumption] (met: Assumptions: workspace songs, offline, test host not a model, no spend)

## Notes

- `/speckit-implement` reads this state; it never changes the markers.
