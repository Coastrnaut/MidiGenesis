# Feature Specification: Package export fidelity report

**Feature Branch**: `feat/mg-648-export-fidelity`

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-648 (R6-027) Package export fidelity report. Why: theme T8 (Export fidelity); informs paper reasons C08-R3, C08-R1 (inventory.md; moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. What must be true when done: export differences are enumerable (C08). Acceptance scenarios: planted drop cases each appear in the report; no export silently drops. Failure that must be detectable: a planted drop is missing from the report."

## Clarifications

### Session 2026-12-04

- Q: Fix drops or report? → A: Report all; fix the same-pitch overlap; others listed for later.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every export difference is listed item by item (Priority: P1)

A person or agent exports a song as a package (bundle) with `midigenesis export`. Some musical detail cannot be carried by
the written files: a tempo change or key change that the score cannot hold, notes that start together with different
lengths, the same pitch twice at one onset, or two notes of the same pitch that overlap on one track. The package then
contains one export report (a sidecar file) that lists every such difference as its own item: which file it concerns,
what kind of difference it is, whether the detail was dropped, changed or fixed, and where it is (track, tick, pitch).
Nothing is dropped without an item in that report.

**Why this priority**: Export differences that are not enumerable make every later measurement of exported files
unreliable (C08). This is the whole value of the feature.

**Independent Test**: export the planted fixture song (one planted case per difference kind) and compare the sidecar
report with a golden report; `core.r6_export_drop_report` and `cli.r6_export_report`.

**Acceptance Scenarios**:

1. **Given** a song with a tempo change after the last measure and a tempo value that is not a whole BPM, **When** the
   package is exported, **Then** the export report has one `tempo_change` item per affected tempo change, with its tick,
   marked `dropped` (after the last measure) or `changed` (rounded), naming the score file.
2. **Given** a song with a key change after the last measure and a key change in a mode other than major (ionian) or
   natural minor (aeolian),
   **When** the package is exported, **Then** the export report has one `key_change` item for each, naming the score file
   (dropped key change) or the MIDI file (mode written as a major or minor key signature, `changed`).
3. **Given** a track with notes that start together with different lengths, **When** the package is exported, **Then**
   the export report has one `chord_duration` item per note whose notated length differs from its own length, with its
   track, tick, pitch, own length and notated length.
4. **Given** a track with the same pitch twice at one onset, **When** the package is exported, **Then** the export
   report has one `duplicate_pitch` item for the merged note in the score and one `same_pitch_overlap` item for the MIDI
   file.
5. **Given** a track with two notes of the same pitch that overlap, **When** the package is exported, **Then** the
   MIDI file ends the earlier note before the later one starts (the overlap is fixed) and the export report has one
   `same_pitch_overlap` item marked `fixed` with the earlier note's old and new end.
6. **Given** a song with none of the planted cases on its melodic tracks and no tempo or key detail the files cannot
   carry, **When** the package is exported, **Then** the export report exists, parses and lists no `tempo_change`,
   `key_change`, `chord_duration`, `duplicate_pitch` or `same_pitch_overlap` item (negative case: no invented items).
7. **Given** the planted fixture, **When** one planted case is removed from the export report (a planted drop is
   missing), **Then** the golden comparison of `cli.r6_export_report` fails and names the missing item (detectable
   failure).

---

### User Story 2 - The CLI and the studio show the report and the score structure check (Priority: P2)

After an export the CLI prints where the export report is and how many items it holds per kind, and the studio status
line says how many differences were listed. The export report also records the result of the score structure check run
on the written package score, so a broken score is visible next to the drops.

**Why this priority**: The report must reach the person or agent that exported, not only sit in a file.

**Independent Test**: `cli.r6_export_report` reads the CLI output lines and the `musicxmlStructure` section of the
sidecar.

**Acceptance Scenarios**:

1. **Given** the planted fixture, **When** `midigenesis export <song> --dir D --name N --no-audio` runs, **Then** it
   exits 0, prints one line `export_report: <path> items=<n>` and one line `export_drop: <kind>=<count>` per kind present (sorted by kind),
   and the counts equal the sidecar.
2. **Given** any exported package with a score, **When** the export report is read, **Then** it holds
   `musicxmlStructure.checked = true` and the list of structure issues (empty for a well-formed score).
3. **Given** a package exported without a score, **When** the export report is read, **Then** it holds
   `musicxmlStructure.checked = false` and no score items.

### Edge Cases

- A song with no tracks or only drum tracks: the report still exists; drum tracks appear as one `percussion_track` item
  each when a score is written.
- Category-level differences the score format never carries (velocities, controllers, microtiming quantisation, legato)
  are listed once per affected track as items, so the report is complete, not only the five planted kinds.
- Repeat export of the same song gives a byte-identical export report (items in a fixed order; no absolute paths and no
  time stamps in the report).
- A failed export (for example a missing parent folder) writes no package and no report; the CLI exit code is the
  existing one.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every package export MUST write one export report sidecar `export_report.json` into the package and list it
  with its sha256 in the package manifest.
- **FR-002**: The export report MUST list every export difference as one item with: target file
  (`full_composition.mid`, `variations/<name>.mid` or `score.musicxml`), kind, disposition, track index and track name
  (or none for song-level items such as tempo and key), tick (or none), pitch (or none) and a human-readable detail.
  Each item has exactly one disposition: `dropped` (the detail is absent from the file), `changed` (the detail is written
  differently, for example rounded or notated with another length) or `fixed` (the file was corrected on purpose; only
  same-pitch overlaps in MIDI files).
- **FR-003**: The kinds MUST include at least `tempo_change`, `key_change`, `chord_duration`, `duplicate_pitch` and
  `same_pitch_overlap`, plus the category kinds `overlap_truncated`, `percussion_track`, `microtiming`, `controllers`,
  `velocities` and `legato` for differences the score format cannot carry.
- **FR-004**: The MIDI export MUST fix same-pitch overlaps on a track (the earlier note ends before the later one
  starts; note count kept) and MUST list each fix as a `same_pitch_overlap` item marked `fixed`. Other kinds are reported,
  not fixed (fixing them is later work).
- **FR-005**: The export report MUST carry a count per kind and a total that equal the item list.
- **FR-006**: The export report MUST record the score structure check of the written package score
  (`musicxmlStructure.checked`, `musicxmlStructure.issues`).
- **FR-007**: The export report MUST be deterministic: the same song exported twice gives byte-identical reports; items
  are ordered by target, track, tick, pitch, kind and detail (none sorts before any value); the report holds no
  absolute paths, no time stamps, no credentials and no personal data.
- **FR-008**: `midigenesis export` MUST print the report path, the total and one count line per kind present; the
  studio export status line MUST state the number of listed differences. Existing output lines (`musicxml_not_exported`,
  `midi_rewritten`) and exit codes stay unchanged; no new exit code is added.
- **FR-009**: The report logic MUST live in the Qt-free core (mg_core) and MUST make no network connection.

### Key Entities

- **Export report**: schema `midigenesis.export_report`, version 1; items, counts per kind, total, structure check.
- **Export difference item**: target, kind, disposition, track, track name, tick, pitch, detail.
- **Planted fixture**: a small committed song with one planted case per kind of User Story 1, plus its golden report.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the planted cases in the planted fixture (at least one per kind of FR-003's first five kinds)
  appear as items in the export report; 0 missing (`core.r6_export_drop_report`, `cli.r6_export_report`).
- **SC-002**: The sidecar of the planted fixture equals the committed golden report (`cli.r6_export_report`); removing
  any one item from the sidecar makes the comparison fail.
- **SC-003**: Two exports of the same song give byte-identical export reports.
- **SC-004**: The planted same-pitch overlap leaves no overlapping same-pitch notes in the written MIDI file.
- **SC-005**: 0 outbound connections and 0 USD; the core part builds without Qt (the gate's core build).

## Assumptions

- "Package" means the production bundle written by `midigenesis export` and the studio's bundle export; the album export
  and the production-MIDI stems export are out of scope for this feature.
- Per-track MIDI files (`tracks/*.mid`) carry the same notes and the same overlap fixes as `full_composition.mid`, so
  the items of `full_composition.mid` cover them; each alternative version (`variations/*.mid`) is itemised under its
  own target because its notes differ.
- The existing MIDI v2 overlap rule is the fix for same-pitch overlaps; this feature makes every rewrite an item of the
  report.
- MCP and experiment runners read the sidecar file; no new MCP tool is added in this feature.
- Offline only, zero outbound connections, 0 USD (Clarifications).
