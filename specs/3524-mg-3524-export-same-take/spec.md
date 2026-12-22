# Feature Specification: An interrupted export leaves the MIDI and its data from the same take

**Feature Branch**: `feat/g-runs-export`

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "MG-3524. An interrupted export leaves the MIDI and its data from the same take. MG-2119 AC-4 protects one file; the resend part is MG-2570. The pair: `studio export --format mid --export-report` writes song.mid and then song.mid.export_report.json. AC-1 a kill at any point between the two files leaves both old or both new, or the reader refuses the pair; each file names the take's hash. AC-2 a planted mixed pair is found when opened. The cut is planted with the test-only export fault switch, never by killing processes. Exports without --export-report stay byte-identical."

**Ledger scope**: After the 1000 features in order. MG-2119 AC-4 protects one file. The resend part is MG-2570. Predecessor MG-2119 (pending; this feature touches the pair, not the single-file write, so it does not wait on it: divergence note). Started under owner decision 323.

## Clarifications

### Session 2026-12-21

- Q: Should a failed report save also delete the old report, so the folder holds a new MIDI and no report? → A: No. A kill cannot run any clean-up, so the design must not need one; the take names make the mixed pair findable, and the export's error says the report was not saved (reversible lead decision, autonomous run).
- Q: Is the reader a new command or part of import? → A: A new read-only command `studio export verify --file F` (needs no song); import is unchanged, so no existing import output moves (FR-005).
- Q: Which options enter the take hash? → A: Format `mid`, the version's content hash, and the settings that change the MIDI bytes: `--song-marks`, `--exclude-muted`, `--ai-provenance` (and whether a mark was written), `--licence` text; each as `name=value` lines in a fixed order (FR-001).
- Q: Where in the MIDI does the take text go? → A: One text meta event (type 0x01) at tick 0 at the front of the first track, the same place the AI mark uses; text `MidiGenesis take <64 lowercase hex>` (FR-002).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Each file of the pair names the take (Priority: P1)

A person exports a song as MIDI with its export report (`studio export --format mid --export-report`). The MIDI file carries one text line naming the take's hash, and the report names the same take hash and the sha256 of the MIDI file it describes. A reader can tell from the two files alone whether they belong together.

**Why this priority**: AC-1's second half; without a take name in both files a mixed pair cannot be found.

**Independent Test**: Export twice with different settings into two folders; each MIDI's take text equals its report's take, and the report's MIDI hash equals the file's sha256.

**Acceptance Scenarios**:

1. **Given** a project, **When** `studio export --format mid --export-report --out D` runs, **Then** song.mid holds one text event `MidiGenesis take <64 hex>` and song.mid.export_report.json holds `take_sha256` equal to it and `midi_sha256` equal to the sha256 of song.mid.
2. **Given** the same version and the same options, **When** the export runs again into another folder, **Then** the take hash is the same; **Given** another version or another option, **Then** it differs.
3. **Given** an export without `--export-report`, **When** it runs, **Then** song.mid is byte-identical to the file the product wrote before this feature (no take text).

---

### User Story 2 - A cut between the two files is never taken for a good pair (Priority: P1)

An export that replaces an older pair (`--overwrite`) is cut at each point: before the MIDI is replaced, after the MIDI is replaced and before the report is saved, and after both. After each cut, the folder holds either the old pair, the new pair, or a pair the reader refuses.

**Why this priority**: AC-1's first half.

**Independent Test**: The test-only export fault switch fails the MIDI save, then the report save; the reader is run on the folder after each.

**Acceptance Scenarios**:

1. **Given** an old pair in D, **When** the export with `--overwrite` fails at the MIDI save, **Then** both files are the old ones and the reader accepts the pair (old take).
2. **Given** an old pair in D, **When** the export fails at the report save (the new MIDI is in place), **Then** the reader refuses the pair as mixed (exit 5, `studio.validation.export_pair_mixed`), naming both takes.
3. **Given** an old pair in D, **When** the export completes, **Then** the reader accepts the pair with the new take.

---

### User Story 3 - A planted mixed pair is found when opened (Priority: P2)

A person (or a script) copies an older report next to a newer MIDI. Opening the pair with the reader finds it.

**Why this priority**: AC-2.

**Independent Test**: Two exports of different versions; the report of the first is copied beside the MIDI of the second; the reader refuses it.

**Acceptance Scenarios**:

1. **Given** song.mid from take B and song.mid.export_report.json from take A, **When** `studio export verify --file song.mid` runs, **Then** it exits 5 with `studio.validation.export_pair_mixed` and the result names `midi_take` B, `report_take` A.
2. **Given** a report whose `midi_sha256` does not match the MIDI (a MIDI edited after export), **When** the reader runs, **Then** it refuses the pair the same way.
3. **Given** a MIDI with no take text or no report beside it, **When** the reader runs, **Then** it answers exit 0 with `pair` = `unmarked` or `no_report` (nothing to compare; not a refusal).

### Edge Cases

- A report from before this feature (no `take_sha256`): `pair` = `unmarked_report`, exit 0 with a warning; it is never reported as matching.
- Two take texts in one MIDI: refused as mixed (`studio.validation.export_pair_mixed`, reason `two_takes`).
- A file that is not a MIDI file: exit 4 `studio.parse.midi`. A report that is not JSON: exit 4 `studio.parse.export_report`.
- A missing `--file`: exit 2. A missing file: exit 3 `studio.io.file`.
- MusicXML and package exports: unchanged; they are out of scope (the package has its own bundle manifest).
- A kill (not a planted fault) in the middle of one file's write: protected by the per-file atomic save (MG-2119 AC-4, MG-1282), not by this feature.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The take hash MUST be the sha256 of a fixed text built from the exported version's content hash, the format and every export option that changes the MIDI bytes (song marks, exclude muted, AI provenance, licence), so the same version and options always give the same take.
- **FR-002**: With `--export-report`, the MIDI export MUST write one text meta event `MidiGenesis take <take hash>` at tick 0 of the first track, and the report MUST hold `take_sha256` (the take hash) and `midi_sha256` (the sha256 of the written MIDI bytes).
- **FR-003**: Without `--export-report` the MIDI bytes MUST stay byte-identical to the current output.
- **FR-004**: The export MUST write the MIDI first and the report second, each with the existing atomic save; a planted failure of the report save MUST leave the new MIDI and the old report in place, so the reader refuses the pair.
- **FR-005**: A new command `studio export verify --file F` MUST read the MIDI F and the report F + `.export_report.json` beside it and answer `pair` = `same_take` (exit 0), `no_report`, `unmarked`, `unmarked_report` (exit 0), or refuse with exit 5 `studio.validation.export_pair_mixed` when the takes differ, the MIDI holds two take texts, or `midi_sha256` differs from the file.
- **FR-006**: The result MUST name `midi_take`, `report_take`, `midi_sha256` (actual) and `report_midi_sha256` so a person can see why.
- **FR-007**: The test-only export fault switch MUST gain a report-save step; no product host sets it.
- **FR-008**: Tests MUST plant the cut through the fault switch and the mixed pair by copying files, never by killing processes.

### Key Entities

- **Take**: one export's identity: the take hash of FR-001.
- **Pair**: song.mid and song.mid.export_report.json in one folder.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the 3 cut points (before the MIDI, between the files, after both) the folder is old pair, refused pair, new pair: 3 of 3 cases as stated, 0 accepted mixed pairs.
- **SC-002**: A planted mixed pair (old report, new MIDI) and a planted edited MIDI are refused: 2 of 2.
- **SC-003**: Exports without `--export-report` are byte-identical to the previous product (the existing export goldens and tests pass unchanged).
- **SC-004**: The same version and options exported twice give the same take; a changed option gives another (2 of 2).

## Assumptions

- "Data" of the MIDI is its export report (MG-1532); the export manifest (MG-1282) already names every file's sha256 and is written last.
- The verify command is offline and read-only; it writes nothing.
- Exports of a pair made before this feature have no take; the reader reports them as unmarked, never as matching.
