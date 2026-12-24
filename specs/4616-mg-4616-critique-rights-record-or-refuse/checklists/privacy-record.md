# Privacy Record Requirements Checklist: Studio critique keeps its send-rights record or refuses

**Purpose**: Unit tests for the requirements of MG-4616
**Created**: 2026-12-24
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means an outside reader judged the requirement text good enough. The writer left every box open.

## Requirement Completeness

- [x] CHK001 - Is the order (record, then grant, then send) stated without gaps? [Completeness, Spec §FR-001, §Clarifications] (reader T1R, 2026-12-24: right; today's order is at studio_critique.cpp:223-228)
- [x] CHK002 - Is the record's folder named, with its test override and its future owner (MG-4617)? [Completeness, Spec §Clarifications] (reader T1R, 2026-12-24: right, after the fix: the override, MIDIGENESIS_CONSENT_STORE, consent_store.cpp:248-252, was only in the tasks; now in the Clarification)
- [x] CHK003 - Is the routes-in-scope rule stated (local:qwen only) with the reason? [Completeness, Spec §Clarifications] (reader T1R, 2026-12-24: right; studio_critique.cpp:163-165)

## Requirement Clarity

- [x] CHK004 - Is the failure code and message named, and is it stated that no new sentence is needed? [Clarity, Spec §FR-002] (reader T1R, 2026-12-24: right; send_rights.cpp:152)
- [x] CHK005 - Is "durable" tied to the existing writer rather than left undefined? [Clarity, Spec §Facts] (reader T1R, 2026-12-24: right; appendSongRecord uses platform::appendDurable, send_rights.cpp:151)

## Requirement Consistency

- [x] CHK006 - Does the record match the studio window's file and line format? [Consistency, Spec §Facts] (reader T1R, 2026-12-24: right, after the fix: FR-007 states the same line and file name, and that the folder may differ from the window's app data folder, context_action_dialog.cpp:418, until MG-4617)
- [x] CHK007 - Is keeping the standard-error line consistent with "the durable record decides"? [Consistency, Spec §FR-004, §Edge Cases] (reader T1R, 2026-12-24: right)

## Scenario Coverage

- [x] CHK008 - Are dry runs and songs not imported covered as unchanged? [Coverage, Spec §FR-003] (reader T1R, 2026-12-24: right; tasks T004)
- [x] CHK009 - Are repeated runs and a closed standard error covered? [Edge Case, Spec §Edge Cases] (reader T1R, 2026-12-24: right)

## Acceptance Criteria Quality

- [x] CHK010 - Can "written before the stand-in received the request" be measured by the named check? [Measurability, Spec §US1] (reader T1R, 2026-12-24: right, after the fix: T002 now reads the file when the stand-in receives the connection; before, the stand-in had no hook and only a count after the run was named)
- [x] CHK011 - Is the planted fault tied to one named test? [Measurability, Spec §SC-003] (reader T1R, 2026-12-24: right, after the fix: SC-003 names each plant's case and log, with the write-after-send plant)

## Owner Gate

- [x] CHK012 - Is the proposed README sentence written out in full and marked as waiting for the owner? [Gap, Spec §FR-005] (reader T1R, 2026-12-24: right; the sentence itself still waits for the owner's text)

## Notes

- `/speckit-implement` reads these boxes; it does not change them.
