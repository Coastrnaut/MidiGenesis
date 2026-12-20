# Feature Specification: Song workspace guards (atomic failure, checkpoint origin, exact restore, cross-role clashes, flush before acknowledgement)

**Feature Branch**: `feat/g008-workspace`

**Created**: 2026-12-19

**Status**: Draft

**Input**: MG-2181 (ledger acceptance, verbatim):
"AC-1: When a failure is injected after a change is applied but before commit, the committed score hash and every outside
effect stay unchanged. Test backlog.cap_0543.ac01_atomic_under_injected_post_apply_failure [fail: A partly applied change is
left committed.] | AC-2: When a checkpoint is opened in a later session, its origin session is verified, or the ambiguity is
shown to the person. Test backlog.cap_0543.ac02_verify_checkpoint_origin [fail: A checkpoint from another session is
restored silently as if it were this session's.] | AC-3: Restoring revision N gives exactly revision N's score hash, and
edits on a draft are not written to main before promotion. Test backlog.cap_0543.ac03_exact_restore_and_draft_isolation
[fail: A draft edit is visible on main before promotion.] | AC-4: When edits from parallel roles are merged, harmony clashes
between tracks are reported, not only the validity of each track. Test backlog.cap_0543.ac04_report_cross_role_harmony_clashes
[fail: The merge checks only per-track validity.] | AC-5: No commit is acknowledged before its data is flushed to disk, and
after a simulated power loss or a failed flush the workspace reopens intact with every acknowledged commit. Test
backlog.cap_0543.ac05_no_ack_before_flush [fail: A commit is acknowledged before the flush succeeds, or the write cache is
trusted without a flush.]"

## Clarifications

### Session 2026-12-19

Answered with documented, reversible defaults (autonomous run, no owner question).

- Q: Which tracks does a job "write"? → A: The tracks whose notes differ between the base song and that job's result (its
  note footprint); a clash is cross-role only when its two tracks were written by two different merged jobs.
- Q: Is a clash between a job's new track and an unchanged base track reported? → A: No; this feature reports clashes
  between roles. Base-to-job clashes are left to the existing line clash report.
- Q: Do unison and octave doublings count? → A: No; only clashes (minor second or major seventh, as in the existing line
  clash report).
- Q: Is the clash list part of the batch digest? → A: No; it is derived from the merged content, which the digest already
  covers, so existing digests stay equal.
- Q: May a checkpoint from another session ever be restored? → A: Only after the person confirms in the studio; the core
  never restores it on its own and the classification does not restore anything.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A failed save changes nothing (Priority: P1)

A musician edits a song; the save fails after the change was prepared but before it was stored. The song, its history and
everything around it (the save status, the event log, decisions) look exactly as before the edit.

**Why this priority**: a half-stored change is the worst failure a song workspace can have.

**Independent Test**: inject a store failure at commit time after every write of an edit was staged; compare the stored
head, its score hash, the number of versions and events and the save status before and after.

**Acceptance Scenarios**:

1. **Given** a song at version V, **When** an edit's commit fails after all its writes were staged, **Then** the head is
   still V with the same score hash, no version, event or decision was added, and the save status shows the failure,
   never "saved".
2. **Given** the same failure on an approval of a proposal, **When** it fails, **Then** the proposal stays pending and no
   decision is stored.

---

### User Story 2 - A checkpoint says which session wrote it (Priority: P1)

A musician reopens a song days later. The latest checkpoint holds unsaved drafts. If that checkpoint was written by the
session being resumed, it is used as before; if it came from another session, or no session is recorded, the studio says
so instead of restoring it silently as this session's.

**Why this priority**: restoring another session's drafts as if they were one's own mixes work silently.

**Independent Test**: write checkpoints with and without an origin session; classify the latest one against the session
being resumed.

**Acceptance Scenarios**:

1. **Given** a checkpoint written by session S, **When** S is resumed, **Then** its origin is "verified".
2. **Given** a checkpoint written by session S, **When** session T is resumed, **Then** its origin is "other session" and
   a plain sentence names that the drafts came from another session; nothing is restored automatically.
3. **Given** a checkpoint with no recorded session, **When** any session is resumed, **Then** its origin is "unknown" with
   a plain sentence.
4. **Given** a checkpoint whose recorded session no longer exists in the song, **When** it is classified, **Then** its
   origin is "missing session" with a plain sentence.

---

### User Story 3 - Restore is exact and drafts stay on their branch (Priority: P1)

A musician restores version N and expects exactly N. An agent's draft branch is edited; main does not change until the
person promotes it.

**Why this priority**: restore and draft isolation are the base of every undo and every autonomous run.

**Independent Test**: make versions 1..4 on main, restore 2, compare score hashes; edit a draft branch twice, compare
main's head and hash before and after, then promote.

**Acceptance Scenarios**:

1. **Given** versions 1..4, **When** version 2 is restored, **Then** the new head's score hash equals version 2's exactly.
2. **Given** a draft branch with two edits, **When** main is read, **Then** main's head and score hash are unchanged.
3. **Given** the draft is promoted, **When** main is read, **Then** main holds the draft's content.

---

### User Story 4 - Merged role edits report clashes between tracks (Priority: P2)

Two roles work in parallel (for example bass and keys) on separate tracks. Each part is valid on its own, but together
they sound a minor second apart. When the results are merged, the batch report lists those clashes between the roles'
tracks.

**Why this priority**: per-track validity hides the most audible merge problem.

**Independent Test**: run a parallel batch with two jobs writing disjoint tracks that clash; read the batch report.

**Acceptance Scenarios**:

1. **Given** two jobs writing separate tracks whose notes sound a minor second (or major seventh) apart, **When** they are
   merged, **Then** the report lists each such clash with both tracks, the bar and beat.
2. **Given** a clash that was already in the base song, **When** the batch merges, **Then** it is not reported as new.
3. **Given** two jobs whose tracks do not clash, **When** they are merged, **Then** the clash list is empty.

---

### User Story 5 - Nothing is acknowledged before it is on disk (Priority: P1)

A musician saves; the studio says "saved" only after the data is flushed. After a simulated power loss (the files as
they were on disk right after the acknowledgement) or after a failed flush, the song reopens with every acknowledged
version.

**Why this priority**: an acknowledged save that is lost breaks trust in every save.

**Independent Test**: commit versions on a disk workspace; after each acknowledgement copy the files on disk as they
are into a new folder and reopen the copy; inject a failed flush and check that no acknowledgement was given.

**Acceptance Scenarios**:

1. **Given** a disk workspace, **When** each commit is acknowledged and the on-disk files are copied at that moment,
   **Then** the copy reopens with that commit as head and passes the integrity check.
2. **Given** a failed flush (commit failure), **When** the save is attempted, **Then** no acknowledgement is given, the
   save status is failed (never saved), and the reopened workspace holds every earlier acknowledged commit.
3. **Given** a connection whose engine settings would trust the write cache (no full synchronous flush), **When** it is
   opened for writing, **Then** it is refused.

### Edge Cases

- A failure injected on a branch other than main leaves both branches unchanged.
- A checkpoint written by the person without any session (plain editing) is "unknown"; the studio may still offer it.
- A batch where only one job writes notes reports no cross-role clash.
- Percussion tracks are never reported as clashing (as in the existing line clash report).
- A restore of the current head content is refused as "nothing to restore", as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A commit that fails after its writes were staged MUST leave the stored head, its score hash, the version,
  event and decision records unchanged, and the save status MUST show the failure and never "saved" (AC-1).
- **FR-002**: A checkpoint MUST be able to record the session that wrote it; the periodic checkpoint writer MUST record its
  session when it has one.
- **FR-003**: The workspace MUST classify the origin of a checkpoint against the session being resumed as `verified`,
  `other_session`, `missing_session` or `unknown`, each with one plain sentence; only `verified` may be restored without
  showing the sentence (AC-2).
- **FR-004**: Restoring a version MUST give a new head whose score hash equals that version's exactly; edits on a draft
  branch MUST NOT change main's head or score hash before promotion (AC-3).
- **FR-005**: After a parallel batch merges results of two or more jobs, the batch report MUST list every clash (minor
  second or major seventh between two pitched tracks sounding together) between tracks written by different jobs that is
  not in the base song, with both tracks and the bar and beat (AC-4). The list is a report: it never blocks or changes
  the merge.
- **FR-006**: A commit MUST be acknowledged only after the store reports success; on a disk workspace that success comes
  after a full synchronous flush, and connections whose settings skip the flush MUST be refused for writing (AC-5).
- **FR-007**: The files of a disk workspace copied right after an acknowledgement MUST reopen with that commit as head
  and pass the integrity check (simulated power loss, process level only; no hardware power cut is claimed).

### Key Entities

- **Checkpoint origin**: verified | other_session | missing_session | unknown, plus a sentence.
- **Cross-role clash**: two tracks of different jobs, their pitches, interval, bar and beat.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In each injected post-apply failure case, 0 versions, events or decisions are added and the head hash is
  equal before and after (test `backlog.cap_0543.ac01_atomic_under_injected_post_apply_failure`).
- **SC-002**: All four origin classes are produced by their fixtures; 0 checkpoints from another session classify as
  verified (test `backlog.cap_0543.ac02_verify_checkpoint_origin`).
- **SC-003**: Restored hash equals target hash in 100% of fixture restores; main's hash is unchanged after every draft
  edit (test `backlog.cap_0543.ac03_exact_restore_and_draft_isolation`).
- **SC-004**: The planted cross-role clash is reported; the base clash and the non-clashing batch report 0 (test
  `backlog.cap_0543.ac04_report_cross_role_harmony_clashes`).
- **SC-005**: Every acknowledged commit is present after reopening each copied state; 0 acknowledgements after a failed
  flush (test `backlog.cap_0543.ac05_no_ack_before_flush`).

## Assumptions

- "Outside effects" are the records a commit writes besides the version (events, decisions, proposal status) and the save
  status shown to the person; provider sends are not part of a commit and are covered by MG-339/MG-341.
- The studio window wording for the origin sentence is not changed in this feature; the core classification and sentence
  are provided for it (the studio already asks before restoring a checkpoint, MG-1632).
- Merged backlog ids that the four-way review folded into MG-2181 (MG-2182, 2185, 2194, 2435, 2437, 2438, 2447, 2462,
  2469, 2471) are not carried here: carriage waits for the mg_ledger merged-state tooling (MERGE-PLAN step 1).
- No schema or file format changes: the origin session uses the existing checkpoint session field.
- Power loss is simulated at process level by copying the files on disk; no hardware cut is performed or claimed.
