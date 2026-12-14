# Feature Specification: MG Chart corpus manifest and the 400-song run

**Feature Branch**: `feat/mg-3570-3574-chart-parity`
**Created**: 2026-12-14
**Status**: Draft
**Input**: MG-3574 (proof A brief): the manifest of the 400 delivered chart songs and the parity run over them.

## Clarifications

### Session 2026-12-14

- Q: How does the corpus command report a run with mismatches: as an error exit or as a verdict? → A: As a verdict: exit 0 with outcome `match` or `mismatch` (as `studio chart parity`); errors keep their exit codes.
- Q: How are the two dialects (200 + 200) combined into the 400 totals? → A: One manifest per dialect; `studio chart corpus` takes one or more manifests and reports totals per dialect and overall.
- Q: When the industrial raw reply came in several turns, which text is the raw first pass judged on? → A: `reply.txt` exactly as received; the joined or repaired text is the effective source, so a joined song counts as raw first pass `no` or `stopped`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Write the corpus manifest (Priority: P1)

An engineer points the studio at a folder of delivered songs (industrial metal or funk) and at the factory's reply folder, and gets a manifest that names, for every delivered song, its raw reply, its effective source and its delivered MIDI.

**Why this priority**: Parity over 400 songs needs an exact, reviewable list of the three files per song; nothing can be measured without it.

**Independent Test**: A temporary corpus with three song folders (one with a reply folder, one with only a delivered reply-original file, one with only its source) gives three manifest rows naming the right files and the right raw-reply origin.

**Acceptance Scenarios**:

1. **Given** a delivered folder `035 Two-Second Fuse` with `source.txt` and one MIDI file, and a reply folder `035` with `reply.txt`, **When** the manifest is written, **Then** its row has id `industrial-035`, the reply's path, `source.txt` and the MIDI, with raw origin `replies`.
2. **Given** a song folder whose MIDI is `<title> - version 2.mid`, **When** the manifest is written, **Then** the effective source is `source - version 2.txt`.
3. **Given** a song with no reply folder but a delivered `reply-original.txt`, **When** the manifest is written, **Then** that file is the raw reply (origin `reply-original`); with neither, the effective source itself is the raw reply (origin `source`, because the factory writes reply-original only when the two differ).
4. **Given** a delivered folder whose name does not start with three digits and a space, or that holds no MIDI file or more than one, **When** the manifest is written, **Then** the folder is not a song row: folders without the number prefix are skipped silently, numbered folders with zero or several MIDI files are listed in the command's result as skipped with the reason.

---

### User Story 2 - Run the corpus and read the totals (Priority: P1)

The engineer runs the corpus over a manifest and gets the parity table of MG-3572 plus, separately, whether each song's raw reply alone would have rebuilt the delivered music, and the totals.

**Why this priority**: This is the proof itself: the 400 songs reproduced from their chart text, and how many needed no repair.

**Independent Test**: A manifest of a matching song, a song whose delivered MIDI differs, and a song whose raw reply differs from its source gives one match, one mismatch with cause `canonical_differs`, and the raw first-pass column `yes`, `yes` and `no` (or `stopped`) respectively, with totals that add up.

**Acceptance Scenarios**:

1. **Given** a manifest, **When** the corpus runs, **Then** the table has every MG-3572 parity column plus `raw_from`, `raw_first_pass` and `raw_first_pass_cause`, one row per manifest row in manifest order.
2. **Given** a song whose raw reply is byte-identical to its effective source, **When** the corpus runs, **Then** its raw first pass equals its parity match without a second build.
3. **Given** a song whose raw reply differs, **When** the corpus runs, **Then** the raw reply is rebuilt on its own and compared canonically with the delivered MIDI: `yes` when equal, `no` when the music differs, `stopped` when the build stops (its code in the cause).
4. **Given** any song that is not an exact canonical match, **When** totals are counted, **Then** it counts as mismatched or failed, never as matched, whatever its cause.
5. **Given** the run, **Then** the result reports totals: songs, matched, mismatched, failed, raw first pass yes, and the outcome `match` only when every song matched.

### Edge Cases

- A path argument or a manifest path that names a holdout folder: refused before anything is read.
- The manifest output exists and `--overwrite` is absent: refused, nothing written.
- A reply folder name with two digits (the industrial factory's first fourteen songs, `01`..`14`): used when the three-digit name is absent.
- The delivered or replies folder is missing or unreadable: refused with `studio.io.chart` (exit 3), nothing written; a missing reply inside a readable replies folder is not an error (the fallback of FR-004 applies).
- A manifest with a header and no rows: the corpus run writes the header only, totals are all zero and the outcome is `mismatch`, because nothing was proven.
- The same delivered folder tree read twice: identical manifests (rows sorted by song number).
- The factory still writing songs: the commands only read; running over the corpus waits for the factory to stop (operator rule, not a product check).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio chart manifest` MUST take the dialect (`industrial` | `funk`), the delivered songs folder, the replies folder and `--out`, and write a manifest in the MG-3572 manifest format (columns `id`, `dialect`, `raw_reply`, `effective_source`, `delivered_midi`, `raw_from`, `build_date`).
- **FR-002**: A song row MUST exist for every delivered folder named `NNN <title>` holding exactly one MIDI file; the id is `<dialect>-NNN`; rows are sorted by NNN.
- **FR-003**: The effective source MUST be the delivered `source.txt`, or `source - version N.txt` when the MIDI is `<title> - version N.mid`.
- **FR-004**: The raw reply MUST be `<replies>/NNN/reply.txt` (or `<replies>/NN/reply.txt` when NNN has a leading zero and the three-digit folder is absent), else the delivered `reply-original.txt`, else the effective source; `raw_from` names which (`replies` | `reply-original` | `source`).
- **FR-005**: For funk, `build_date` MUST come from the factory's own record when `--status <status.tsv>` is given (the date of the row's `time` column, `build_date_from` = `status`), else from the YYYY-MM-DD written after the credit text inside the delivered MIDI (`delivered`); industrial rows and rows with no date have it empty (`build_date_from` = `none`). The manifest, the corpus table and the corpus totals state the source; it affects only the raw-bytes column, never the canonical match.
- **FR-006**: Numbered folders with zero or several MIDI files MUST be listed in the command result as skipped, with the reason, and never written as rows.
- **FR-007**: `studio chart corpus` MUST take one or more manifests and `--out` and write the parity table (MG-3572 columns, same order) followed by `raw_from`, `raw_first_pass` (`yes` | `no` | `stopped` | empty when the raw reply is missing) and `raw_first_pass_cause`.
- **FR-008**: Raw first pass MUST equal the parity match when the raw reply's bytes equal the effective source's bytes; otherwise the raw reply (`reply.txt` exactly as received, never the joined or repaired text) MUST be rebuilt alone and compared canonically with the delivered MIDI.
- **FR-009**: Totals MUST count every row once as matched (exact canonical match), mismatched (both sides read, music differs) or failed (anything else), plus the raw first-pass yes count, per dialect and overall; a documented cause never makes a row matched. The run's outcome is `match` only when there is at least one row and every row matched, else `mismatch`, with exit 0 either way.
- **FR-010**: Every path argument and the manifest's paths MUST pass the holdout guard; a holdout path is refused (exit 7) before any file is read.
- **FR-011**: Both commands read only; they write nothing but `--out`, refuse an existing `--out` without `--overwrite`, and make no network or AI call.
- **FR-012**: The run order for the proof is industrial 035 and funk 002 first, then all 400, only after the factory processes have stopped and the 5-hour window has reset (operator procedure, recorded in quickstart).

### Key Entities

- **Corpus manifest**: one row per delivered song: id, dialect, three file paths, raw origin, build date.
- **Corpus row**: a parity row (MG-3572) plus the raw first-pass result and cause.
- **Corpus totals**: songs, matched, mismatched, failed, raw first pass yes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The manifest for each dialect lists 200 songs from the delivered corpus with no numbered folder silently dropped.
- **SC-002**: Industrial 035 and funk 002 are each reported as exact match, documented mismatch or failure, with the first difference when not exact.
- **SC-003**: The 400 run reports totals whose matched + mismatched + failed equals the number of rows, every non-match with a cause.
- **SC-004**: Raw first-pass success is reported as its own count, never mixed into the parity totals.

## Assumptions

- The delivered tree is `C:/GIT/MidiGenesis-out/runs/1 AI - Claude/{industrial metal,funk}/` and the replies are the factories' `cli/replies/` folders; both are passed as arguments and never copied into the repository.
- The factory writes `source.txt` exactly as built and `reply-original.txt` only when the raw reply differs (industrial `cli/factory.py`, read only).
- Funk's credit line carries the build day; canonical comparison ignores text metas, so a wrong build date changes only `raw_bytes_equal`.
- The manifest and corpus tables stay outside the repository (under `C:/GIT/MidiGenesis-tmp/parity/`).
- Registration in the studio command list is a shared-registry change made by the lead (as for MG-3572).
