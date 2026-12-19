# Feature Specification: A library export batch says how many songs were refused, interrupted, ambiguous and completed

**Feature Branch**: `feat/w1-g004-evidence` (ledger id MG-1511)

**Created**: 2026-12-18

**Status**: Draft

**Input**: User description: "MG-1511 AC-3: A committed library export batch reports how many songs were refused,
interrupted, ambiguous and completed, with hashes for the completed ones. Test backlog.cap_0169.ac03_export_batch_counts
[fail: Only a total is reported.]"

## Background

A factory batch leaves one song folder per song. Each song folder holds the song's record (`record.json`) and its
append-only event log (`events.jsonl`), beside the song's files (MG-3659). Some songs end with a MIDI file, some were
refused, some stopped part way and some cannot be told apart from a send that may have reached the provider. Today a
musician who wants the finished songs in one library folder copies them by hand and knows only how many files landed.
Nothing says how many songs were left out, or why.

## Clarifications

### Session 2026-12-18

Autonomous defaults (reversible decisions, nobody was asked).

- Q: Is a held song refused or interrupted? → A: Refused (reason `held`): a person or a check decided not to deliver it.
- Q: Is a send with no result interrupted or ambiguous? → A: Ambiguous (`uncertain_send`): it may have reached the provider
  (MG-3675 never calls it failed), so nobody can say it did not happen.
- Q: Does a replied but not yet delivered song count as completed? → A: Yes, when its recorded MIDI file is on disk
  unchanged; the reason (`replied` or `delivered`) tells them apart.
- Q: What does "committed" mean? → A: The batch folder appears under its final name only after every file and the report
  are written and checked (a rename); a failed export leaves no batch under that name.
- Q: May an export overwrite or add to an existing batch? → A: No. A taken name is refused; each export is a new batch.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Export a batch and read its counts (Priority: P1)

A musician points the experiment runner at the song folders of a factory batch and a library folder. The runner writes
one new batch into the library: the completed songs' MIDI files and a batch report. The report gives the number of
songs in each of four classes (completed, refused, interrupted, ambiguous), the reason of each song's class and the
sha256 of every completed song's MIDI file.

**Why this priority**: it is the whole feature.

**Independent Test**: CTest `backlog.cap_0169.ac03_export_batch_counts`.

**Acceptance Scenarios**:

1. **Given** five planted song folders (one delivered with a MIDI file, one held, one whose send never had a result, one
   whose result failed, one never sent), **When** the musician exports them, **Then** the batch report says completed 1,
   refused 1, ambiguous 1, interrupted 2, total 5, and lists the completed song's MIDI sha256, which equals the sha256
   of the copied file.
2. **Given** the same export, **When** the musician reads the batch folder, **Then** it holds exactly the completed songs'
   MIDI files and the report, and the four counts add up to the number of songs given.
3. **Given** a library that already holds a batch of the same name, **When** the musician exports again with that name,
   **Then** the export is refused and the existing batch is unchanged.

### Edge Cases

- A song folder with no readable record: ambiguous (reason `record_unreadable`), never completed.
- A record whose event chain is broken or whose files differ from the log: ambiguous (reason `record_broken`).
- A replied song whose MIDI step was never recorded: interrupted (reason `no_midi`).
- A recorded MIDI file whose bytes on disk differ from the recorded sha256: ambiguous (reason `midi_changed`).
- No song folder given, or a folder given twice: refused as a usage error; nothing is written.
- The library folder does not exist: it is created.
- A failure while writing: no batch folder appears under its final name (the batch is committed only once complete).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The runner MUST offer `mg_evidence library-export` taking song folders (`--song DIR`, repeatable, or
  `--songs PARENT` for every direct sub-folder of PARENT that holds a `record.json`), a library folder (`--out LIB`) and
  an optional batch name (`--batch NAME`, default `batch-<UTC time>`). Rows follow the `--song` order given, or the
  sub-folder names of PARENT in byte order. With `--songs`, a sub-folder without `record.json` is not a song and is
  skipped; a folder named with `--song` that has no readable record is a song, classed ambiguous `record_unreadable`.
  Two songs with the same folder name are refused as a usage error (their exported file names would clash).
- **FR-002**: Every song MUST land in exactly one class with one reason code, by these rules, first match wins:
  1. record unreadable → ambiguous `record_unreadable`; record chain or file problems → ambiguous `record_broken`;
  2. state `held` → refused `held`; the last result outcome `refused` → refused `provider_refused`;
  3. state `uncertain` (an uncertain outcome, or a send with no result) → ambiguous `uncertain_send`;
  4. state `planned` (never sent) → interrupted `not_sent`; state `failed` (failed or timed out) → interrupted
     `failed_<outcome>`;
  5. state `replied` or `delivered` without a recorded MIDI step → interrupted `no_midi`; with a recorded MIDI file whose
     bytes differ from the record → ambiguous `midi_changed`; else completed `delivered` or `replied`.
- **FR-003**: Completed songs' MIDI files MUST be copied into the batch folder as `<song folder name>.mid`; no other song
  file is copied.
- **FR-004**: The batch report (`batch.json`, schema `mg.evidence.library_batch/1`) MUST hold `counts` {completed,
  refused, interrupted, ambiguous, total}, and `songs`: one row per song in the order given, with the song folder name,
  class, reason, and for completed songs the MIDI sha256 and byte size.
- **FR-005**: The batch MUST be written in a temporary folder inside the library and renamed to its final name only after
  every file and the report are written and the copied files' sha256 are checked against the report (committed). A batch
  name that already exists MUST be refused (`evidence.library.batch_exists`) without touching it.
- **FR-006**: The command MUST print the four counts and the total, and with `--json` return the report in the
  mg_evidence envelope.
- **FR-007**: The command MUST read the song folders only (no change to a song record) and MUST make no network or
  provider contact.

### Key Entities

- **Song folder**: a factory song record folder (MG-3659): `record.json`, `events.jsonl` and the song's files.
- **Library batch**: a folder `LIB/<batch name>/` with the completed songs' MIDI files and `batch.json`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the planted batch the report gives all four counts and they add up to the number of songs (5 of 5).
- **SC-002**: Every completed song has a sha256 in the report equal to the copied file's sha256 (1 of 1).
- **SC-003**: A repeated batch name is refused and the earlier batch's bytes are unchanged.

## Assumptions

- "Committed" means the batch appears under its final name only when complete (the rename), not a Git commit.
- A held song is counted as refused: a person or the post-step refused to deliver it.
- An uncertain send is ambiguous, not interrupted: it may have reached the provider (MG-3675).
- Charts, replies and scores are not exported; the library takes MIDI files only.
