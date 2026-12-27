# Feature Specification: A damaged kept candidate is named and the rest stay usable

**Feature Branch**: `fix/studio-faults`
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-4186 (part (a) of MG-4145, its AC-3; lead 2026-12-22). "A damaged kept candidate record no longer blocks the whole list: it is named with its number and reason, the others stay usable, nothing is deleted, the damaged one cannot be applied, the same in the Kept candidates tab and on the command line."

## Background (the fault, confirmed at fb5dd0b012)

Reading the kept candidates of a song stops at the first kept record that cannot be read (the record cannot be fetched,
is not JSON, is not a candidate record, or names another id; or its saved scores no longer match it). The whole list then fails: the
Kept candidates tab shows nothing usable and every good candidate of the song is out of reach. No command lists kept
candidates at all, so a person working on the command line cannot see them or the damage.

## Clarifications

### Session 2026-12-22

Autonomous spec-ahead run: documented reversible defaults under the owner's standing authorization (decisions 311 and 323), not owner approvals.

- Q: Where does the tab put a damaged record's row: in kept order among the readable ones, or after them? → A: After the readable (and old read-only) rows, in number order, so the readable rows keep their order and row numbers (FR-003, FR-006).
- Q: Does `midigenesis_ws candidates` exit with a failure code when it finds a damaged record? → A: No: it exits 0 when the list was read and reports the damage in its output; a song that cannot be opened exits as the other read commands do (FR-007).
- Q: Do `validate` and `health` also report damaged kept candidates in this feature? → A: No: their checks and codes stay as they are; history damage there is MG-4050 and the version words are MG-4114.

### Session 2026-12-23

Answers are the independent reader's repair sentences (reader ae11, 2026-12-23).

- Q: Which scenario proves FR-009 (no bytes of the damaged record in the words)? → A: Given a damaged record that holds a planted text, when the tab and the command name it, then the planted text appears in neither (US2).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The good candidates stay usable beside a damaged one (Priority: P1)

A person opens the Kept candidates tab of a song in which one kept record is damaged. The tab lists every readable
candidate as before, and names the damaged one by its number and the reason it cannot be read. The person can preview,
apply, discard and undo the good ones as usual; the damaged one cannot be applied or discarded. Nothing is removed from
the song.

**Why this priority**: today one bad record hides all of the person's kept work.

**Independent Test**: plant one damaged kept record between two good ones in a song; open the tab in the studio window.

**Acceptance Scenarios**:

1. **Given** a song with kept candidates 1 and 3 readable and 2 damaged, **When** the tab opens, **Then** it lists 1 and
   3 and names "kept candidate 2" with its reason code and plain words, and its status line says one kept candidate
   cannot be read.
2. **Given** that tab, **When** the person applies candidate 3, **Then** it is applied as usual (the song changes to its
   result).
3. **Given** the damaged row is selected, **When** the person presses Apply or Discard, **Then** nothing is applied or
   discarded and the status names the damage; the buttons are disabled for that row.
4. **Given** the tab was read, **When** the song's stored records are compared with those before, **Then** every kept
   record, the damaged one included, is still stored (nothing deleted, nothing rewritten).

### User Story 2 - The same on the command line (Priority: P1)

A person runs `midigenesis_ws candidates DIR` (and `--json`). It lists the kept candidates of the branch (main by
default, `--branch B` for another) with their number, id, state, source and tool, and names each damaged one with its
number, reason code and plain words.

**Independent Test**: the same planted song, the command run in process.

**Acceptance Scenarios**:

1. **Given** the planted song, **When** `candidates DIR` runs, **Then** it exits 0, prints the two good candidates and a
   line `damaged: kept candidate 2: <code>: <words>`, and the song is unchanged.
2. **Given** `--json`, **Then** the document has `candidates` (2 entries) and `damaged` (1 entry with `number`, `id`,
   `code`, `reason`).
3. **Given** a song without damage, **Then** `damaged` is an empty array and no damage line is printed.
4. **Given** a damaged record that holds a planted text, **When** the tab and the command name it, **Then** the planted
   text appears in neither.

### Edge Cases

- Every kept record damaged: the list is empty, each is named, and the tab and the command say so; nothing fails.
- A child whose parent record is damaged: if the store refuses to restore the child, it is named as damaged with the
  store's own code; otherwise it is listed as usual. It is never silently dropped.
- A damaged record that was later discarded: a discarded candidate is not listed and is not named as damaged.
- The same id kept again after a damaged copy: the readable copy is listed; the damaged copy is not named twice.
- Reading the store itself fails (not one record): that is still a failure of the whole list, as today.
- Old mg.candidate/1 records: unchanged (listed read-only; an unreadable one is skipped as today).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Reading the kept candidates of a branch MUST NOT fail because one kept record cannot be read or restored;
  each such record MUST be set aside as damaged and the reading MUST go on with the next one.
- **FR-002**: Each damaged record MUST be named by its number (its 1-based position among the branch's kept records, in
  the order they were kept), its candidate id, a reason code and plain words. The codes are those of the failing check:
  the store's own code when the record cannot be fetched, `candidate.record` when it is not a readable candidate record,
  `candidate.altered` when it names another id or no longer matches its saved scores, and the restore's own code for any
  other restore refusal.
- **FR-003**: Every readable candidate MUST be listed and usable exactly as before (preview, apply, discard, undo, keep
  edit); their order and states do not change.
- **FR-004**: Reading MUST NOT delete, rewrite or add any stored record or event; a damaged record stays stored as it is.
- **FR-005**: A damaged candidate MUST NOT be applied or discarded: it is not among the usable candidates, so the
  existing refusal (`candidate.unknown`) holds, and the tab disables Apply and Discard for its row.
- **FR-006**: The Kept candidates tab MUST show each damaged record as its own row (state "damaged", the number, the
  code and the words), after the readable rows in number order, and its status line MUST say how many kept candidates cannot be read.
- **FR-007**: The command `midigenesis_ws candidates DIR [--branch B] [--json]` MUST list the branch's kept candidates
  (number, id, state, source, tool) and the damaged ones (number, id, code, reason), open the song read-only, exit 0 when
  the list was read and exit as the other read commands do when the song cannot be opened.
- **FR-008**: A failure to read the store as a whole (not one record) MUST still fail the reading, with its code.
- **FR-009**: The words shown for a damaged record MUST NOT contain the stored record's bytes (only the code and fixed
  words).

### Key Entities

- **Damaged kept record**: number, candidate id, reason code, plain words. Not stored; found again on every reading.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With 1 damaged record among 3, 2 of 2 readable candidates are listed and usable in the tab and on the
  command line (today 0).
- **SC-002**: 1 of 1 damaged record is named with its number and reason in both places.
- **SC-003**: 0 stored records or events are deleted or changed by reading.
- **SC-004**: 0 damaged candidates can be applied or discarded.
- **SC-005**: Each acceptance scenario has a test on the person's way (studio window or command line) that fails when
  its fault is planted back (the reading stops at the first damaged record; the damaged row can be applied).

## Assumptions

- Only the reading of the kept candidates, the Kept candidates tab and the new command change; how candidates are stored,
  applied, undone and approved is not changed (other agents own it; slot 6 agreed 2026-12-22).
- The ledger's AC-1 says a readable candidate can still be "listened to, compared and applied". The tab offers its preview
  text, Apply, Confirm, Discard and Undo; it has no listening or comparing of its own, and FR-003 asks for everything
  "exactly as before". This feature keeps all of that unchanged and tests applying; listening and comparing are not new
  here (a wording note for the ledger, the lead's to record).
- `validate` and `health` are unchanged here (MG-4050, MG-4114).
- MCP has no kept-candidate list today (candidate.list lists session candidates); adding one is out of scope.
- The child-edit flow (MG-4145 AC-1/AC-2) is separate work.
