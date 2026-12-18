# Feature Specification: Song factory listen-first picks (play-first folder and playlist) (MG-3664)

**Feature Branch**: `feat/mg-3673-factory-next`

**Created**: 2026-12-17

**Status**: Draft

**Input**: Owner decision 200 (feature parity with the funk and industrial factory; parity checklist gap G-5). The old factory put about 20 songs into a "0 Play first" folder with a READ ME and a playlist, so a person knew where to start listening among hundreds of songs. The songs were picked because they differ most from each other, not because anyone judged them better. Predecessors: MG-3657, MG-3658 (ledger); this feature reads only the MG-3659 per-song records.

## Clarifications

### Session 2026-12-17

- Q: The ledger names "the recorded judge numbers"; are the picks the highest-scoring songs or the most different ones? → A: The most different ones (farthest-point over recorded facts), as the old factory did. The judge's outcome only decides eligibility: only delivered songs are picked. No score ranks songs, so no metric is presented as quality. (Lead decision, reversible.)
- Q: Where may the pick write? → A: Only inside the run folder it is given (owner decision 208: one run folder per arm, records inside it). A run path with a folder named `MidiGenesis-out` anywhere in it is refused with `factory.pick_out_repo`. (Lead decision, reversible.)
- Q: What exactly does the READ ME say? → A: The three fixed sentences "These songs were picked because they differ most from each other.", "Nobody has listened to them yet." and "The numbers below are guards recorded by the checks, not quality judgements.", then the rule line and one line per pick. (Lead decision, reversible.)
- Q: Does picks.json carry a time? → A: No. The pick reads no clock, so equal runs give equal bytes. (Lead decision, reversible.)

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Pick the songs to play first (Priority: P1)

After a batch, a person runs the pick on the run folder. The N most different delivered songs (default 20) are copied into `0 Play first` with numbered file names, a `READ ME.txt` and a playlist `0 Play first.m3u8`, and the rule, its inputs and the picks are recorded in `picks.json`.

**Why this priority**: This is the person's starting point for listening.

**Independent Test**: A planted run of 30 dev songs with recorded facts; pick 5; compare the chosen cells and files with pinned values; pick again into a fresh copy and compare byte for byte.

**Acceptance Scenarios**:

1. **Given** a run folder of delivered dev songs, **When** 5 are picked, **Then** `0 Play first` holds 5 numbered MIDI copies, a READ ME, a playlist naming the 5 files in pick order, and picks.json with the rule, every candidate's facts and the picks.
2. **Given** the same run, **When** the pick runs on an identical copy, **Then** the chosen cells and all written files are byte-identical.
3. **Given** a run with fewer delivered songs than N, **When** it is picked, **Then** every delivered song is picked and the READ ME says how many were available.

---

### User Story 2 - Earlier picks are kept (Priority: P1)

**Why this priority**: The old factory remade the picks as the run grew; nothing a person may have listened to is ever deleted.

**Independent Test**: Pick at 10 songs, add songs, pick again.

**Acceptance Scenarios**:

1. **Given** an existing `0 Play first` folder, **When** a new pick runs, **Then** its previous contents move to `0 Play first/earlier picks/1` (then `2`, ...) and no file is deleted.
2. **Given** a person's own file in `0 Play first`, **When** a new pick runs, **Then** that file moves with the earlier picks and keeps its bytes.

---

### User Story 3 - Only honest, checked songs (Priority: P1)

**Why this priority**: Picks must never present held or tampered songs, and must never claim quality.

**Acceptance Scenarios**:

1. **Given** held, failed, unfinished or tampered songs in the run, **When** the pick runs, **Then** none of them is picked, and picks.json lists each one as skipped with its reason.
2. **Given** a delivered song whose recorded MIDI file is missing or differs from its recorded hash, **When** the pick runs, **Then** it is skipped with reason `midi`.
3. **Given** any pick, **When** the READ ME is read, **Then** it says the songs were picked because they differ most from each other, that nobody has listened to them, and that the numbers shown are guards, not quality judgements.

### Edge Cases

- No delivered song: the pick is refused with `factory.pick_empty` and nothing is written or moved.
- N outside 1..200: refused with `factory.pick_count`.
- A run path inside `MidiGenesis-out`: refused with `factory.pick_out_repo` before anything is read or moved.
- A song folder without record.json is ignored (it is not a factory song).
- Ties in distance are broken by the lower cell number.
- File names keep letters, digits, spaces, `-` and `_` from the title; anything else becomes `_`, and the name is cut at 60 characters.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The pick MUST consider each direct subfolder of the run folder that holds a record.json and whose record check is clean and whose state is delivered.
- **FR-002**: Each candidate's facts MUST be: tempo (`bpm` of the latest `scores` step), metre and feel (same step), family and scale (header `brief.family`, `brief.scale`, else the same-named facts). A missing fact counts as its own value "unknown".
- **FR-003**: The distance between two songs MUST be min(1, |tempo difference| / 40) plus 1 for each of family, metre, scale and feel that differs. The first pick is the delivered song with the lowest cell; each next pick is the candidate whose smallest distance to the songs already picked is largest; ties go to the lower cell. The rule is named `farthest-point/1`.
- **FR-004**: The song's MIDI MUST be the first `.mid` file of its latest `midi` step whose bytes on disk match the recorded hash; otherwise the song is skipped with reason `midi`.
- **FR-005**: The pick MUST write, in `0 Play first`: copies named `NN - song CCCC - TITLE.mid` (NN the pick order from 01; TITLE keeps letters, digits, spaces, `-` and `_`, every other character becomes `_`, cut to 60 characters, "untitled" when empty), `READ ME.txt`, `0 Play first.m3u8` (UTF-8, `#EXTM3U` first, one relative file name per line), and `picks.json` (`mg.factory.picks/1`).
- **FR-006**: Before writing, existing contents of `0 Play first` (except `earlier picks`) MUST move to `earlier picks/K`, with K one more than the number of folders already there. Nothing is deleted.
- **FR-007**: The READ ME MUST state the rule in plain words, that nobody has listened, that the facts are guards and not quality, and list each pick with its number, cell, title, tempo, metre, family, scale and feel.
- **FR-008**: The pick MUST be deterministic, read no clock, and never send anything.
- **FR-009**: CLI: `midigenesis factory pick RUN [--count N]` (default 20), with exit 5 for the `factory.pick_count`, `factory.pick_out_repo` and `factory.pick_empty` refusals, 3 for I/O and 2 for bad arguments.

### Key Entities

- **Candidate**: a delivered song folder with its cell, title, facts and MIDI file.
- **Pick record (`picks.json`)**: rule, count, candidates (facts), skipped (cell or folder, reason) and picks (cells in order with file names and MIDI sha256).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On a planted 30-song run, picking 5 gives the pinned cells in the pinned order, twice.
- **SC-002**: A second pick moves the first pick's files to `earlier picks/1` and deletes no file (the file count of the run only grows).
- **SC-003**: Every planted held, failed, tampered or MIDI-mismatched song is skipped and listed with its reason.
- **SC-004**: The READ ME contains the three required statements (differ most, nobody listened, guards not quality).

## Assumptions

- The facts are recorded by the post-step (MG-3657) in a `scores` step, and the MIDI by a `midi` step; dev fixtures write them directly.
- Picks are copies; the songs' own folders are never changed.
- Synthetic dev data only.
