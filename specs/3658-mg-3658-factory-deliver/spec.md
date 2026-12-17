# Feature Specification: Song factory delivery (MG-3658)

**Feature Branch**: `feat/mg-3657-factory-post` (group branch; spec folder `specs/3658-mg-3658-factory-deliver`)

**Created**: 2026-12-17

**Status**: Draft

**Input**: Owner decision 195 ("make create fully implement the song factory") and 200 (full harness parity); ledger
MG-3658 AC-1..AC-4; Music factory requirements F-1..F-10 (record, hashes, no overwrite); safety review AC-5 (delivery and
index refuse a song whose files differ from its last recorded event; index arm column; holdout guard; files written once);
parity rows 135-145 and 152.

## Background

MG-3657 leaves each song in a song folder with numbered attempts and a hash-chained event log, ending ready or held. The
harness then copied a ready song into the album folder under a fixed naming rule, appended a row to the catalogue index,
added the song's riff and hook print to the print store, and never overwrote a file (a changed MIDI became "version N").
Delivery is the step that makes a ready song public in the album; it must refuse anything the record does not vouch for.

## Clarifications

### Session 2026-12-17

- Q: Where may delivery write? → A: Owner decision 208 ("Run folder per arm", relayed by the lead 2026-12-17): only inside
  the arm's run folder (`--run DIR`, required). The song folder, album, index and print store must lie inside it; a path
  outside is `factory.deliver.outside_run` and any path in a `MidiGenesis-out` folder is `factory.deliver.out_repo`
  (exit 5, nothing written). The index.csv is the run folder's own catalogue; copying or pushing to the out repository
  stays outside the app (decision 202).

- Q: Which attempt is delivered? → A: the latest attempt, only when the song's state is ready; an older ready attempt is not
  delivered over a newer held one.
- Q: Own deliver event or the MG-3659 record? → A: the MG-3659 record API (lead, 2026-12-17): a `state` event `delivered`.
- Q: How does the deliver event name files outside the song folder? → A: under `delivered` {album folder, files {name:
  sha256}}; its `files` list stays empty so the song folder's checker is unaffected.
- Q: What is the index path relative to? → A: `--index-root DIR`, default the index file's folder; forward slashes.
- Q: What happens to a song delivered once and then posted again but held? → A: the album keeps the delivered files; the
  new attempt is refused for delivery; nothing is removed.
- Q: Which likeness remarks go into the note? → A: the reason text of every override event of the delivered attempt whose
  rule is a likeness code, as "likeness exemption: <reason>".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Deliver a ready song to the album (Priority: P1)

A person delivers a ready song. The album gets a folder named "NNN Title - BPM bpm, IDEA" holding the MIDI, the built
chart, the records and `delivery.json` with the sha256 of every file. The song's MG-3659 record gets a `state` event `delivered`.

**Why this priority**: Delivery is the factory's output; without it nothing reaches the album.

**Independent Test**: Post the dev chart, deliver it to an empty album folder, and compare every file's hash with
`delivery.json` and the MIDI with the attempt's MIDI.

**Acceptance Scenarios**:

1. **Given** a ready song whose check is clean, **When** delivered, **Then** the folder "NNN Title - BPM bpm, IDEA" holds
   "Title - N tracks.mid" (27 funk, 26 industrial), source.txt (the built chart), post.json, fingerprint.json, prompt.txt when
   a `prompt` pin exists, reply-original.txt when the reply differs from the chart, and delivery.json; delivery.json lists the
   sha256 of every other file and says `credit: none`.
2. **Given** a held song, **When** delivered, **Then** it is refused with `factory.deliver.held` naming the reasons and
   nothing is written.
3. **Given** a song whose files differ from its last recorded event, **When** delivered, **Then** it is refused with
   `factory.record_mismatch` and nothing is written.

---

### User Story 2 - Nothing is ever overwritten (Priority: P1)

Delivering the same song again with the same MIDI adds nothing. A later attempt with a different MIDI adds
"Title - version N.mid" and "source - version N.txt" beside the old files. A folder of the same number the factory did not
create is refused.

**Why this priority**: The harness's lesson: hand-delivered folders (009) and silent rebuilds must never be touched.

**Independent Test**: Deliver twice (no change), then post a rebuild with a changed chart and deliver: the first files keep
their bytes and version 2 appears; an album folder "NNN Something" without delivery.json is refused.

**Acceptance Scenarios**:

1. **Given** a delivered song, **When** delivered again unchanged, **Then** no file changes and the result says
   `unchanged`.
2. **Given** a newer ready attempt with a different MIDI, **When** delivered, **Then** version files are added and
   delivery.json is not replaced; a new `delivery - version N.json` lists the hashes of the new files.
3. **Given** an album folder starting with the song's number and no delivery.json of that number, **When** delivered,
   **Then** it is refused with `factory.folder_foreign`.

---

### User Story 3 - Catalogue index row and print store (Priority: P2)

With `--index FILE`, one row is appended to an existing index.csv using that file's header, its line endings and BOM, and
never a second row for the same path; the note says "not listened to" plus every likeness override remark. With `--prints
FILE`, the song's fingerprint is added to the print store; a different print under the same number is refused.

**Why this priority**: Parity rows 120-121 and 142; the index is how the catalogue is read.

**Independent Test**: A planted CRLF index with a BOM and an unusual column order gets one CRLF row with the right cells; a
second delivery adds none; a print store holding a different print for the number refuses.

**Acceptance Scenarios**:

1. **Given** an index with columns in any order (path, idea_in_words, idea, brief, form, label, workflow, model, bars,
   seconds, note, sha256, and arm when present), **When** delivered with `--index`, **Then** one row fills the known columns
   by name and leaves others empty; line endings and BOM are kept.
2. **Given** a print store, **When** a ready song is delivered with `--prints`, **Then** its print is added under its
   number; a held song never enters it; a different print under the same number is refused with
   `factory.prints.duplicate`.

### Edge Cases

- A title or idea with illegal file-name characters is cleaned (< > : " / \ | ? * and control characters become spaces,
  whitespace collapsed, ends stripped of spaces and dots; title cut at 40, idea at 34 characters).
- An album path inside the holdout is refused (`factory.holdout_path`).
- Audio files already in the delivered folder are listed in do-not-commit.txt (written once, a new version when the list
  changes).
- The index file is missing or has no header: refused with `factory.index.bad`, nothing delivered.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** `factory deliver SONGDIR --album DIR` delivers the latest attempt only when the song checks clean and its state
  is ready; otherwise the MG-3659 record code (`factory.record_mismatch`, `factory.record_unrecorded`,
  `factory.record_chain`) or `factory.deliver.held` (exit 5), with nothing written.
- **FR-002** Folder name "NNN Title - BPM bpm, IDEA" (BPM from the chart tempo, rounded; IDEA from `--idea`, default the
  dialect); files as US1 scenario 1. The clean rule is the edge case above.
- **FR-003** Every file is written once and never replaced. Same MIDI again: nothing written (`unchanged`). Different MIDI:
  "Title - version N.mid", "source - version N.txt" and "delivery - version N.json", N from 2.
- **FR-004** A folder of the same number without this song's delivery.json is refused (`factory.folder_foreign`).
- **FR-005** delivery.json (`mg.factory.delivery/1`): number, title, attempt, rule set, credit `none`, album folder name, and
  `files` {name: sha256} of every file written with it.
- **FR-006** (amended 2026-12-17, lead: use the MG-3659 record API) A `state` event with value `delivered` is appended
  through the MG-3659 record API, its data naming the attempt and `delivered` {album folder, version, files with their
  hashes, index row, prints}; its `files` list is empty because the delivered copies are outside the song folder, so the
  song folder checks clean afterwards. `--prompt FILE` copies the prompt as `prompt.txt` on the first version, only when
  its sha256 equals the post's `pin:prompt` (else `factory.record_mismatch`).
- **FR-007** `--index FILE` appends one row (FR text of US3), with `--idea`, `--label`, `--workflow`, `--model`, `--arm`
  filling their columns, `brief` the number, `form` "full-song", bars and seconds from the judge facts, sha256 the MIDI's,
  path the MIDI's path relative to `--index-root` (default the index's folder), using forward slashes. A path already in the
  index adds no row. Written atomically with the old bytes as an exact prefix.
- **FR-008** `--prints FILE` adds the print to a JSON object {number: print}; same print again: unchanged; different print:
  `factory.prints.duplicate`. Missing file: created.
- **FR-009** Every path passes the holdout guard. No model call, no network, no other program; preview render is not part of
  this drop (off; a later drop), and no DAW is needed by build, tests or gates.
- **FR-011** (owner decision 208) `--run DIR` names the arm's run folder and is required. Delivery refuses a song folder,
  album, index or print store outside it (`factory.deliver.outside_run`) or inside any `MidiGenesis-out` folder
  (`factory.deliver.out_repo`), exit 5 with nothing written; the app never writes to or pushes the out repository
  (decision 202).
- **FR-010** Exit codes: 0 delivered or unchanged, 5 refused by the record or state, 2 usage, 3 file problem.

### Key Entities

- **Delivery record** `mg.factory.delivery/1` (FR-005).
- **Index row**: the catalogue's own columns, filled by name.
- **Print store**: number -> fingerprint.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001** Every delivered file's sha256 equals its entry in the delivery record in 100% of tests.
- **SC-002** No delivery in tests changes a byte of an existing file.
- **SC-003** A planted CRLF index gets exactly one CRLF row; a repeat delivery adds zero rows.
- **SC-004** Held, mismatched and foreign cases write zero files.

## Assumptions

- The album folder is a plain folder inside the arm's run folder (owner decision 208); copying to the out repository and
  its commits stay the person's act outside the app (decision 202; parity row 152: the product never runs git).
- MG-3663 writes notes.txt into the delivered folder later; this drop leaves room for it.
- The tempo for the name is the chart header tempo.
