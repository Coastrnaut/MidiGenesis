# Feature Specification: Workspace recovery report (MG-3054)

**Feature Branch**: `feat/spec-ahead-2`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger MG-3054: "New capability workspace-locks: workspace-recovery-report. Recovered workspace equals last committed revision; planted run where it does not (test must reject)." One acceptance sentence (AC-1, source row CX012-0125).

## Clarifications

### Session 2026-12-22

Decided with documented defaults under the standing rule for autonomous work (no owner question).

- Q: How is "the branch's current head version" read for the check? → A: From the stored branch record read fresh in the report, not from the scan, so a head reused from the open (knownHead) is still checked against the store (FR-001).
- Q: Which fingerprint is compared? → A: The envelope fingerprint of the content read again from the store, never of the copy in the scan alone (FR-001; research, KK).
- Q: Is the save time shown in local time? → A: The record and the text give UTC; local time is for the window (FR-002). MG-5377 AC-1 promises
  local time, so its window can't show the text of this feature as it is: it converts `savedAt` itself.
- Q: Where is the report reachable outside the studio? → A: Nowhere new in this feature; it is a library reader with text and JSON, tested directly. A CLI surface is out of scope (FR-006).

### Session 2026-12-30 (research's sentences, KK; the finding was read again against the code of ede17c2281)

- Q: May the report trust the scan's copy? → A: No. The open hands the scan a head it has in memory; the report reads the branch record and the version again (FR-001).
- Q: Does an empty draft bundle count? → A: No. Every checkpoint stores a bundle, mostly an empty one; drafts are counted by their keys (FR-003).
- Q: Is a version of another program damage? → A: Not in a read-only open: "a newer version was stored since" (FR-005).
- Q: Does "equals the last saved version" say that nothing was lost? → A: No, and the text always adds that later unsaved changes are not in it (FR-006).
- Q: Which name does the record get? → A: `SongRecoveryReport`; `RecoveryReport` is the request journal's (MG-341).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - After a crash, the person is told what was recovered, and it is exactly the last saved version (Priority: P1)

The studio stopped while the musician was working. On reopen, the recovery scan (MG-346) finds the session dirty and the person
chooses Recover. Today the person sees the condition and its reasons, but no statement of what the workspace now holds. A
recovery report says it plainly: the workspace resumes from version N of branch main, saved at a given time, and that version's
content was read back and matches its saved fingerprint. It also says what is not part of the recovered workspace: drafts kept
in the last checkpoint, which stay as drafts to review, and tasks marked interrupted or uncertain, which wait for Resume.

**Why this priority**: The whole acceptance sentence: the recovered workspace equals the last committed revision, and the
person can see that it does.

**Independent Test**: A planted workspace with three committed versions, a draft checkpoint and a session left running. After
recovery, the report names the third version as the head, states that the recovered content matches it, lists the draft and the
interrupted task as outside the recovered workspace, and repeating the scan gives the same report. A planted recovery whose head
is the second version, or whose content differs from the stored fingerprint, is reported as not matching, and a planted report
claiming a match is rejected by the check.

**Acceptance Scenarios**:

1. **Given** a dirty session recovered by Recover, **When** the report is built, **Then** it names the branch, the head version (id and number) and its save time, and states that the recovered content equals the last committed version.
2. **Given** a checkpoint with drafts and tasks left interrupted, **When** the report is built, **Then** it lists the drafts and the tasks as not part of the recovered workspace, with counts.
3. **Given** a recovered head that is not the branch's last committed version, or content whose fingerprint differs from the stored one, **When** the report is built, **Then** it says the recovered workspace does not match and names the difference.

---

### User Story 2 - A clean reopen reports the same way (Priority: P2)

A clean reopen also yields a report, so the statement is always available: the workspace opens at the last committed version.

**Why this priority**: The same statement on every reopen keeps the person's view consistent.

**Independent Test**: A clean planted workspace: the report names the head and states the match, with no drafts or tasks; the same song closed with a draft lists that draft.

**Acceptance Scenarios**:

1. **Given** a session closed normally, **When** the report is built, **Then** it states the match. Drafts that were kept on purpose are listed as kept; with none, nothing is listed.

### Edge Cases

- A workspace with no checkpoint (clean, with a note): the report states the match and repeats the scan's note.
- A read-only reopen, or an open without Recover: the text says "Opened", not "Recovered".
- Versions committed after the close checkpoint (dirty for that reason): the head is still the branch's last committed version; the report says so.
- A head that cannot be read back, also one damaged after the scan: no report is built; the read error is returned.
- Stored projects replay unchanged: the report is computed from the scan and the stored records only and stores nothing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (AC-1): The report reads the branch record and then that version's content again from the store (never the copy in the scan). It matches when the scan's head id is the branch's head id and the content read again has the version's stored fingerprint and equals the scan's content. If the read fails, no report is built and that read's error is returned.
- **FR-002** (AC-1): The report MUST name the branch, the head version id and number, and its save time.
- **FR-003**: Outside the recovered song are listed: the drafts by their keys (an empty draft bundle counts 0; something that is no bundle is said as such), interrupted, uncertain and running tasks, requests that need a decision, proposals waiting for review, kept unsaved edits, and sessions that can't be read. A list cut at 200 says "at least 200". The text of a draft is never in the report.
- **FR-004**: The report MUST be read-only: it sends, resumes and deletes nothing, takes no provider or network object, and stores nothing; building it twice gives the same report.
- **FR-005** (AC-1): When the recovered workspace does not match, the report MUST say which checks failed, named `head_not_branch_head` and `content_differs`, listed in that order and only when failed. In a read-only open, a head moved by another program is reported as "a newer version was stored since", not as damage.
- **FR-006**: The report MUST be available as plain text for the person and as a versioned JSON record. The text says "Opened" when Recover wasn't used and "Recovered" when it was, and always adds: "Changes made after this version and not saved are not in it." The studio shows this text after opening, in the place of the present summary's first sentence; the summary's other sentences stay. That window part is MG-5377, not built here.

### Key Entities

- **Recovery report**: branch, head version, match result with the failed check if any, items outside the recovered workspace, and the scan's condition and reasons.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After recovering a dirty planted session, the report states the match and names the third of 3 versions; drafts (1) and interrupted tasks (1) are listed outside it; a second build is identical (test `backlog.mg_3054.ac01_recovered_equals_last_committed`).
- **SC-002**: A clean reopen states the match with nothing outside (test `backlog.mg_3054.ac01_clean_reopen_report`).
- **SC-003**: 2 of 2 planted mismatches (an older head; altered content) are reported as not matching with the right failed check, a planted report claiming a match for them is rejected, and music damaged in the store after the scan gives the read error (test `backlog.mg_3054.ac01_planted_mismatch_rejected`). `checkRecoveryReport` repeats the same calculation, so it is no independent proof; the planted cases are.

## Assumptions

- The scan and Recover (MG-346, MG-357, MG-359) are unchanged; the report is a reader over their result and the stored records.
- The studio's display (last part of FR-006) is MG-5377, after MG-4667, whose AC-2 changes the same lines of document.cpp. Until then a musician does not see this report.
