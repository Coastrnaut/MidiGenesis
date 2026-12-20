# Feature Specification: Approval inbox offers a replacement preview for a stale candidate

**Feature Branch**: `feat/g-candidate-chooser`

**Created**: 2026-12-20

**Status**: Draft

**Input**: User description: "MG-1454 (CAP-0133 part 4, candidate chooser, musician: create; artifact approval inbox).
AC-5: When an approved change makes a disjoint candidate stale, the inbox offers a replacement preview of it on the new
base and keeps the original's stale outcome in history; a sibling whose scope overlaps the approval or a lock is refused
a re-preview with the reason. Test gui.approval_inbox.replacement_preview."

## Clarifications

### Session 2026-12-20

Resolved with reversible defaults under the standing autonomy rule, no owner question.

- Q: Which items count as stale? → A: The inbox's existing rule: a waiting candidate whose version is no longer the head
  of the session's branch.
- Q: Who is named as the source of the replacement? → A: The original's role, provider profile, model label and mock
  flag; the replacement is the same work, carried over, never a new provider result.
- Q: Which keyboard shortcut opens the action? → A: Alt+P ("Preview replacement"), beside Alt+A, Alt+R and Alt+C.
- Q: How is a reason written? → A: The conflict kind and its detail, one per reason, joined with "; ", e.g.
  "write Keys@9"; a lock shows as kind "lock" or as the candidate check "recheck ingest.lock <path>", so every lock
  refusal contains the word "lock".
- Q: How is the link between original and replacement shown? → A: In the row text: the original ends with
  "replaced by <first 12 characters of the replacement's record>", the replacement with "replaces <first 12 of the
  original>".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Carry a disjoint candidate onto the new version (Priority: P1)

Two candidates wait in the approval inbox, prepared on the same version: one changes the bass in bars 1-4, the other the
keys in bars 9-12. The musician approves the bass one. The keys candidate is now stale (its version is no longer the
newest), but it touches nothing the approval changed. The inbox offers "Preview replacement": the same change prepared
on the new version, which the musician can then approve. The original stays in the history as stale, with a record of
what replaced it.

**Why this priority**: without it a stale candidate can only be refused, and the musician loses work that never
conflicted.

**Independent Test**: approve one of two disjoint candidates in the inbox, choose "Preview replacement" on the other, and
check that a new waiting candidate exists on the new version with the same note changes, that the original is still
listed as stale with "replaced by" and that the history records the replacement.

**Acceptance Scenarios**:

1. **Given** two waiting candidates on one version with disjoint changes, **When** one is approved and the musician asks
   for a replacement preview of the other, **Then** a replacement candidate on the newest version waits in the inbox with
   the same note changes, and the original item is still listed, marked stale and "replaced by" the new one.
2. **Given** that replacement, **When** the musician approves it, **Then** the song holds both changes.
3. **Given** a replacement was already made for this candidate and version, **When** it is asked for again, **Then** the
   same replacement is returned and nothing new is stored.

### User Story 2 - Refuse a re-preview that would collide (Priority: P1)

**Independent Test**: approve one of two candidates that change the same notes; ask for a replacement preview of the
other; and once more with the other candidate's track locked after the approval.

**Acceptance Scenarios**:

1. **Given** a sibling whose changes overlap the approved change, **When** a replacement preview is asked for, **Then** it
   is refused, the reason names the overlap (for example the track and bar written by both), no replacement is stored,
   and the refusal is kept in the history.
2. **Given** a sibling whose changes touch material locked after it was prepared, **When** a replacement preview is asked
   for, **Then** it is refused with a reason that names the lock.

### Edge Cases

- An item that is not stale, or is not a candidate (a plan or a milestone): the action is not offered, and asking anyway
  is refused with a reason.
- An item that is no longer waiting (decided in the meantime): refused as gone, like approve.
- A request by anyone but the person (an agent or the system) is refused as not permitted.
- The panel says the outcome in words in its status line, never by colour alone.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For a waiting, stale candidate, the inbox MUST offer a replacement preview: the candidate's change replayed
  on the current head of the session's branch, stored as a new waiting candidate of the same task.
- **FR-002**: A replacement MUST be refused, with every reason in words, when the change overlaps what changed since it
  was prepared, when a note it touches is gone, when the head locks material it touches, or when the replayed change fails
  the candidate checks; nothing is replaced then.
- **FR-003**: Both outcomes MUST be durable records, so the original candidate keeps its stale outcome in history and a
  repeated request for the same candidate and version returns the recorded outcome.
- **FR-004**: The original MUST stay listed in the inbox as stale with the replacement it led to; the replacement is
  listed with the candidate it replaces. Approving the original stays refused as stale.
- **FR-005**: The panel MUST offer the action for the selected stale candidate (button and keyboard shortcut) and state
  the outcome (offered, with the replacement, or refused, with the reasons) in its status line; the shortcut is Alt+P.
- **FR-006**: Only the person asks for a replacement preview; nothing is sent to a provider and nothing is approved by it.

### Key Entities

- **Replacement outcome**: the original candidate, the version checked against, offered (with the replacement candidate)
  or refused (with the reasons).

## Success Criteria *(mandatory)*

- **SC-001**: In the planted disjoint case the replacement carries exactly the original's note changes on the new version
  and is approvable (2 of 2 changes in the song after approval).
- **SC-002**: In each planted overlap and lock case no replacement is stored and the reason names the overlap or the lock.
- **SC-003**: The original candidate stays readable and listed as stale in every case (0 dropped).

## Assumptions

- The approval inbox and the candidate rebase of MG-365 already exist; this feature adds the musician's action on top.
- "Scope overlaps the approval" means the changed notes or cells overlap what changed between the candidate's version and
  the newest one, as the MG-365 conflict check defines it.
- Fixtures are synthetic; no song is copied.
