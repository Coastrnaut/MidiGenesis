# Feature Specification: Edit-op and lock commands

**Feature Branch**: `feat/mg-690-branch-commands` (slot-2 group branch: MG-690, MG-686, MG-689, MG-670, MG-694)

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-689 (R6-067) Edit-op and lock commands. Why: theme T15 (Scriptable studio CLI for experiments); informs paper reasons C07-R1, C07-R3, C07-R4, C05-R2 (inventory.md; moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. What must be true when done: Behaviour: note-level edits and locks are scriptable with the commit-time checks the paper describes (C07-R1, C07-R3, C07-R4) and bounded patches fail visibly (C05-R2). Basis: Yang et al. 2024, arXiv:2405.15793 (an edit command that validates and rejects bad edits immediately). Acceptance scenarios: Each op type changes only its target notes (checked by diff); an op touching a locked unit exits 7 with the lock named and no change; a stale base exits 7; the same op file gives the same revision as the studio edit path on the fixture (checked by the R6-071 golden test); tests named here pass. Failure that must be detectable: An op changes a note outside its target, a locked unit changes, or a stale edit commits. Any of these means not done."

## Clarifications

### Session 2026-12-05

- Q: Where does the command live? → A: `midigenesis_ws studio <group> <verb>`; logic in the Qt-free studio command library, persistent store injected by the `midigenesis_ws` studio host; `midigenesis` itself stays core-only. (FR-001.)
- Q: Dry run? → A: `--dry-run` runs the command against a copy of the song (in memory, or the R6-061 scratch copy of the project on the persistent host) and prints the proposed result and content hash; nothing is persisted and the exit code is the one the real run would give. (FR-010; US1 sc. 7.)
- Q: Op format? → A: JSON array per `docs/cli/schema/edit-ops.schema.json`; note ids from `studio snapshot`. (FR-002.)
- Q: More than 512 ops? → A: Refused with exit 5 and the bound named; split across commits. (FR-002; US1 sc. 6.)
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD. (FR-012.)

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Apply note edit operations from a file (Priority: P1)

An experiment runner (or a person or agent at the command line) holds a song workspace and a JSON file of note edit
operations that name notes by their ids (as `studio snapshot` prints them). They want the operations applied as the
song's next version through `midigenesis_ws studio edit apply`, with the same checks the piano roll applies to a
gesture and the same commit-time checks (base revision, locks) the studio applies, and to learn exactly which notes
changed.

**Why this priority**: the edit experiments (C07-R1, C07-R3, C07-R4, C05-R2) drive note edits headless; without a
checked, atomic edit command they cannot run.

**Independent Test**: on a fixture song, apply one op file per op type and compare the stored version with the head
note by note: only the target notes differ; apply the same op file through the studio's own edit path on an
identical copy and compare the stored versions.

**Acceptance Scenarios**:

1. **Given** a fixture song and an op file with one op of each type (add, remove, modify, move, quantize, transpose),
   **When** `studio edit apply --ops FILE --base-revision <head> --project DIR --json` runs, **Then** it exits 0, the
   branch has exactly one new version, and `result.changed` lists the added, removed and modified note ids, which are
   exactly the notes that differ between the head and the new version.
2. **Given** an op file per op type, **When** each is applied to a fresh copy, **Then** only that op's target notes
   differ (an add adds exactly its notes; no other note changes).
3. **Given** an op that targets a note on a locked track, a locked note, or a note inside a locked section or region
   lock, **When** the runner applies it, **Then** it exits 7 (`ws.service.locked`), the message names the lock, and
   the workspace is unchanged.
4. **Given** a `--base-revision` that is no longer the head, **When** the runner applies an op file, **Then** it exits
   7 (`ws.service.stale`) and the workspace is unchanged; without `--base-revision` and without `--dry-run` it exits 2
   (`studio.usage.base_revision`).
5. **Given** an op file, **When** it is applied with the CLI on one copy and through the studio's edit path (the same
   piano-roll edits committed as one gesture by the person) on an identical copy, **Then** both versions have the same
   content hash and score hash.
6. **Given** an op file with more than 512 ops, **When** the runner applies it, **Then** it exits 5
   (`studio.validation.ops`) naming the bound 512, and nothing is written.
7. **Given** `--dry-run`, **When** the runner applies an op file, **Then** it exits 0 with the would-be content hash
   and changed ids, and nothing is written.

---

### User Story 2 - Add, remove and list locks (Priority: P2)

A runner wants to lock or unlock a track, a section, a bar region, notes or a chord of the song from the command line
(the same lock records the studio shows), and to list the song's locks.

**Why this priority**: lock experiments need locks set up headless before the edits that must be refused.

**Independent Test**: add each lock kind on a fixture, list it, remove it, and check the versions and refusals.

**Acceptance Scenarios**:

1. **Given** a fixture song, **When** `studio lock add --kind track|section|region|note|chord ...
   --base-revision <head>` runs, **Then** it exits 0, the new version has operation `lock_change`, and `studio lock
   list` shows the lock.
2. **Given** a locked unit, **When** `studio lock remove ...` runs without `--allow-lock-override`, **Then** it exits 7
   (`ws.service.lock_override_required`) and the lock stays; with `--allow-lock-override` it exits 0 and the lock is
   gone.
3. **Given** a lock that does not exist or a unit that is not there (unknown track, section, note, chord or region id),
   **When** the runner adds or removes it, **Then** it exits 5 (`studio.validation.lock`, the unit or lock named),
   and nothing is written; adding a lock that is already set exits 5 the same way.
4. **Given** a song with locks, **When** `studio lock list` runs, **Then** it exits 0 and lists locked tracks (id,
   name), sections (label, start bar, bars), notes (ids), chords (index, symbol) and region locks (id, ticks, tracks,
   kinds, reason, readable text).

### Edge Cases

- An empty op file (`[]`): exit 5 (`studio.validation.ops`, nothing to apply).
- An op file that is not JSON: exit 4 (`studio.parse.ops`); larger than 1 MiB: exit 2 (`studio.usage.ops`); missing or
  unreadable: exit 3 (`studio.io.ops`).
- An op with an unknown field or a value out of bounds (pitch 0..127, velocity 1..127, duration >= 1, start >= 0):
  exit 5 with the op index and field.
- An op naming a note that does not exist: exit 5 (`studio.validation.ops`, the note id named).
- A later op in the file may target notes changed by an earlier op; ops apply in file order to one working copy and
  the whole file is one commit (all or nothing).
- An op that changes nothing (for example a move by 0): exit 5 (the piano roll refuses no-op edits).
- `lock list --revision` with a malformed revision id: exit 2 (`ws.service.revision`).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio command family MUST offer `edit apply`, `lock add`, `lock remove` and `lock list`.
- **FR-002**: `edit apply` MUST read operations from `--ops FILE`: a JSON array (schema
  `docs/cli/schema/edit-ops.schema.json`) of at most 512 ops, each one of `add`, `remove`, `modify` (pitch, start,
  duration, velocity of one note), `move` (tick and pitch deltas), `quantize` (grid division, strength, ends) and
  `transpose` (semitones), naming notes by id.
- **FR-003**: Each op MUST be checked and applied with the piano roll's own edit rules (target note ids, owning track,
  track and note locks, value ranges, no-op refusal) in file order on one working copy; the result MUST be committed as
  one atomic version by the person against `--base-revision` (required unless `--dry-run`), with the service's lock
  and stale-revision checks.
- **FR-004**: An op touching a locked unit (track, section, bar region, note, chord) MUST be refused with exit 7, the
  lock named, nothing written.
- **FR-005**: `edit apply` MUST return the changed note ids (`added`, `removed`, `modified`) and the version's revision,
  token, content hash and score hash; a note counts as modified when any of its fields differs.
- **FR-006**: The same op file MUST give the same version (content hash and score hash) as the studio edit path (the
  same piano-roll edits committed as one gesture through the studio's document bridge) on an identical song.
- **FR-007**: `lock add` and `lock remove` MUST cover track (`--track ID`), section (`--section LABEL`), bar region
  (`--start-bar A --end-bar B [--tracks IDS] --reason TEXT`; removal by `--lock ID`), note (`--notes IDS`) and chord
  (`--chord INDEX`) locks, store them as the same records the studio shows, and commit each as one `lock_change`
  version against `--base-revision` (required unless `--dry-run`).
- **FR-008**: Removing a lock from the command line MUST need `--allow-lock-override` (exit 7
  `ws.service.lock_override_required` otherwise), as for every non-interactive command.
- **FR-009**: `lock list` MUST report every lock of the head or `--revision`.
- **FR-010**: Every command MUST honour `--dry-run` (nothing persisted; same exit code as the real run) and MUST be
  listed in the machine-readable catalog with parameter and output schemas, side effect and an example.
- **FR-011**: Errors MUST use only the existing exit-code table (0-10); no new exit code. The commands report no
  verdict (`result.outcome` is not used).
- **FR-012**: The commands MUST work offline only: no provider, no network, no spend; outputs contain no credentials
  and no directory paths (file names only).
- **FR-013**: Every refusal (usage, I/O, parse, validation, stale, lock) MUST leave the workspace unchanged.

### Key Entities

- **Op file**: JSON array of edit operations (at most 512), identified in outputs by file name and sha256.
- **Edit operation**: `op` plus its fields; addresses notes by id and tracks by id.
- **Lock**: a locked track, section, note or chord flag, or a region lock (id, tick range, tracks, kinds, reason).
- **Changed ids**: the ids of added, removed and modified notes of one apply.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For 100% of the op types (6), a single-op apply changes exactly its target notes (diff of head and new
  version).
- **SC-002**: 100% of the lock refusal cases (track, note, section, region, chord) and the stale and missing base cases
  exit with their documented code and write nothing.
- **SC-003**: For the mixed op file on the fixture, the CLI version equals the studio edit path version (content hash
  and score hash).
- **SC-004**: The named tests `core.r6_studio_edit_ops`, `core.r6_studio_locks` and `cli.r6_studio_edit` pass.

## Assumptions

- The person is the author of edits and locks made through the CLI host (non-interactive person); locks made here are
  the same records the studio shows.
- The R6-004 frozen songs are the fixture source for the cli test; the core tests use small deterministic songs.
- Out of scope: controller and pitch-bend lane edits, MCP tools for these commands, provider calls.
