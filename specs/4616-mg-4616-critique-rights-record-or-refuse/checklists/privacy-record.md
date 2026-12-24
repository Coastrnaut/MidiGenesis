# Privacy Record Requirements Checklist: Studio critique keeps its send-rights record or refuses

**Purpose**: Unit tests for the requirements of MG-4616
**Created**: 2026-12-24
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means an outside reader judged the requirement text good enough. The writer left every box open.

## Requirement Completeness

- [ ] CHK001 - Is the order (record, then grant, then send) stated without gaps? [Completeness, Spec §FR-001, §Clarifications]
- [ ] CHK002 - Is the record's folder named, with its test override and its future owner (MG-4617)? [Completeness, Spec §Clarifications]
- [ ] CHK003 - Is the routes-in-scope rule stated (local:qwen only) with the reason? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [ ] CHK004 - Is the failure code and message named, and is it stated that no new sentence is needed? [Clarity, Spec §FR-002]
- [ ] CHK005 - Is "durable" tied to the existing writer rather than left undefined? [Clarity, Spec §Facts]

## Requirement Consistency

- [ ] CHK006 - Does the record match the studio window's file and line format? [Consistency, Spec §Facts]
- [ ] CHK007 - Is keeping the standard-error line consistent with "the durable record decides"? [Consistency, Spec §FR-004, §Edge Cases]

## Scenario Coverage

- [ ] CHK008 - Are dry runs and songs not imported covered as unchanged? [Coverage, Spec §FR-003]
- [ ] CHK009 - Are repeated runs and a closed standard error covered? [Edge Case, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK010 - Can "written before the stand-in received the request" be measured by the named check? [Measurability, Spec §US1]
- [ ] CHK011 - Is the planted fault tied to one named test? [Measurability, Spec §SC-003]

## Owner Gate

- [ ] CHK012 - Is the proposed README sentence written out in full and marked as waiting for the owner? [Gap, Spec §FR-005]

## Notes

- `/speckit-implement` reads these boxes; it does not change them.
