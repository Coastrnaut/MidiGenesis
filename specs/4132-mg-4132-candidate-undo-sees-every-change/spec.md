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

### Session 2026-12-23 (after reader Y; decided by the lead)

- Q: Three quick edits, another writer's version, and Undo as the first click: which edits go? → A: only the last one. The
  others stay in the window like every refused edit, and the next Undo takes them out.
- Q: And when the folder refuses the edits for another reason (for example a song that fails its checks)? → A: as before: the
  ordinary save's rule holds. The refused step can be an earlier one, so taking out only the last wouldn't help.
- Q: What happens to a kept edit when Windows logs off or shuts down? → A: nobody is asked then. At the end of the Windows session, and about a quarter of
  a second after a refused or failed save, the unsaved edits are in a file of the song, and the studio offers them at the next open
  (MG-4259, MG-4370). Only an edit from the last moment before a crash can be lost.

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

### User Story 4 - An edit that could not be saved stays until the person decides (Priority: P1)

A person's latest edit can't be saved, because the song was changed elsewhere or the disk is full, and they press a button
that writes the song. The button does nothing, the edit stays in the window, and the words name the edit and the ways out.

**Why this priority**: without it the click, or the next one, throws the edit away or writes over somebody else's version.

**Independent Test**: another writer stores a version under an unsaved edit; then each way of FR-007 is used once, and at the
end Undo.

**Acceptance Scenarios**:

1. **Given** an unsaved edit and a version that another writer stored after it, **When** the person presses Apply, Approve or
   any other button of FR-007, **Then** the button changes nothing, the edit is still shown, the other version is still the
   stored one, and the words name the edit, the reason and the ways out.
2. **Given** scenario 1, **When** the person presses Undo, **Then** the edit is taken out, the other version is shown, and the
   next edit is saved as usual.
3. **Given** a save that failed because the disk is full, **When** the person makes another edit and its save is then refused,
   **Then** both edits are still in the window, in order.
4. **Given** three edits that wait to be saved and a version that another writer stored after them, **When** the person presses
   Undo as the first click, **Then** only the last edit is taken back, the other two are still shown, the words name the one
   that went and the two that are still unsaved, and the next Undo takes those two out.

### Edge Cases

- Several kinds changed at once: the reason names each, in a fixed order.
- A later note change: refused as today (the reason says "notes").
- A change that is undone again before Undo (the song is back at the candidate's result): Undo works.
- A later change of the intent constraints, or of the plan, after Apply: refused, named "intent constraints" or "plan"
  (Undo would write the old ones back). Taken back before Undo: Undo works.
- An edit made just before the click and not yet saved: stored first, then judged (FR-007).
- A save refused for another reason (another writer changed the song first, a lock, a read-only song) or failed (a full
  disk), when it runs because of something the person clicked: the edits stay pending and shown in the window, still on
  the version they were made on, and the words name them ("Your latest edits (<labels>) were not saved: <reason>. They are
  still in the window.", then for a refusal "Undo takes them out; Edit > Save Recovery Copy keeps them in a file.", for a
  failure "Edit > Retry save tries again; Edit > Save Recovery Copy keeps them in a file.", then the tab's "Nothing was
  ..."). FR-007 says until when (reader round 2-d, 2-e and q, lead 2026-12-23).
- A save fails, the person goes on, and the next save is refused, also one that the timer started: the edits of the failed
  save and the later ones all stay, exactly as after a refusal. Until now all of them were dropped without a word.
- An edit made while a save runs that then finds nothing to save: it stays and is saved next (MG-4265, in the same change).
- Undo after a failed save: the edits are saved first, and then one step is undone; when the save fails again, they stay
  and nothing is undone. Undo takes out only edits whose save was refused.
- A selection proposal or a Develop idea proposal that such an edit stops: the words name the edit, and the proposal stays. It
  was made for one version of the song, so it can be accepted later only while that version is still the stored one: when the
  folder refused the edit for its own sake and Undo has taken it out. Once the edit is saved, or when another writer has
  stored a version, the proposal is out of date; accepting it is then refused with the reason, and the person makes a new one.
- The same edits tried again (Retry save, Save, a second click on the action, the ordinary save after a further edit on
  top of them): refused again for as long as the reason lasts, and kept again, all of them in order. A mere read of the
  song's version doesn't try them again.
- Reject, Restore and Keep as alternative while such edits are kept: the decision is recorded, the edits stay, and the
  status bar shows the words above, never that a new version was stored.
- A save on its way when the person clicks: the click waits for its answer, and the words name that edit too.
- Undo as the first click, while edits wait that no save has refused or failed yet: when another writer has stored a version,
  only the last edit is taken back and the others are kept from then on ("Taken back: <last>. Your latest edits (<others>) were
  not saved: <reason>. They are still in the window. Undo takes them out; ..."). When it was the only edit, the newest stored
  version is shown. When the folder refuses for another reason, the waiting edits are taken back as by the ordinary save, and
  a notice names them (MG-3934, amendment 002; edits made while the save ran stay, MG-4265).
- Undo in the window while such edits are kept: they are tried once more; refused again, all of them are taken out, the
  newest stored version is shown and no stored version is undone. "Save failed" goes away, unless something else (a
  checkpoint) failed as well. Putting the song back by hand isn't enough: the refused step is still among the edits.
- Another song imported, composed or opened while such an edit is kept: the song is not replaced, and the words name the
  edit. An imported or composed song never waits as an edit itself: the folder answers before it is shown (MG-3935). File >
  Open asks first since MG-4349.
- Closing the window while such edits are kept: the window asks first (retry, save a recovery copy, close anyway). Only
  "close anyway" drops them. Keeping them beyond that is MG-4259.
- Windows logs off or shuts down, or the program ends without its window being closed by the person, while such
  edits are kept: nobody is asked. The edits are tried once more. At the end of the Windows session, and about a quarter of
  a second after a refused or failed save, the unsaved edits are in a file of the song, and the studio offers them at the next open
  (MG-4259, MG-4370). Only an edit from the last moment before a crash can be lost.
- A refusal of the ordinary save with no click and no kept edits still takes the edit back, as before, and a notice names it
  (MG-3934).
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
  compare dock, Promote in Run controls, Accept part in Candidate decisions, a selection proposal, Develop idea, Approve in
  the composer session, and importing, composing or opening another song; research.md R8 lists every writer and
  why the others need nothing), the person's pending
  edits MUST be stored first, through one shared step of the studio, so they are judged with the song and never
  written over or thrown away; when they cannot be stored (refused or failed), the action MUST NOT run, the edits MUST
  stay pending in the window, and the tab says what was not saved and why ("... Nothing
  was changed.", or "... Nothing was decided." in the Approvals tab; the AI result and a proposal stay for a later Apply). Edits
  whose save was refused or failed MUST stay in the window whatever the person clicks next (Save, Retry save, Discard,
  Reject, Restore, Keep as alternative, Redo, another branch, an earlier version, a copy or an archive of the song, another
  edit) and whatever a later save answers, until they are stored, or the person takes refused edits out with Undo, or the
  person closes the window and answers its question with "close anyway"; they are never written over another
  writer's version. When Undo is the first click after several edits and another writer has stored a version, Undo MUST take
  back only the last edit, MUST keep the others in the same way, and MUST name both in one message. Every such message MUST name
  the edits and the ways out that apply (Undo for a refusal, Retry save for a
  failure, a recovery copy for both), and "Save failed" MUST go away when the
  edits are stored or gone. Discard and Reject write no song and keep pending edits as they are. This requirement doesn't cover
  the end of a Windows session or a crash, where nobody is asked. At the end of the Windows session, and about a quarter of
  a second after a refused or failed save, the unsaved edits are in a file of the song, and the studio offers them at the next open
  (MG-4259, MG-4370). Only an edit from the last moment before a crash can be lost.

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
- **SC-006**: With an edit whose save is really refused, each way of FR-007 leaves the edit in the window and the other
  writer's version as the stored one (1 of 1 for each way), and one Undo leads back to a song that saves again (1 of 1).
- **SC-007**: After a failed save, one more edit and then a refused save, 0 edits are lost: on this thread and on the
  writer thread, for a save that a click started and one that the timer started (4 of 4), and once in the studio window.
- **SC-008**: With three waiting edits and another writer's version, the first Undo takes back exactly 1 edit and the other 2
  are still shown, on this thread and on the writer thread (2 of 2), and once in the studio window; no version is written.

## Assumptions

- The full base and result songs are already kept with each candidate (in memory and in the saved record), so no new
  data is needed to compare them.
- The command line has no command that applies or undoes a kept candidate (MG-3590: the command line and MCP keep and
  list records only). FR-006's command-line part is therefore about existing commands only; adding a command-line Undo
  is not part of this feature.
- The Apply step itself is changed by another feature (MG-4146); this feature changes only the check it calls before
  applying, not Apply.
