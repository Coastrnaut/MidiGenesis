# Feature Specification: Undo of a kept candidate never drops a later change without a word (MG-4132)

**Feature Branch**: `fix/mg-4132-4133-candidates`

**Created**: 2026-12-22

**Status**: Draft

**Input**: re-check of MG-3578 (C:/GIT/MidiGenesis-tmp/rechecks/MG-3578.md, G1). Undo of an applied candidate puts the
whole version from before Apply back. Its check looks only at note start, length, pitch and loudness, so a change of
tempo, a controller, an articulation, a section or a lock made after Apply is dropped, and the person reads only
"Apply undone".

## Clarifications

### Session 2026-12-22

- Q: What counts as "the song differs" for Undo and the check before Apply? → A: everything stored in the song except
  its id counter (the number used for the next new note or track id), which changes when ids are handed out and is not
  content (lead default, reversible).
- Q: Which words does the reason use when several kinds differ? → A: every kind that differs, in the fixed FR-002
  order, joined by commas, for example "the song changed after Apply (tempo or metre, controllers); nothing was changed".
- Q: Where does the command line show the refusal, since no command applies or undoes a kept candidate? → A: no new
  command is added (a new public command would need its own id). The command line shows the same rule where it keeps
  candidates (`studio chart patch`, the rule shared with MG-4133); the Undo refusal itself is shown in the Kept
  candidates tab. Reported to the lead as an open point.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Undo refuses when the song changed after Apply (Priority: P1)

A person applies a kept candidate, then changes something that is not a note (the tempo, a controller curve, a note's
articulation, a section, or a lock) and presses Undo in the Kept candidates tab. Undo is refused, the reason names what
changed, and the song keeps every change.

**Why this priority**: today the later change is lost without a word; this is lost work.

**Independent Test**: one test per kind of change (tempo, controller, articulation, section, lock) through the Kept
candidates tab: Undo is refused with `candidate.stale`, the reason names the kind, and the song's current version is
the one before Undo.

**Acceptance Scenarios**:

1. **Given** an applied candidate and a later tempo change, **When** the person presses Undo, **Then** it is refused with
   `candidate.stale`, the reason says "tempo", and the song is unchanged.
2. **Given** the same with a controller, articulation, section or lock change, **When** the person presses Undo,
   **Then** the same, the reason naming that kind.
3. **Given** an applied candidate and no later change, **When** the person presses Undo, **Then** the song is back at the
   version before Apply, as today.

### User Story 2 - Apply uses the same rule (Priority: P2)

A person asks to apply a kept candidate whose base differs from the current song only in such a field. The check before
Apply refuses it with `candidate.stale` and names what differs.

**Independent Test**: a store holding a candidate whose base differs from the current song only in tempo: the check
before Apply refuses with `candidate.stale` naming tempo.

**Acceptance Scenarios**:

1. **Given** a candidate made on a base, **When** the current song differs from that base only in its tempo (or another
   non-note field) and the person asks to apply, **Then** it is refused with `candidate.stale` naming what differs.

### User Story 3 - Records kept before still work (Priority: P2)

Records saved before this change are read back, applied and undone as before; their stored ids and hashes do not change.

**Independent Test**: a saved record from before the change (fixture) restores, and its id, base hash and result hash
are byte-identical to the stored ones.

**Acceptance Scenarios**:

1. **Given** a record saved before this change, **When** the project is opened, **Then** the record is listed, can be
   applied and undone, and its stored id and hashes are unchanged.

### Edge Cases

- Several kinds changed at once: the reason names each, in a fixed order.
- A later note change: refused as today (the reason says "notes").
- A change that is undone again before Undo (the song is back at the candidate's result): Undo works.
- A later change of the intent constraints, or of the plan, after Apply: refused, named "intent constraints" or "plan"
  (Undo would write the old ones back). Taken back before Undo: Undo works.
- An edit made just before the click and not yet saved: stored first, then judged (FR-007).
- A save refused for another reason (another writer changed the song first, a lock, a read-only song) or failed (a full
  disk), when it runs before one of the actions of FR-007: the action does not run, the tab says which edits were not
  saved and why ("Your latest edits (<labels>) were not saved: <reason>. They are still in the window." and the tab's
  "Nothing was ..."), and the edits stay pending and shown in the window, still on the version they were made on (reader
  round 2-d, lead 2026-12-23). A refusal of the ordinary autosave, with no action, still discards the edit as before;
  keeping it durably is MG-4259.
- Undo of a candidate that was never applied: refused with `candidate.stale` as today ("the song is not at this
  candidate's result").
- A change only to the song's id counter (no content change) is not a change (Clarifications).
- Region locks (the song's stored lock list), track locks, note locks, section locks and chord locks all count as locks.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Undo of an applied candidate MUST be refused with `candidate.stale` when the current song differs from the
  candidate's result in anything (notes, articulation, controllers and bends, tempo or metre, key, sections, chords,
  tracks, locks, song metadata), not only in notes, and also when what Apply wrote besides the song (the plan and the
  intent constraints, which Undo writes back as well) has changed since. The song's copy of its plan text ("mgl.plan")
  is left out of the song comparison, because Apply may remove it (MG-4053) and songs applied by an older build keep
  it; a plan text that differs from both the candidate's and what Apply writes is a change, named "plan".
- **FR-002**: The refusal reason MUST name what differs, from a fixed list of words in a fixed order: notes,
  articulation, controllers, tempo or metre, key, sections, chords, tracks, locks, other, plan, intent constraints; and
  MUST say that nothing was changed.
- **FR-003**: Without a later change, Undo MUST work as today: the song is back at the version before Apply.
- **FR-004**: The check before Apply MUST use the same rule against the candidate's base: a current song that differs
  from the base in any such field is refused with `candidate.stale` naming what differs.
- **FR-005**: Records saved before this change MUST stay usable: they restore, apply and undo, and their stored id,
  base hash and result hash are not recomputed or rewritten.
- **FR-006**: The Kept candidates tab MUST show the refusal with its code and reason. The command line has no Apply or
  Undo of kept candidates; where it keeps candidates (`studio chart patch`) it uses the same whole-song rule.
- **FR-007**: Before any of the person's actions outside the editor writes the song (Apply and Undo in the Kept
  candidates tab, both Applies in the AI verbs tab (the verbs and the brief editor), Approve in the Approvals tab, the
  compare dock, Promote in Run controls and Accept part in Candidate decisions; research.md R8 lists every writer and
  why the others need nothing), the person's pending
  edits MUST be stored first, through one shared step of the studio, so they are judged with the song and never
  written over or thrown away; when they cannot be stored (refused or failed), the action MUST NOT run, the edits MUST
  stay pending in the window, and the tab says what was not saved and why ("... Nothing
  was changed.", or "... Nothing was decided." in the Approvals tab; the AI result stays for a later Apply). Discard and
  Reject write no song and keep pending edits as they are.

### Key Entities

- **Kept candidate**: the stored record (id, base and result hashes of the notes) with its full base and result songs.
- **Change kinds**: the fixed list of FR-002.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For each of the five kinds (tempo, controller, articulation, section, lock), Undo after a later change is
  refused and the song keeps the change (5 of 5).
- **SC-002**: Undo directly after Apply restores the version before Apply (as today).
- **SC-003**: The planted fault "today's note-only comparison" makes the tests fail.
- **SC-004**: A record from before the change restores with the same id and hashes, byte for byte.
- **SC-005**: In the studio window, an edit made just before Undo or Apply (still waiting to be saved) is in the stored
  song afterwards, and the click is refused with its reason (1 of 1 for each button).

## Assumptions

- The full base and result songs are already kept with each candidate (in memory and in the saved record), so no new
  data is needed to compare them.
- The command line has no command that applies or undoes a kept candidate (MG-3590: the command line and MCP keep and
  list records only). FR-006's command-line part is therefore about existing commands only; adding a command-line Undo
  is not part of this feature.
- The Apply step itself is changed by another feature (MG-4146); this feature changes only the check it calls before
  applying, not Apply.
