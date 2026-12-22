# Feature Specification: Workspace recovery report (MG-3054)

**Feature Branch**: `feat/spec-ahead-2`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger MG-3054: "New capability workspace-locks: workspace-recovery-report. Recovered workspace equals last committed revision; planted run where it does not (test must reject)." One acceptance sentence (AC-1, source row CX012-0125).

## Clarifications

### Session 2026-12-22

Decided with documented defaults under the standing rule for autonomous work (no owner question).

- Q: How is "the branch's current head version" read for the check? → A: From the stored branch record read fresh in the report, not from the scan, so a head reused from the open (knownHead) is still checked against the store (FR-001).
- Q: Which fingerprint is compared? → A: The envelope fingerprint: the head content is encoded again and its fingerprint must equal the version's stored envelope fingerprint (FR-001).
- Q: Is the save time shown in local time? → A: The record keeps UTC milliseconds; the text shows UTC in ISO form; local time is for the GUI split (FR-002).
- Q: Where is the report reachable outside the studio? → A: Nowhere new in this feature; it is a library reader with text and JSON, tested directly. A CLI surface is out of scope (FR-006).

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

**Independent Test**: A clean planted workspace: the report names the head and states the match, with no drafts or tasks.

**Acceptance Scenarios**:

1. **Given** a clean session, **When** the report is built, **Then** it states the match and lists nothing outside the recovered workspace.

### Edge Cases

- A workspace with no checkpoint (clean, with a note): the report states the match and repeats the scan's note.
- A read-only reopen (the person chose open read-only or export): the report is built from the scan without Recover and says nothing was changed.
- Versions committed after the close checkpoint (dirty for that reason): the head is still the branch's last committed version; the report says so.
- A head that cannot be read back (a damaged blob): the report is not built; the existing read error is returned, as the scan does today.
- Stored projects replay unchanged: the report is computed from the scan and the stored records only and stores nothing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (AC-1): The report MUST state whether the recovered workspace equals the last committed version: the scan's head names the branch's current head version, and the fingerprint of the head content read back equals that version's stored fingerprint.
- **FR-002** (AC-1): The report MUST name the branch, the head version id and number, and its save time.
- **FR-003**: The report MUST list what is not part of the recovered workspace: the latest checkpoint's draft (0 or 1), the interrupted or uncertain tasks and the still-running tasks (the latter remain only on a read-only open, since Recover marks them interrupted), each with count and task ids, and the pending decisions count.
- **FR-004**: The report MUST be read-only: it sends, resumes and deletes nothing, takes no provider or network object, and stores nothing; building it twice gives the same report.
- **FR-005** (AC-1): When the recovered workspace does not match, the report MUST say which checks failed, named `head_not_branch_head` and `content_differs`, listed in that order and only when failed.
- **FR-006**: The report MUST be available as plain text for the person and as a versioned JSON record for tests and tools; the studio's display of it is a separate GUI feature.

### Key Entities

- **Recovery report**: branch, head version, match result with the failed check if any, items outside the recovered workspace, and the scan's condition and reasons.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After recovering a dirty planted session, the report states the match and names the third of 3 versions; drafts (1) and interrupted tasks (1) are listed outside it; a second build is identical (test `backlog.mg_3054.ac01_recovered_equals_last_committed`).
- **SC-002**: A clean reopen states the match with nothing outside (test `backlog.mg_3054.ac01_clean_reopen_report`).
- **SC-003**: 2 of 2 planted mismatches (an older head; altered content) are reported as not matching with the right failed check, and a planted report claiming a match for them is rejected (test `backlog.mg_3054.ac01_planted_mismatch_rejected`).

## Assumptions

- The scan and Recover (MG-346, MG-357, MG-359) are unchanged; the report is a reader over their result and the stored records.
- The studio's recovery dialog showing the report is the studio window's slot: proposed split MG-3054-gui.
