# Privacy and Storage Requirements Checklist: Claude Code answers are not kept before Apply

**Purpose**: Unit tests for the requirements of MG-4607 (what is stored, where, when; owner gate; lost-work safety)
**Created**: 2026-12-24
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means an outside reader judged the requirement text good enough. The writer left every box open.

## Requirement Completeness

- [x] CHK001 - Are all places where answer text could be written named (answer file, stream file, call record, panel state, song folder, logs)? [Completeness, Spec §FR-001, §FR-002, §FR-005] (reader T1R, 2026-12-24: right, after the fix: FR-001 now names replies/, the call record, the project folder, logs and the Claude Code stream transcript, claude_cli.cpp:285)
- [x] CHK002 - Are both studio entry points (AI verbs tab, New song with AI) covered by each requirement? [Coverage, Spec §User Story 1] (reader T1R, 2026-12-24: right; scenarios 1-2 new song, 3 AI verbs; an edge case now covers the new song's missing store)
- [x] CHK003 - Is the transcripts-on path specified for success, cipher missing, store refusal and size limit? [Completeness, Spec §FR-003, §Edge Cases] (reader T1R, 2026-12-24: right, after the fix: the size-limit edge case now says it applies with transcripts on and cites transcripts.h:24)
- [x] CHK004 - Is what happens to answer files written by earlier versions stated? [Completeness, Spec §Clarifications] (reader T1R, 2026-12-24: right; left in place, the page names the folder)

## Requirement Clarity

- [x] CHK005 - Is "transcripts on" tied to one setting the person can see (which page, which control)? [Clarity, Spec §Words] (reader T1R, 2026-12-24: right, after the fix: Words named the provider studio's transcriptRetentionDays, but FR-003's MG-491 store checks the song's own setting, Tools > Transcripts, transcripts.h:41-44; now that one)
- [x] CHK006 - Is "except as part of the musical result the person applies" bounded (chart text yes, words around it no)? [Clarity, Spec §FR-001] (reader T1R, 2026-12-24: right, after the fix: FR-001 now bounds it to the notes and the chart text)
- [x] CHK007 - Are the proposed sentences given word for word with their places? [Clarity, Spec §FR-007] (reader T1R, 2026-12-24: right; the window sentence's "unless transcripts are on" was dropped from the proposal because a new song has no store before Apply; both still wait for the owner)

## Requirement Consistency

- [x] CHK008 - Are the three reversed decisions (MG-3588 FR-016, MG-4067, MG-4398) each named with what replaces them? [Consistency, Spec §Conflicts] (reader T1R, 2026-12-24: right; FR-001/FR-002 replace 1 and 2, FR-007 replaces 3)
- [x] CHK009 - Is the "encrypted" promise consistent with the store the plan chooses (MG-491, not the unencrypted MG-179 store)? [Consistency, Plan §Finding] (reader T1R, 2026-12-24: right; MG-491 has no plaintext path, workspace/transcripts.h:5-6; the MG-179 store writes plain JSON, src/qt/transcripts.cpp:61-67)
- [x] CHK010 - Do the lost-work rules (musical result stored before display, ask before closing an unused paid answer) agree with keeping the text only in memory? [Consistency, Spec §FR-004, §Clarifications] (reader T1R, 2026-12-24: right; the paid-answer question exists today, tests/gui/test_ai_verbs_gui.cpp:11)

## Owner Gate

- [x] CHK011 - Is the owner decision (follow the new rule or keep the earlier decisions) stated with both outcomes? [Traceability, Spec §FR-007, §FR-008] (reader T1R, 2026-12-24: right; FR-007 now also says where the yes is recorded)

## Acceptance Criteria Quality

- [x] CHK012 - Can SC-001 be measured by a plain search of the data and project folders for a planted phrase? [Measurability, Spec §SC-001] (reader T1R, 2026-12-24: right; FR-010 names the one test and its log)
- [x] CHK013 - Does SC-004 name what the restart must show and what it must not send? [Measurability, Spec §SC-004, §FR-006] (reader T1R, 2026-12-24: right, after the fix: SC-004 now counts 0 new starts of the stand-in and names the call record shown)
- [x] CHK014 - Is the test change of FR-009 listed per test? [Completeness, Spec §FR-009] (reader T1R, 2026-12-24: right, after the fix: FR-009 now lists the six studio test files found)

## Scope

- [x] CHK015 - Is the API route's behaviour stated (checked, no files) rather than assumed? [Assumption, Spec §Assumptions] (reader T1R, 2026-12-24: right, after the fix: the reader's check of api_verb_route.cpp and api_verb_transport.cpp is now in Assumptions)
- [x] CHK016 - Is the exclusion of command-line factory batches stated with its rule? [Scope, Spec §Edge Cases] (reader T1R, 2026-12-24: right; CLAUDE.md lane rule, transcripts in run folders)

## Notes

- `/speckit-implement` reads these boxes; it does not change them.
