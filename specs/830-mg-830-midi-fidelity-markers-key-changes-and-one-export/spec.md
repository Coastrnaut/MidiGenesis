# Feature Specification: MIDI fidelity: markers, key changes and one export report for every MIDI path

**Feature Branch**: `feat/mg-830-midi-fidelity`

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-830 (R6-254) MIDI fidelity: markers, key changes and one export report for every MIDI path. Why: theme T33 (End-user reliability); informs paper reasons C08-R1, C08-R4 (inventory.md; moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: a MidiGenesis song survives export and re-import with its form and keys, and no export changes notes without saying so. Acceptance scenarios: a composed song exported to .mid and imported again keeps its section names and bars; a file with a key change at bar 5 and a key on track 2 imports both; each of the six export paths prints or returns the same rewrite and approximation lines for the RP-178 overlap fixture; tests named here pass. Failure that must be detectable: a round trip loses a section or key change without a report line, or one export path stays silent on a rewrite."

Context: closes the RP-178 audit findings F3-01 (markers dropped on import), F3-02 (key changes and keys off track 1 dropped on import) and F3-04 (rewrites and key approximations silent outside the legacy bundle) recorded in `docs/lab/eng-support/bug-audit/area-3-midi-render.md`. It extends the passed MG-648 export report (bundle only) to the other MIDI export paths under a new id; MG-648 is not reopened.

## Clarifications

### Session 2026-12-04

- Q: How does this feature relate to the passed MG-648? → A: MG-648 passed for the bundle; this new id extends the report to the other paths (never a reopen, cycle-time rule 8).
- Q: Is the export format changed? → A: No bytes change for files without markers, key changes or rewrites.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Sections survive a MIDI round trip (Priority: P1)

A person composes a song with named sections (intro, build, theme, ...), exports it to a Standard MIDI File, perhaps edits it in a DAW, and imports the file again. The imported song has the same section names starting at the same bars, so section-aware tools keep working. A marker the import cannot turn into a section is reported, never dropped silently.

**Why this priority**: losing the whole form after one round trip breaks every section-aware critique, compose and arrangement tool, and the import says nothing (F3-01, major).

**Independent Test**: `core.r6_smf_import_markers` composes a song, exports it, imports the bytes and compares section labels and start bars and lengths; it also imports hand-made files with an off-bar marker, an empty marker and two markers in one bar.

**Acceptance Scenarios**:

1. **Given** a composed song with sections, **When** it is exported to .mid and the file is imported again, **Then** the imported song has the same number of sections with the same labels, start bars and bar counts, and the import report has no marker warning.
2. **Given** a MIDI file whose marker sits inside a bar (not on a bar line), **When** it is imported, **Then** the section starts at the next bar line and the import report carries `import.marker_misaligned` naming the marker's tick.
3. **Given** a MIDI file with a marker whose text is empty, or two markers that fall on the same bar, or a marker at or after the end of the song, **When** it is imported, **Then** every marker that did not become a section is listed once in the import report with `import.marker_unused` (with its tick and text), and the counted dropped meta events include it.
4. **Given** a MIDI file without any marker, **When** it is imported, **Then** the song has no sections and the import report has no marker warning (the behaviour before this feature).

---

### User Story 2 - Key changes and keys on any track are kept (Priority: P1)

A person imports a MIDI file from a DAW whose key signature sits on the bass track, or a song that modulates. The imported song keeps the key and every key change at the right bar. When two tracks disagree about the key at the same moment, the import keeps one, says which, and lists the other. No key is invented when the file declares none.

**Why this priority**: harmony analysis, generators and critique otherwise work in the wrong key without a warning (F3-02, major).

**Independent Test**: `core.r6_smf_import_key_changes` imports hand-made files (C major at tick 0 plus D major at bar 5; Eb minor on track 2 only; conflicting keys on two tracks; an off-bar key change; no key at all) and a composed song with a modal key change exported with SMF export version 3.

**Acceptance Scenarios**:

1. **Given** a file with C major at tick 0 and a D major key signature at the start of bar 5, **When** it is imported, **Then** the song key is C major and the song has one key change to D major at bar 5 (0-based bar 4), and the import report has no key warning.
2. **Given** a format-1 file whose only key signature (Eb minor) is on track 2 at tick 0, **When** it is imported, **Then** the song key is Eb minor and is marked as declared; C major is not reported as the key.
3. **Given** a file where track 0 says G major and track 2 says A major at tick 0, **When** it is imported, **Then** the key of the lowest-numbered track is kept and the import report carries `import.key_conflict` naming the kept key and the ignored one.
4. **Given** a file with a key signature inside a bar, **When** it is imported, **Then** the key change starts at the next bar line and the import report carries `import.key_misaligned`.
5. **Given** a file without any key signature, **When** it is imported, **Then** the song key is the default C major marked as not declared and no key change is created (no invented key; re-export writes no key signature).
6. **Given** a song in D major with a key change to E dorian at bar 9, exported with SMF export version 3, **When** the file is imported, **Then** the key change is E dorian at bar 9 (the `mg:key` text at the key change is read back), not the parent signature's major or minor key.

---

### User Story 3 - Every MIDI export says what it changed (Priority: P1)

A person or agent exports MIDI from any MidiGenesis path: `midigenesis_ws export --format mid`, `midigenesis generate --out`, `midigenesis midi-export`, `midigenesis mgl compile --out`, `midigenesis_ws album export`, and the MCP export tools `export.midi` and `song.export`. When the written file differs from the stored song (a same-pitch overlap rewritten, a key the key signature cannot name exactly), every path reports the same lines the legacy bundle export reports. The CLIs print them on standard error; the MCP tools return them as result fields.

**Why this priority**: note ends moved and keys approximated without a word contradict "no export silently drops" (MG-648) and the DAW compatibility guide (F3-04, major).

**Independent Test**: `cli.r6_export_report_every_path` runs the four song-taking CLI paths on the RP-178 overlap fixture song (one same-pitch overlap, one approximated key) and compares their report lines with each other, and compares `generate --out` with `midi-export` of the project it saves; `unit.r6_mcp_export_report` calls `export.midi` and `song.export` on the same song and compares the returned report fields with the same lines.

**Acceptance Scenarios**:

1. **Given** the RP-178 overlap fixture song, **When** it is exported with `midigenesis mgl compile --out`, `midigenesis midi-export`, `midigenesis_ws export` and `midigenesis_ws album export`, **Then** each prints on standard error the block `export_report: <file> items=2`, one `midi_rewritten: ...` line, one `midi_key_approximated: ...` line and the counts `export_drop: key_change=1` and `export_drop: same_pitch_overlap=1`, and the `midi_rewritten:`, `midi_key_approximated:` and `export_drop:` lines are identical across all paths.
2. **Given** a generated song with at least one rewrite and one key approximation, **When** `midigenesis generate --out FILE.mid --project FILE.mgproj` writes it, **Then** it prints a non-empty report on standard error whose lines equal those `midigenesis midi-export` prints for the saved project.
3. **Given** the same fixture song (and the hand-made RP-178 overlap score), **When** `export.midi` or `song.export` is called, **Then** the result holds an `export_report` object whose `lines` equal the CLI lines (without the `export_report:` header), with `rewrites` 1 and `key_approximations` 1.
4. **Given** a song with no same-pitch overlap and an exactly representable key, **When** it is exported with any path, **Then** no report line is printed, the MCP `export_report` has empty `lines` and zero counts, and the written MIDI bytes are identical to the bytes written before this feature.
5. **Given** `midigenesis_ws export --json` of the fixture song, **When** it succeeds, **Then** the JSON result also carries the `export_report` object with the same lines.
6. **Given** an export that fails (target exists, bad format), **When** it is refused, **Then** no report is printed and the exit codes are unchanged.

### Edge Cases

- Two markers on the same tick (for example on track 0 and track 2 with the same text): the duplicate with the same text is merged silently (no information is lost); a different text on the same bar is reported `import.marker_unused`.
- A marker before the first note in bar 0: becomes the first section from bar 0.
- A song whose sections leave gaps: on import the gap becomes part of the preceding section (markers carry only starts); recorded as a known limitation.
- A key signature with out-of-range sharps/flats (beyond 7): reported `import.key_unsupported` and ignored.
- An `mg:key` text event without a key signature on the same track and tick, or one that disagrees with it: reported `import.key_text_ignored`, the signature is kept.
- Two key signatures that fall on the same bar after an off-bar one moves to the next bar line: the later one is kept and the other is reported `import.key_conflict`.
- An album with several tracks: each written .mid file gets its own report block, named by file.
- A song with hundreds of rewrites: every rewrite is listed (as the bundle does); the MCP lines list is clipped only by the existing result size limit.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: MIDI import MUST turn every marker (meta event FF 06) of any track into a song section: label = marker text, start bar = the bar of the marker tick, length = up to the next section start or to the end of the song (at least one bar), where the end of the song is the bar line after the file's last event (End Of Track included; an event inside a bar counts that whole bar), type = the label without trailing digits.
- **FR-002**: A marker that is not on a bar line MUST start its section at the next bar line and MUST add `import.marker_misaligned` with the marker's track and tick to the import report.
- **FR-003**: A marker that cannot become a section (empty text, a second marker with a different text on an already used bar, a start at or after the end of the song) MUST be listed in the import report as `import.marker_unused` with track, tick and text, and counted as a dropped meta event; no marker is skipped without a report line.
- **FR-004**: MIDI import MUST read key signatures (FF 59) from every track. The key at tick 0 becomes the song key (declared); every later key becomes a song key change at the bar of its tick.
- **FR-005**: When different keys are given at the same tick, or two keys fall on the same bar, import MUST keep one by a fixed rule (same tick: the lowest track number; same bar from different ticks: the later tick) and MUST add `import.key_conflict` naming the kept and the ignored key.
- **FR-006**: A key signature inside a bar MUST become a key change at the next bar line with `import.key_misaligned`; a key signature with more than 7 sharps or flats MUST be ignored with `import.key_unsupported`.
- **FR-007**: A key signature accompanied on the same track and tick by an `mg:key` text event (SMF export version 3) that agrees with it MUST be imported as the exact key of the text, for the song key and for key changes; a text that does not agree or has no signature MUST be reported `import.key_text_ignored`.
- **FR-008**: When a file has no key signature, import MUST NOT invent one: the song key stays the default and is marked as not declared, and no key change is created.
- **FR-009**: Every MIDI export path (`midigenesis_ws export` in mid format, `midigenesis generate --out`, `midigenesis midi-export`, `midigenesis mgl compile --out`, `midigenesis_ws album export`, the MCP tools `export.midi` and `song.export`) MUST compute the export report of the file it writes: every same-pitch overlap rewrite and every key approximation.
- **FR-010**: The CLI paths MUST print a non-empty report on standard error as: `export_report: <file name> items=<N>`, then one `midi_rewritten: <line>` per rewrite (the same text as the legacy bundle), one `midi_key_approximated: <line>` per key approximation (the same text as the bundle's export_report.json detail), then `export_drop: <kind>=<count>` per kind in name order (the bundle's kinds `key_change` and `same_pitch_overlap`). An empty report prints nothing.
- **FR-011**: The MCP tools `export.midi` and `song.export` MUST return an `export_report` object with `lines` (the report lines of FR-010 without the header), `rewrites` (count) and `key_approximations` (count); the field is always present, empty when nothing changed. Their published output schemas MUST declare it.
- **FR-012**: `midigenesis_ws export --json` in mid format MUST include the same `export_report` object in its JSON result.
- **FR-013**: This feature MUST NOT change the MIDI writer: for every song the written bytes are identical to the bytes before this feature (the export report is computed alongside the writer). A file re-exported after import differs only where import now keeps what it used to drop (markers as sections, key changes, keys off track 0).
- **FR-014**: Exit codes MUST NOT change; a report is informational and an export with a report still succeeds with its usual exit code. No new exit code is introduced.
- **FR-015**: The feature MUST stay offline (zero outbound connections, no provider, 0 USD), keep the musical core free of Qt, and write no credentials or personal data into reports or evidence.

### Key Entities

- **Import report**: the warnings an import returns (code, message, track, tick) plus counts of dropped meta events; gains the marker and key codes above.
- **Song section**: label, type, start bar, bar count (plus energy and tension defaults on import).
- **Song key / key change**: tonic and scale; key changes are positioned by bar.
- **Export report**: the list of same-pitch overlap rewrites and key approximations of one written MIDI file, shown as report lines.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For a composed song with at least 4 sections, export and re-import keep 100% of section labels, start bars and bar counts (0 lost sections).
- **SC-002**: For the hand-made key fixtures, 100% of key signatures in the file are either kept (song key or key change at the expected bar) or listed in the import report; 0 invented keys for the file without a key.
- **SC-003**: 6 of 6 MIDI export paths fed the fixture song (4 CLI, 2 MCP) report its 1 rewrite and 1 key approximation with identical lines, and `generate --out` reports the same lines as `midi-export` of its own saved song; 0 silent paths out of 7.
- **SC-004**: For a song without overlaps and with a major key, 0 bytes differ from the export before this feature and 0 report lines are printed.
- **SC-005**: The four named tests `core.r6_smf_import_markers`, `core.r6_smf_import_key_changes`, `cli.r6_export_report_every_path` and `unit.r6_mcp_export_report` pass in the Release suite, and the full Release suite stays green.

## Assumptions

- The RP-178 overlap fixture song for the CLI paths is an original 8-bar plan (key A lydian, one pad track) whose seed-1 realisation has exactly one same-pitch overlap and one key the signature cannot name; MGL itself refuses hand-written same-pitch overlaps, so the hand-made RP-178 overlap score (notes 60 at ticks 0-480 and 240-720, key D dorian) is used where a score can be built directly (core and MCP tests). `generate --out` makes its own song, so its report is compared with `midi-export` of the project it saves. No copied music.
- Markers carry only section starts; section type, energy and tension are not stored in a MIDI file, so imported sections get the type derived from the label and default energy and tension.
- The studio CLI snapshot output and the legacy `pipeline --out` / `preview --out` are outside the six named paths; they keep their current output (recorded in plan Known issues).
- SMF export version 3 is the current export version; tests that pin bytes name it explicitly.
- Item 3 extends MG-648 under this new id (cycle-time rule 8); MG-648's bundle output is unchanged.
