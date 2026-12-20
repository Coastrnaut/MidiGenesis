# Privacy and Robustness Checklist: usage reader diagnostics (MG-3773)

**Purpose**: Unit tests for the requirements on the saved usage report and the reader's retry and turn-taking
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean the code is done.

## Privacy

- [x] CHK001 - Are the masked kinds (e-mail addresses, token-shaped strings) defined precisely enough to test? [Clarity, Spec §Assumptions]
- [x] CHK002 - Is the size cap stated with a number and the behaviour past it? [Clarity, Spec §FR-001, §Edge Cases]
- [x] CHK003 - Is it stated that only the report's standard output is kept and stored credentials are never opened? [Completeness, Spec §FR-005]
- [x] CHK004 - Is the studio's own reading behaviour (no text kept) stated as unchanged? [Consistency, Spec §FR-005]
- [x] CHK005 - Is the saved text's status relative to transcript rules stated? [Gap→resolved, Spec §Clarifications]

## Robustness

- [x] CHK006 - Is the retry bounded (one more try) with its wait time, and are the codes that are not retried named? [Clarity, Spec §FR-003]
- [x] CHK007 - Is the cross-process turn's wait limit and its behaviour after the limit stated? [Completeness, Spec §Clarifications]
- [x] CHK008 - Is a holder that dies while holding the turn covered? [Edge Case, Spec §Edge Cases]
- [x] CHK009 - Are file-name clashes (two failures in one second) covered without overwriting? [Edge Case, Spec §Edge Cases]

## Traceability

- [x] CHK010 - Are AC-1..AC-5 each tied to a measurable outcome? [Measurability, Spec §SC-001..SC-005]
- [x] CHK011 - Is the place where the file is named (usage-log line and pause message) stated? [Completeness, Spec §FR-002]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
