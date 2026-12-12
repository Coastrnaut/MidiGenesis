# Feature Specification: Reject and undo restore the exact old revision

**Feature Branch**: `round8/mg-1059-1071-regen` (group G14; spec folder
`specs/1060-mg-1060-reject-undo-restore-exact-old`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1060 (Round 8, handle F14-b, group G14, wave 3). Plan entry "MG-1060 — F14-b" in
`docs/lab/engineering/rounds/round8/round8-plan.md`; master plan §R8F14 and §6 R8F14-AC04 (shared execution with
R8F21-AC05 "Undo" and R8F20-AC04 "Reject all", whose distinct assertions are kept) and R8F14-AC06 (imported idea).
Scope text: "reject and undo restores the exact old revision; imported owned hook locked while bass/drums are generated
in scope". Files: `src/generators/edit.cpp` (continuation of MG-1059) and its tests. Predecessor MG-1059 (scope,
protected notes, proposal and its compare-and-commit acceptance), whose contracts are fixed for this feature.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is the recommended option, recorded as a reversible lead-agent default.

- Q: Are proposal states (pending, rejected, accepted) stored in the workspace or kept in memory? → A: In memory for
  the session, in a core proposal set; nothing about proposals is written to the workspace (MG-1072 adds stored
  reject-all and distinctness in the candidate store).
- Q: How is "a crash before commit" simulated in the test? → A: The workspace service object is dropped without a
  commit while the Qt-free in-memory store is kept, and a new service is opened over the same store; the head and the
  version count are read again.
- Q: What does undo restore when the person edited again after accepting? → A: Undo follows the service's undo stack
  (the latest change first); exactness to the proposal's base is asserted for an undo directly after the acceptance.
- Q: How is the owned-and-shareable statement recorded on an imported song? → A: As the song metadata value
  `source.rights` = `owned-shareable`, set only by a person; when it is absent or any other value, an imported song
  (`source` = `smf-import`) is study-ineligible with reason `imported_without_rights`.
- Q: Which strategies write the new bass and drums tracks around the imported hook? → A: The role defaults chosen by
  MG-1059's stored-strategy resolution for tracks with no recorded engine (reported as "role default (no recorded
  engine)"); the person may name an explicit strategy instead.

## User Scenarios & Testing *(mandatory)*

The users are a person auditioning regeneration proposals and deciding to keep none, one, or to take one back; and a
person who brings in their own short MIDI idea, locks its hook and asks for bass and drums around it.

### User Story 1 - Auditioning and rejecting proposals never touches the accepted song (Priority: P1)

The accepted song is at revision A with locked material. The person creates at least two proposals on A, auditions them
(previews them one after the other) and rejects them all (R8F14-AC04 first half, R8F20-AC04 "Accepted song exact").

**Why this priority**: rejecting must be free of risk, or a person cannot explore safely.

**Independent Test**: a workspace in memory; record the head revision id, token and content hash and the canonical
event hash of A; create, preview and reject two proposals; read the head again.

**Acceptance Scenarios**:

1. **Given** revision A and two valid proposals based on A with different seeds, **When** each is previewed and then all
   are rejected, **Then** the head revision id, its token, its content hash and its canonical event hash are all equal
   to the values recorded before, and no version or undo step was added.
2. **Given** a preview in progress, **When** it is cancelled, or the process stops before any commit (simulated by
   discarding the in-memory service and reopening the store), **Then** the reopened head is A with the same hashes and
   no partial edit is visible (R8F20-AC04 negative "Crash during preview recovers").
3. **Given** a rejected proposal, **When** acceptance of it is attempted afterwards, **Then** it is refused
   (`regen.proposal_rejected`) and A stays the head.

---

### User Story 2 - Accept, then undo, gives back exactly the old revision (Priority: P1)

The person accepts one proposal (revision B) and then undoes it (R8F14-AC04 second half, R8F21-AC05).

**Why this priority**: undo is the person's guarantee that an accepted change can be taken back without loss.

**Independent Test**: accept a proposal, undo, then compare the new head's content with A: content hash, canonical event
hash and every note, chord, control, section, region lock and metadata entry; check the lineage (B's base is A, the undo
version's target is A).

**Acceptance Scenarios**:

1. **Given** A and an accepted proposal B, **When** the person undoes, **Then** the new head's content hash equals A's,
   its canonical event hash equals A's, its recorded undo target is A, and the history shows A, B, undo-of-B in order.
2. **Given** the undo, **When** redo is asked, **Then** the head content equals B exactly.
3. **Given** a proposal prepared on A while the head has moved to B (negative), **When** it is accepted, **Then** it is
   refused as stale and the head stays B (R8F21-AC05 negative "Stale proposal rejected").
4. **Given** a proposal whose result changes a note outside its scope (planted, negative), **When** it is accepted,
   **Then** it is refused as out of scope and nothing is stored.

---

### User Story 3 - An imported idea with a locked hook gets bass and drums, the hook stays exact (Priority: P2)

The person imports a short owned synthetic MIDI file (a 4-bar lead hook), locks the hook, adds empty bass and drums
tracks and regenerates them over the hook's bars (R8F14-AC06).

**Independent Test**: import the synthetic file, lock, regenerate bass and drums in bars 1-4, export and read the
result with the independent SMF oracle.

**Acceptance Scenarios**:

1. **Given** the imported hook with a track lock, **When** bass and drums are regenerated over its bars, **Then** every
   hook note is identical (start, duration, pitch, velocity, channel) to the imported file's notes as read by the
   oracle.
2. **Given** the result, **When** it is read by the oracle, **Then** the new tracks have notes only inside the hook's bar
   range, every note pairs strictly, bass notes lie in the bass instrument range, drum notes are on the percussion
   channel, and the new tracks use the hook's time map (same PPQ, tempo and metre events).
3. **Given** the imported source (negative), **When** the song or any version derived from it is checked for study
   eligibility, **Then** it is not eligible (provenance `smf-import` without a recorded owned-and-shareable statement),
   so it is never included in a study or evidence export; the provenance marker survives accept, undo and redo.

### Edge Cases

- Rejecting when no proposal exists: no-op, nothing stored.
- Undo after a later edit: the service undoes the latest change first; exactness to the proposal's base is asserted
  for an undo directly after the acceptance.
- Undo when the accepted proposal was already undone: the next undo goes to the version before A, as the service's
  undo stack says; this feature adds nothing there.
- A proposal accepted twice: the second acceptance is refused as stale (its base is no longer the head).
- Two proposals with the same seed: both are kept as separate proposals with the same event hash; rejecting one
  leaves the other pending.
- Imported file with several tracks: only the tracks the person locks are protected by the lock; the rest follow the
  ordinary rules.
- Imported file whose hook does not start at bar 1: the regeneration scope is the person's chosen bars; nothing outside
  them is written.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001 (proposal set)**: A person MUST be able to hold several pending proposals on the same base revision. Each
  proposal is identified, keeps its base token, scope, seed and result, and has a state: pending, rejected, accepted or stale (another member of the same base was accepted).
- **FR-002 (audition and reject)**: Previewing a proposal and rejecting one or all proposals MUST NOT write a version,
  an undo step or a head change. "Reject all" marks every pending proposal of the base as rejected. A rejected proposal
  cannot be accepted (`regen.proposal_rejected`).
- **FR-003 (accept)**: Accepting a proposal MUST use MG-1059's compare-and-commit acceptance (base token and declared
  scope), producing exactly one version whose base is the proposal's base revision; any other pending proposal on the
  same base becomes stale (refused on acceptance with `ws.service.stale`). Acceptance is never retried, rebased or
  re-sent automatically after a refusal.
- **FR-004 (undo exactness)**: Undo of an accepted proposal MUST produce a head whose content hash and canonical event
  hash equal those of the proposal's base revision, and whose recorded undo target is that revision. Redo MUST give the
  accepted content exactly.
- **FR-005 (no partial edit)**: Cancelling a preview or stopping before the commit MUST leave the stored head exactly as
  before; reopening the store shows no partial or pending version from the cancelled work.
- **FR-006 (canonical event hash)**: The canonical event hash used here MUST be MG-1059's hash taken over every track
  of the song (not only the scope), so "exact prior canonical events" is a single comparison.
- **FR-007 (imported idea)**: Regenerating new, empty, unlocked tracks in a scope over an imported, locked hook MUST
  leave every hook note exact, write new notes only in the scope, and use the song's time map; drum tracks stay on the
  percussion channel.
- **FR-008 (provenance and study eligibility)**: A song imported from a MIDI file MUST keep its import provenance on
  every derived version, and a study-eligibility check MUST report it ineligible unless an owned-and-shareable statement
  is recorded for it (metadata `source.rights` = `owned-shareable`, set only by a person; otherwise reason
  `imported_without_rights`). This feature only provides the check and its test; study and evidence exporters (MG-1045 kit)
  consume it.
- **FR-009 (offline)**: Everything runs in the Qt-free core on synthetic in-memory songs and files written under the
  build tree; no provider, network or holdout access.

- **FR-010 (independent reading)**: The imported-idea comparison MUST read the imported and exported MIDI files only
  through the separate SMF oracle program (MG-1037, no product code), comparing its output with the test's own
  hand-written hook notes.

### Key Entities

- **Proposal set**: the pending, rejected and accepted proposals of one base revision.
- **Revision lineage**: base revision, accepted version, undo version and its target, as recorded by the workspace.
- **Study eligibility**: ineligible with a reason, or eligible; derived from the song's provenance and an optional
  owned-and-shareable statement.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After auditioning and rejecting 2 of 2 proposals, the head id, token, content hash and canonical event
  hash equal the recorded values (4 of 4 equal) and the version count is unchanged.
- **SC-002**: After a cancelled preview and after a simulated stop before commit, the reopened head equals A in 2 of 2
  cases.
- **SC-003**: Accept-then-undo restores A's content hash and canonical event hash in 1 of 1 case, with the lineage A,
  B, undo-of-B recorded; redo gives B exactly.
- **SC-004**: The stale and out-of-scope proposals are refused in 2 of 2 cases with nothing stored.
- **SC-005**: In the imported-idea case, 100% of hook notes are equal to the oracle's reading of the imported file, 0
  new notes lie outside the scope, and 100% of notes pair strictly in the exported file.
- **SC-006**: The imported song and its derived versions are reported study-ineligible in 3 of 3 checks (after import,
  after accept, after undo).

### Evidence

- `core.regen_undo_standalone` output (`regen_undo_check: OK`, one line per scenario with the compared hashes) and
  `core.regen_import_oracle` output (`regen import oracle: OK`), saved by the implement step as
  `evidence/regen-undo-ctest.log` in this feature folder.

## Assumptions

- Proposals live in memory for the session; MG-1072 later adds distinctness marking and stored reject-all in the
  candidate store. Nothing in this feature changes the candidate store.
- "Simulated crash" is modelled by dropping the service object without a commit and reopening the same in-memory or
  temporary store, which is the workspace service's existing durability model.
- The synthetic imported file is written by the test itself (owned by construction); no external MIDI is read.
