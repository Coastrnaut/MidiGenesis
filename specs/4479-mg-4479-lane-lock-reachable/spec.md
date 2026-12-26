# Feature Specification: A lane can be locked by its name or id

**Feature Branch**: `feat/mg-4479-4635-lock-ref-write-order`

**Created**: 2026-12-25

**Status**: Draft

**Input**: User description: "MG-4479. A lane can be locked by its name or id. Fault: `studio lock add --kind track --track "2nd Guitar"` locks the track whose id is 2, because the id reader takes the leading number and drops the rest; the same reader serves --tracks and --notes; exit code 0, the answer names the wrong track. Stage 1 (now): text after a number is refused at once, everywhere the id reader is used, through MG-4870's reader (no second reader). Stage 2: a --track reference that is not a number is a lane reference by the lane rules (one track's name, or id:N). Source: research JPEND QQ.md, section MG-4479."

## Background

A person can lock a track today with `studio lock add --kind track --track ID` and with Lock track in the inspector. A track
cannot be named on the command line: the text is read as a number, and only its leading digits count. `--track "2nd Guitar"`
becomes 2 and locks the track whose id is 2, whatever its name; `--track "808 Bass"` becomes 808 and is refused as "no track
808". The answer names the track that was locked and the exit code is 0, so a script or a person may miss it. The same
reader serves `--tracks` (region locks) and `--notes` (note locks). The wrong part is protected and the right one stays open
(research JPEND QQ.md, MG-4479, severity high).

The lane rules (MG-3580, MG-3583) already resolve a reference to one track by its name or as `id:N`, and already offer a
lock by reference, but nothing in the product uses that lock. MG-4418 must decide "wire or remove" for it; this feature is
the answer "wire".

MG-4870 (on its own branch, joining first) replaces the id reader with one that reads the whole text or refuses it, for
`--track`, `--tracks` and `--notes`. This feature uses that reader and writes no second one.

## Clarifications

### Session 2026-12-25

- Q: Do stage 1 (refuse) and stage 2 (names and id:N) both belong to this feature, and in which order do they join? → A: Both belong to MG-4479. Stage 1 is built and joins first (the lead: "refuse text after a number at once ... names can follow later"); stage 2 follows on the same branch. MG-4479 is recorded as passed only when both are green in one gate, because AC-1 needs stage 2.
- Q: Are `+2`, `2.0` and ` 2 ` (with blanks) ids, or are they names? → A: They are the id 2, by MG-4870's whole-number rule (contract point 3); this feature adds no rule of its own, so the same text means the same thing in every option.
- Q: Is a name matched exactly, or with case and blanks folded? → A: Exactly, as the lane rules match today: "horn" does not name "Horn", and blanks inside or around a name count. A refusal for an unknown name repeats the text as typed so the person sees the difference.
- Q: Which exit code and message code does a refused name get? → A: Exit 5 with `studio.validation.lock`, the same as every other refused lock selector, and the lane rules' sentence (`lane.ambiguous` or `lane.unknown`) is the message text, followed by "; nothing was written".
- Q: Does the studio window, the inspector or an MCP tool change? → A: No. Only `studio lock add` and `studio lock remove` on the command line change; the window and the MCP tools keep their paths and texts.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Text after a number is never read as the number (Priority: P1)

A person types a track name where an id is expected. Today the leading digits are taken as the id and another track is
locked. After this story the command refuses the text, names the option and the text as typed, and changes nothing.

**Why this priority**: today the wrong track is protected and the intended one stays open, without a failing exit code.
Refusing is the smallest change that stops it, and it comes first even before names can be used.

**Independent Test**: through the real program, on a song with tracks of ids 1 Drums, 2 Bass and 3 "2nd Guitar", run
`studio lock add --kind track --track "2nd Guitar"` and check the exit code, the message and that no track is locked and
no new version is made.

**Acceptance Scenarios**:

1. **Given** a song with tracks 1 Drums, 2 Bass and 3 "2nd Guitar", none locked, **When** the person runs
   `studio lock add --kind track --track "2nd Guitar"` before stage 2, **Then** the command exits 5 with
   `studio.validation.lock`, the message names `--track` and the text `2nd Guitar` and says nothing was written, no track is
   locked and the song has no new version. [planted: today's number reader, which locks Bass]
2. **Given** the same song, **When** `--tracks "1,2x"` is given to a region lock or `--notes "5,-1"` to a note lock,
   **Then** the list is refused in the same way, naming its option and the item `2x` or `-1`, and nothing is locked.
3. **Given** the same song, **When** the person runs `studio lock add --kind track --track 2`, **Then** the answer, the
   exit code and the stored song are byte for byte as before this feature. [AC-3]

---

### User Story 2 - A track is locked by its name or by id:N (Priority: P2)

A person locks or unlocks a track by the name they see, or by `id:N` when two tracks share a name.

**Why this priority**: it is what the person wanted when typing a name; it needs stage 1 first so that no name can be
mistaken for a number.

**Independent Test**: through the real program, lock "2nd Guitar" by name and check that only track 3 is locked and that a
later change of its notes is refused naming it; then, on a song with two tracks named "Horn" (ids 31 and 32), check that
the name is refused with both ids and that `id:32` locks only 32.

**Acceptance Scenarios**:

1. **Given** tracks 1 Drums, 2 Bass and 3 "2nd Guitar", **When** the person runs
   `studio lock add --kind track --track "2nd Guitar"`, **Then** track 3 alone is locked, the answer names it, and a later
   `studio edit apply` that changes a note of track 3 is refused naming that track. [AC-1; planted: today's number reader,
   which locks Bass]
2. **Given** two tracks named "Horn" with ids 31 and 32, **When** the person runs `--track Horn`, **Then** nothing changes,
   the exit code is 5, and the message names both ids and asks for `id:<n>`; **When** the person runs `--track id:32`,
   **Then** only track 32 is locked. [AC-2; planted: the first track with the name is taken]
3. **Given** a track named "808" whose id is 5 and no track with id 808, **When** the person runs `--track 808`, **Then** the
   text is read as the id 808, as in scripts of today, and refused as "no track 808"; `--track id:5` reaches the track.
4. **Given** a locked track 3, **When** the person runs `studio lock add --kind track --track "2nd Guitar"` again, **Then**
   it is refused as already locked, as for a lock by id today. **When** the person runs `studio lock remove` for it by
   name, **Then** the unlock needs `--allow-lock-override` exactly as an unlock by id does.
5. **Given** a name that no track has, **When** the person locks it, **Then** nothing changes, the exit code is 5 and the
   message says no track has that name.

### Edge Cases

- A reference of digits only is always an id, even when a track has that text as its name (scenario 2.3); the name is then
  reached with `id:N`.
- What counts as "a number" is the rule of MG-4870's reader (its contract numbers-and-names.md, point 3: digits with blanks
  around them, a plus sign or `.0` after them). This feature adds no second rule. Text that reader refuses is refused in
  stage 1 and, for `--track` only, looked up as a lane reference in stage 2.
- An empty name, a name made only of blanks, and a name longer than the limit are refused before the song is opened.
- A track literally named `id:5` is found by its name first (the lane rules try a name before `id:N`); the track with id 5
  is then reached by its own name.
- A lock by name keeps the stale-revision check of today: `--base-revision` older than the head is refused as before.
- `--tracks` and `--notes` stay lists of ids; names are not accepted there (this feature does not widen them).
- A track whose id is held twice or is 0 cannot be reached by `id:N`; the lane rules already refuse it, and the message says so.
- The inspector's Lock track, the studio window and the MCP lock tools are unchanged.
- `+2`, `2.0` and ` 2 ` are the id 2 (MG-4870's rule); `horn` does not name a track called `Horn`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio lock add` and `studio lock remove` MUST read `--track`, `--tracks` and `--notes` through MG-4870's
  whole-text id reader; text that is not a whole id (for example `2nd Guitar`, `2x`, `-1`) MUST never be read as a number.
- **FR-002**: In stage 1 such text MUST be refused before the song changes: exit 5, code `studio.validation.lock`, a message
  that names the option and the text as typed and ends with "nothing was written"; no lock flag changes and no version is made.
- **FR-003**: In stage 2, `--track REF` whose text is not a whole id MUST be resolved by the lane rules: the one track with
  exactly that name (no folding of case or blanks), or `id:N`. A name that two or more tracks share MUST change nothing, exit 5 and list every matching id with
  "name it as id:<n>". A name that no track has MUST change nothing and exit 5. Both refusals use `studio.validation.lock` with the lane rules'
  sentence followed by "; nothing was written".
- **FR-004**: A lock or unlock by reference MUST go through the lane lock of MG-3583, so the lock follows the track's stable
  id through edits, reordering, save and reopen; the lead records in MG-4418's ledger notes that MG-3583's lane lock is wired by MG-4479 (this feature writes no ledger).
- **FR-005**: Locking a locked track and unlocking an unlocked one MUST still be refused as "already locked" / "already
  unlocked", by name as by id; unlocking from the command line MUST still need `--allow-lock-override`.
- **FR-006**: The length limit of `--track` MUST rise from 32 to 256 characters (as the option schema counts them), so that
  a track name fits; `--tracks` and `--notes` keep their limits.
- **FR-007**: A digits-only `--track` MUST give the same answer, exit code and stored song, byte for byte, as before.
- **FR-008**: The lock answer MUST name the track as the lane rules label it: its name, followed by its id when the name is
  empty or shared.
- **FR-009**: Each acceptance scenario MUST be tested through the real program, and each planted fault (today's number
  reader; the first track with a shared name taken) MUST be shown failing its test and passing again after the plant is removed.

### Key Entities

- **Lane reference**: the text a person gives to name one track: a track's name, or `id:N`.
- **Track id**: the stable number of a track, separate from its name; a digits-only `--track` is a track id.
- **Lock flag**: the lock of one track; set and cleared through the lane lock.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of the tested texts with something after a number (`2nd Guitar`, `808 Bass`, `2x`, `-1`), no track is
  locked or unlocked by the leading number, on `--track`, `--tracks` and `--notes`.
- **SC-002**: After stage 2, a person locks a track by the name shown in one command, and the lock holds against a later
  note change in 100% of the tested cases.
- **SC-003**: For a shared name, the refusal lists every matching id in 100% of the tested cases, and `id:N` locks exactly one track.
- **SC-004**: Every digits-only command of the existing lock tests gives byte-identical answers and songs.
- **SC-005**: Both planted faults turn their tests red with their own failure, and green again after revert.

## Assumptions

- Stage 1 joins first and stage 2 after it on this branch; MG-4479 is recorded only when both are green in one gate.
- MG-4870's branch (feat/mg-4868-4870-files-true) joins first; this feature merges it before it is built. Until then this
  branch holds the spec only.
- Exit 5 with `studio.validation.lock` is the usage code of `studio lock` for its selectors (MG-4870 contract, point 2).
- The inspector and the MCP tools keep their own paths; only the command line changes.
- The new sentences people see (the refusal of a shared or unknown name on the command line) are owner wording and are
  marked as such in converge.md.
