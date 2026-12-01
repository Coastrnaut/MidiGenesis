# Feature Specification: MG-431 Piano roll integration gate

**Feature Branch**: `worktree-agent-a63a7935fad8c7b7e` (spec directory `431-mg-431-piano-roll-integration-gate`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-431 Piano roll integration gate: Edit, compare, audition and recover seven layered tracks across 160 bars. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Stable colors, correct locks, keyboard access, exact revision history and native rendering evidence. Preserve existing functionality and approved Round 3 decisions."

**Context**: MG-407..MG-430 built the layered piano roll piece by piece. This gate proves the pieces work together on a
realistic song: seven tracks across 160 bars, edited in the roll through the durable workspace (MG-327 document
bridge), compared with a proposal (MG-427), auditioned through the shared transport (MG-421/MG-520), and recovered by
reopening the workspace. It checks the cross-cutting promises: track colours follow stable track IDs, locks are never
bypassed, every edit is reachable by keyboard, the revision history is exact, and the roll renders natively. The gate
does not wire the roll into the main window (shell phase MG-392..MG-406).

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults, not owner approvals. Owner blocker: the interactive native visual and interaction smoke (a person looking at and using the roll) is owner-pending; this run records an agent-made native capture only.

- Q: What does "exact revision history" mean for undo in the workspace? → A: Every committed gesture and every undo/redo appends exactly one version (MG-327: undo appends a version, it does not rewrite history); the token sequence grows by exactly one per committed step, a refused or empty gesture adds none, and reopening reproduces the last token and the song bytes.
- Q: How large is the fixture? → A: 7 tracks over 160 bars of the MG-430 generator with 7,000 notes (fast enough for CTest), plus a 3/4 meter change at bar 81, one locked track and a few locked notes; deterministic seed.
- Q: Which lock-violating paths are attempted? → A: Mouse drag move, keyboard nudge, keyboard delete, velocity edit, paste into the locked track, multi-track bulk edit including the locked track, and approval of a proposal that alters a locked note (at least 6 paths).
- Q: How is the native rendering evidence produced? → A: The same test executable, run once by the agent on the native Windows platform plugin with MIDIGENESIS_GATE_CAPTURE set to a path, saves a grab of the roll (with a proposal preview and the playhead) as PNG under .autonomy/evidence/MG-431/; CTest runs it offscreen without writing files.
- Q: How is "stable colours" checked? → A: The roll's draw list after reorder and hide steps is inspected: every drawn note rectangle's fill/stroke colour equals the palette colour of its track ID computed before any change.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Edit seven tracks and recover them (Priority: P1)

The musician opens a 7-track, 160-bar song in a workspace, makes a sequence of edits in the roll (move, resize,
velocity, create, delete, paste) on several tracks, closes, reopens the workspace and finds exactly the same song and
the same revision sequence; undo walks back one edit at a time.

**Why this priority**: Durable editing is the core promise ("exact revision history").

**Independent Test**: After N roll edits, the workspace holds N new revisions (one per gesture), reopening yields a
byte-identical song and the same revision token, and N undos restore the original song exactly.

---

### User Story 2 - Locks hold everywhere (Priority: P1)

Locked tracks and locked notes cannot be changed by any roll path (mouse, keyboard, paste, multi-track bulk edit,
proposal approval); refusals name the lock.

**Why this priority**: Acceptance "correct locks".

**Independent Test**: Every edit path is attempted against locked material; the song bytes of locked material are
unchanged and each attempt yields a refusal code.

---

### User Story 3 - Compare and audition (Priority: P2)

The musician previews a proposal over the roll (read-only), auditions a drum lane and a pitched key through the shared
transport, then approves the proposal through the workspace; a stale proposal (song changed in between) is refused.

**Why this priority**: The roll's role in the compare/audition loop.

**Independent Test**: The preview leaves the song unchanged; audition starts and stops through the transport with the
active track's channel; approval with the current base creates one revision; approval against an old base is refused.

---

### User Story 4 - Stable colours, keyboard access, native rendering (Priority: P2)

Track colours depend on track IDs, not order: reordering or hiding tracks never changes a track's colour. The full
edit sequence can be done with the keyboard only. The roll renders on the native Windows platform and a real capture
is kept as evidence.

**Why this priority**: Acceptance "stable colors, keyboard access, native rendering evidence".

**Independent Test**: Colours before/after reordering are equal per track ID; a keyboard-only script performs select,
nudge, resize, velocity and create edits; a native run grabs the roll to a PNG and checks it is non-trivial.

### Edge Cases

- Reopen while another instance holds the workspace lock: read-only (existing MG-325 behaviour), not part of this gate.
- Empty tracks among the seven: still listed and coloured.
- 160 bars with a meter change: grid and positions stay exact.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The gate MUST use a deterministic 7-track, 160-bar fixture with at least one meter change, one locked track and locked notes.
- **FR-002**: Roll edits MUST go through the workspace-attached document: exactly one version per committed gesture or undo/redo step and none for refused or empty gestures; the token and song bytes MUST be identical after reopening.
- **FR-003**: Undo MUST restore the song content byte-identically step by step (each undo appending one version).
- **FR-004**: Every roll edit path MUST refuse changes to locked tracks and locked notes, with a refusal code; locked material MUST be byte-identical afterwards.
- **FR-005**: Proposal preview MUST NOT change the song; approval MUST use the base token and be refused when stale.
- **FR-006**: Audition from the roll's strip MUST start and stop through the shared transport on the active track's channel.
- **FR-007**: Track colours MUST be equal per track ID before and after reordering and hiding.
- **FR-008**: The edit sequence MUST be achievable with the keyboard only.
- **FR-009**: A native-platform run MUST capture the roll to an image file kept as evidence (actual capture, labelled with platform and host).

### Non-functional Requirements

- **NFR-001**: No network; workspace files live in a temporary directory.
- **NFR-002**: The gate runs in CTest on the offscreen platform; the native capture is a separate manual/agent run recorded as evidence.

### Non-goals

- Main window integration, arrangement view, human usability evaluation, real audio-device listening.

### Error states

- ws.service.locked / pianoroll.track_locked / pianoroll.note_locked refusals; ws.service.stale for stale approval.

### Data ownership

- The workspace owns the song and revisions; the roll owns view state only.

### Key Entities

- **Gate fixture**: 7 tracks, 160 bars, locks, meter change.
- **Revision trail**: tokens before/after each edit and after reopening.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the scripted edits produce exactly one revision each; reopened tokens and song bytes match 100%.
- **SC-002**: 0 changes to locked material across all attempted lock-violating paths (at least 6 paths).
- **SC-003**: 7 of 7 track colours unchanged after reorder/hide.
- **SC-004**: The keyboard-only script completes all edit kinds with 0 mouse events.
- **SC-005**: One native capture PNG exists with recorded platform, host and roll size; owner visual/interaction smoke remains owner-pending.

## Assumptions

- Uses MG-327 StudioDocument::attachWorkspace and MG-421..MG-430 roll features; no new sources needed beyond the phase's (none added).
