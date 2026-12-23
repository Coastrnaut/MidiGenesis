# Feature Specification: MG-4147 Approvals name the draft they came from, and the version shows it

**Feature Branch**: `fix/mg-4146-4147-authorship` (spec directory `4147-mg-4147-approvals-name-their-draft`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: Re-check of MG-2887 (C:/GIT/MidiGenesis-tmp/rechecks/MG-2887.md, finding G1). MG-2887 lets an approval record the
draft it came from (the draft version and its content hash) and reads back whether the person changed the draft before
approving it ("edited"). No approval path records it: neither Approve of a stored draft (the composer session's Approve,
the workbench Accept, guided mode, the change walk) nor partial acceptance (the candidate decisions panel's Accept part,
the A/B compare dock). Nothing shows it either: `studio revision show` and `studio history list` name neither the
draft, the role that wrote it, its model, nor whether it was edited.

**Dependency**: MG-2887 (draft source of approvals), MG-378 (provider labels of drafts and approvals), MG-508 (partial
acceptance), MG-690 (`studio revision show`, `studio history list`).

## Clarifications

### Session 2026-12-22

Autonomous run: documented reversible defaults (lead brief), not owner approvals.

- Q: Which approvals name a draft? → A: Every approval that accepts a stored draft version: Approve in full (the stored
  draft accepted as it is) and partial acceptance (a part of the draft taken into the song). Merges and promotions name
  their parents already and are unchanged; approvals of candidates kept in the candidate list (MG-3590) have no draft
  version and name none.
- Q: What is "edited"? → A: Yes when the approved content differs from the draft's content (MG-2887's rule), so a partial
  acceptance that leaves out part of the draft reads yes and a full Approve reads no.
- Q: What do the two commands show? → A: For an approval naming a draft: the draft version id and hash, the draft's role
  (the agent role that wrote it), the draft's model (its provider model, when it names one) and edited yes/no. An approval
  without a draft, and every other version, shows no draft fields (never guessed).
- Q: What if the draft version's own record cannot be read? → A: The approval still shows `draft` (id and hash, from its
  own record) and `edited`; `draft_role` and `draft_model` are left out rather than guessed.
- Q: What does "after reopening with transcripts off" mean? → A: The fields come from the stored version records alone: a
  workspace closed and opened again, with raw transcripts not kept (the default; they are opt-in), shows the same fields.
- Q: Which tests go the person's way? → A: The studio document's Approve of a stored draft (the call the composer session's
  Approve makes), the candidate decisions panel's Accept part (offscreen), and `studio revision show` and
  `studio history list` on the command line (in process) before and after the document is closed and reopened.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An approval remembers its draft (Priority: P1)

A musician approves a model's draft in full, or takes only part of another draft. Each approval records which draft it
came from, and the partial one says the person edited it.

**Independent Test**: Approving a stored draft in full records that draft with edited = no; accepting part of a draft
records it with edited = yes.

**Acceptance Scenarios**:

1. **Given** a stored draft written by role `bass_specialist` with model `qwen-label`, **When** the person approves it,
   **Then** the approval names the draft version and hash, and edited is no.
2. **Given** a draft adding notes in two bars, **When** the person accepts only one bar, **Then** the approval names the draft
   and edited is yes.
3. **Given** a composer session with several open changes, **When** the person approves them one after another in the
   window, **Then** each approval names its own draft, stored on the version it is approved on, and edited is no.
4. **Given** "Resume interrupted run" whose kept draft holds other notes than the resumed run shows, **When** the person
   approves, or closes the studio, reopens it and approves, **Then** the notes the resumed run showed are committed.
5. **Given** an approval in the window and then the studio closed and reopened, **When** the person approves another open
   change from the saved session, **Then** it is not refused as stale; **and when** the song was changed by hand after
   reopening, **Then** the saved change is refused as stale.
6. **Given** a stored draft and then a lock set on the song and taken away again, **When** the person approves the change,
   **Then** the music shown is committed and the approval names the stored draft (reader round 2, T010).

---

### User Story 2 - The version shows its draft (Priority: P1)

**Independent Test**: `studio revision show` of each approval and `studio history list` list draft, role, model and edited.

**Acceptance Scenarios**:

1. **Given** the two approvals, **When** the person runs `studio revision show` on each, **Then** each names the draft id and
   hash, the role `bass_specialist`, the model `qwen-label` and edited no / yes.
2. **Given** the same branch, **When** the person runs `studio history list`, **Then** the rows of the two approvals carry the
   same fields and every other row carries none.

---

### User Story 3 - Still so after reopening (Priority: P2)

**Independent Test**: After the studio document is closed and the workspace opened again (raw transcripts off), both
commands print the same fields byte for byte.

### Edge Cases

- An approval stored before this change names no draft: no draft fields, nothing rewritten.
- A draft whose provider names no model: `draft_model` is left out; the role is still shown.
- A refused approval (stale, hash mismatch) stores nothing, as before.
- The draft version's record cannot be read: `draft` and `edited` print; `draft_role` and `draft_model` are left out.
- The draft branch removed later: the fields still print from the approval's record.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (AC-1): Approve of a stored draft records the draft (version and hash) with the approval.
- **FR-002** (AC-1): Partial acceptance records the draft it took part of; the approval reads edited = yes when the
  approved content differs from the draft.
- **FR-003** (AC-2): `studio revision show` of an approval naming a draft prints `draft` (`revision`, `hash`), `draft_role`,
  `draft_model` (when the draft names a model) and `edited` (true or false); other versions print none of them.
- **FR-004** (AC-2): `studio history list` prints the same four fields on the rows of such approvals and none elsewhere.
- **FR-005** (AC-3): The fields are read from the stored version records only; reopening the workspace with raw
  transcripts off prints them unchanged.
- **FR-006**: Old approvals are never rewritten; each AC has a test on the person's way with a planted fault; offline.
- **FR-007** (AC-1, reader findings 2026-12-22 and 2026-12-23): every Approve in the composer session's window names the
  stored draft of the proposal, and the draft is the music shown. When the session is saved, a stored draft is kept only
  while it was made on the current version of the song and its music equals the change's music (notes, tracks, chords,
  sections, and the song's locks as they are); otherwise it is stored again. So after an earlier approval, and after
  "Resume interrupted run" when the resumed run shows other notes under the same id, role and summary, the change gets a
  new draft on the current version; Approve commits it exactly and names it (edited no). A session closed and reopened
  holds those drafts: its open changes are approved from the saved session without being refused as stale, and the notes
  committed are the ones the session showed. A change that really conflicts with the song (the song changed by hand after
  reopening, or a change withdrawn for overlapping an approved one) is still refused, and a lock's refusal still wins. At
  Approve the draft is checked again: if it was not made on the current version or is not the music shown (a lock was
  set or taken away since it was stored, each its own version), the music shown is committed with the song's checks and
  the approval still names the stored draft, read back as edited when the music differs from it.
- **FR-008** (AC-2, reader finding): A composer session draft is stored with the role of the proposal that wrote it
  (an agent role of 1..24 letters a-z, digits, `_` or `-`); other role text falls back to `composer`.

### Key Entities

- **Draft source**: the draft version id and content hash an approval names (MG-2887).
- **Draft details shown**: the draft's role and model, read from the draft version's record; edited from MG-2887's rule.

## Success Criteria *(mandatory)*

- **SC-001**: 2 of 2 approval paths in the test (full Approve, partial acceptance) record their draft; edited reads no and yes.
- **SC-002**: Both commands show draft, role, model and edited for the 2 approvals and for no other version.
- **SC-003**: After reopening, the command output for both versions is identical to the output before.
- **SC-004**: Each planted fault is caught: the draft not passed on Approve (AC-1, and AC-3: nothing is shown after
  reopening), the draft not passed on partial acceptance (AC-1), the fields not printed (AC-2).

## Assumptions

- The candidate list's Apply (MG-3590) applies a kept candidate, not a stored draft version; it names no draft (MG-4146
  names its model instead).
- The workbench Accept and guided mode use the same stored-draft Approve and are covered by it; the A/B compare dock uses
  the same partial path.
- Not covered: the change walk's approval (change_walk.cpp) has no window or command yet, so no test on the person's way
  exists for it; it is not promised here.
- Undo and the candidate store's own records belong to another slot (MG-4132, MG-4133) and are not changed.
- Offline; no provider call; no schema change (MG-2887 stores the field already).

## Known limits

- An Approve that goes through while a lock on another part of the song is still set is not proven: a composer session's
  change is the whole planned song and leaves no part alone, so lockAfterDraftTakesOtherPath proves only the refusals.
