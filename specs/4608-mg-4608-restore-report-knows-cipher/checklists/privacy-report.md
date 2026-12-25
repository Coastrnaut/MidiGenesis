# Privacy and Report Requirements Checklist: Restore's report knows the transcript cipher

**Purpose**: Unit tests for the requirements of MG-4608
**Created**: 2026-12-24
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means an outside reader judged the requirement text good enough. The writer left every box open.

## Requirement Completeness

- [x] CHK001 - Are both restore sources (backup folder, .mgarchive file) named in the requirements? [Coverage, Spec §Clarifications] (reader T1R, 2026-12-24: right, after the fix: FR-001 now names both; ws_cli.cpp:952-960 shares one report)
- [x] CHK002 - Are all three transcript reasons (excluded, protected, never recorded) covered by an acceptance scenario? [Coverage, Spec §User Story 1] (reader T1R, 2026-12-24: right, after the fix: scenario 5 adds "never recorded")
- [x] CHK003 - Is the behaviour on a platform without a cipher stated? [Completeness, Spec §FR-003] (reader T1R, 2026-12-24: right; UnavailableTranscriptCipher elsewhere, transcript_cipher.h:41)

## Requirement Clarity

- [x] CHK004 - Is "openable here" defined in terms a test can set up (same scheme, decrypts, magic header)? [Clarity, Spec §Words] (reader T1R, 2026-12-24: right, after the fix: Words now adds the hash and the MGTX1 header, archive_open_report.cpp:43-49, and the test set-up)
- [x] CHK005 - Is it clear that only counts change and no wording changes? [Clarity, Spec §Assumptions] (reader T1R, 2026-12-24: right)

## Requirement Consistency

- [x] CHK006 - Does the "only caller" fact agree with the clarification on restore forms? [Consistency, Spec §Facts] (reader T1R, 2026-12-24: right; one call at ws_cli.cpp:973 serves both sources, and the reader's search finds no other caller)
- [x] CHK007 - Is the hash-mismatch case consistent with how the report already counts? [Consistency, Spec §Edge Cases] (reader T1R, 2026-12-24: right; archive_open_report.cpp:46)

## Privacy and Safety

- [x] CHK008 - Is it stated that no transcript text is printed, logged or written while counting? [Completeness, Spec §FR-004] (reader T1R, 2026-12-24: right)
- [x] CHK009 - Is it stated that the report never changes the restore result or exit code? [Completeness, Spec §FR-005] (reader T1R, 2026-12-24: right; ws_cli.cpp:961-962)

## Acceptance Criteria Quality

- [x] CHK010 - Can SC-001 and SC-002 be measured from the command's text and JSON alone? [Measurability] (reader T1R, 2026-12-24: right)
- [x] CHK011 - Does the planted fault turn exactly one named test red? [Measurability, Spec §SC-003] (reader T1R, 2026-12-24: right, after the fix: SC-003 now says why the core counting test stays green and names the log)

## Dependencies

- [x] CHK012 - Is the dependency on MG-2535's report and MG-491's cipher scheme stated? [Dependency, Spec §Input] (reader T1R, 2026-12-24: right, after the fix: an Assumptions line now states both)

## Notes

- `/speckit-implement` reads these boxes; it does not change them.
