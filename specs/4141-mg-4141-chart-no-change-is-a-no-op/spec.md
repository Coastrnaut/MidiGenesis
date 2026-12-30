# Feature Specification: a chart edit that changes no note is a no-op in the writer (MG-4141)

**Feature Branch**: `fix/cli-chart-faults`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Fault from the re-check of passed features (2026-12-22), predecessor MG-3752. An edit that adds and removes
no note gets the parent's bytes back only in the command line, after the writer has built and checked a rewritten
candidate that is never written. Ledger acceptance: AC-1 source_sha256 and midi_sha256 of the receipt equal the written
file (the MIDI: its export with the chart's own credit line, see Session 2026-12-23), also with a protection record [planted: today's receipt]; AC-2 a chart just under the size limit takes
`--transpose 0`; AC-3 MCP `chart.write` and `chart.morph` have the same rule and the overlap note; AC-4 tests for the
`chart-morph` no-op, its overlap note, overlaps the parent already had, and drum lanes.

## Fault confirmed

Read on fb5dd0b012 (merged into the branch at ef8d378849):

- src/cli/main.cpp:2696-2705: `chart-write` and `chart-morph` decide "no note added or removed" after the writer
  returns, then replace `source`, `source_sha256` and the trace's `after_sha256` with the parent's. The `receipt`
  (src/mgl/chart_writer.cpp:1332-1335, written when a protection record is given) keeps `source_sha256` and
  `midi_sha256` of the rewritten candidate, bytes that are never written.
- src/mgl/chart_writer.cpp:1162 (size limit), 1277-1282 (unchanged notes must reproduce identical MIDI) and the
  `chart.write.overlap` refusal on the written rows all run on that candidate, so they can refuse an edit whose result
  would be the parent itself: a parent just under 262144 bytes, a parent whose rewritten TAKE line orders events
  differently, a parent that already has two same-pitch notes overlapping.
- src/mcp/tools/mgl_tools.cpp:944-950 and 993-999: MCP `chart.write` and `chart.morph` return the writer's result as
  it is: no no-op rule, no `unchanged` field and no register-overlap note.

## Clarifications

### Session 2026-12-22

- Q: Where does the rule live? → A: In the writer (Qt-free core), behind the entry points that the command line and the
  MCP tools call for an edit, so both get the same result; `chart-replace` and the no-LLM generator keep today's writer
  path, so their written bytes do not change.
- Q: What is "changes no note"? → A: the edit's final notes of the section, compared as a list of {start, duration,
  pitch, velocity} after sorting, equal the parent's notes of that lane in that section (the same rule that today gives
  empty `added` and `removed`). Notes that cross the section's edges (locked notes) are compared as today
  (`locked_notes` must still match).
- Q: Which checks still run on a no-op? → A: every check on the request and on the parent (stale source, scope,
  note fields, locked notes, protection record, base readable) as today; the checks on the candidate text (size,
  identity, overlap of the written rows, readback, checker) run on the parent's text, which is what is written.
- Q: The overlap note for MCP? → A: the writer returns `register_overlaps` (the MG-3752 list) for an edit that changes
  notes, on both paths; the command line prints its note from that list, and MCP returns it in the result. A no-op has
  no `register_overlaps`. The MCP input and output schemas stay as they are (the output schema is open).
- Q: Drum lanes? → A: a no-op on a drum lane keeps the parent's bytes like any lane; drum lanes never get an overlap
  note (as in MG-3752).
- Q: Is `register_overlaps` present when the edit makes no new overlap? → A: No (recommended: as the command line
  today); the field is present only with at least one entry, and never on a no-op.
- Q: Does an edit that makes two notes of one pitch overlap stay refused? → A: Yes (recommended: today's
  `chart.write.overlap` refusal is unchanged for every edit that changes notes; only a no-op is exempt, because nothing
  is written).
- Q: What does the edit trace of a no-op say? → A: (recommended) it is the trace of the parent against itself:
  `after_sha256` is the parent's hash, with no added or removed occurrences, as the command line reports today.

### Session 2026-12-23

- Q: Which MIDI does the receipt's `midi_sha256` name? → A (lead decision 2026-12-23): the export of the written file with the
  chart's own credit line, as before this feature. Plain `midi-export` writes "MG Chart" as its credit, so its hash is another
  one. For a funk chart the command is `midi-export W --dialect funk --credit "Composed by Claude, 2026-12-13" --out F.mid`.
  The receipt does not change.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The receipt names the bytes that were written (Priority: P1)

A person writes an unchanged section with a protection record and keeps the receipt; the receipt's hashes are the
hashes of the chart file and its MIDI export.

**Why this priority**: a receipt with hashes of bytes that were never written breaks every later lineage check.

**Independent Test**: `chart-write` with a protection record and `--transpose 0`, then `midi-export` of the written
file; compare the receipt with both files.

**Acceptance Scenarios**:

1. **Given** funk-002, an extraction of BASS section 3 and a protection record for it, **When** `chart-write ...
   --transpose 0 --out W` runs, **Then** it exits 0, `unchanged` is true, and the receipt's `source_sha256` equals the
   SHA-256 of W (and of the parent) and its `midi_sha256` equals the SHA-256 of the MIDI that `midi-export W --dialect funk --credit
   "Composed by Claude, 2026-12-13"` writes (the chart's own credit line). Planted: today's code keeps the candidate's hashes and fails this.
2. **Given** the same without a protection record, **When** it runs, **Then** W has the parent's bytes and
   `source_sha256` names them (MG-3752 behaviour kept).

---

### User Story 2 - A no-op is not refused by checks on a text that is never written (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a chart of 262000 to 262144 bytes whose rewritten TAKE line would pass 262144 bytes, **When**
   `chart-write --transpose 0` runs on one of its sections, **Then** it exits 0 and writes the parent's bytes. Planted:
   today's code refuses with `chart.write.size`.
2. **Given** a chart whose two patterns of one lane overlap on the same pitch (the reader ends the first note before the
   second starts, so the read notes don't overlap), **When** the unchanged extraction is written, **Then** it exits 0
   with the parent's bytes; an edit that makes the first note reach into the second is refused with
   `chart.write.overlap`. (Corrected 2026-12-23: the first text said that such a lane holds overlapping notes and that
   every edit of it is refused; the test showed that neither is so.)

---

### User Story 3 - MCP has the same rule and the overlap note (Priority: P1)

**Acceptance Scenarios**:

1. **Given** the MCP server over stdio and an intact extraction, **When** `chart.write` is called with `transpose` 0,
   **Then** the result's `source` is the parent's text, `source_sha256` its hash and `unchanged` true. Planted: today's
   tool returns the rewritten candidate.
2. **When** `chart.write` moves BASS section 2 up an octave, **Then** the result holds `register_overlaps` with the
   lanes and bars that the command line prints as its note. Planted: today's tool returns no `register_overlaps`.
3. **When** `chart.morph` is called with changes equal to the current values, **Then** it is a no-op with the parent's
   text, as on the command line. Planted: today's tool returns the rewritten candidate.

---

### User Story 4 - chart-morph and drum lanes (Priority: P2)

**Acceptance Scenarios**:

1. **Given** funk-002, **When** `chart-morph --policy {"transpose":0}` is previewed and then written with its approval,
   **Then** the written file has the parent's bytes, the approval hash is the parent's hash and stderr has no note.
2. **When** `chart-morph` raises BASS section 2 an octave, **Then** stderr has the register note.
3. **Given** a chart where BASS section 2 already shares its register with other lanes (BASS raised an octave), **When**
   a velocity-only `chart-morph` of BASS section 2 is written, **Then** no overlap note is printed and the reply has no
   `register_overlaps` (register overlaps the parent already had are not new).
4. **Given** a drum lane (KICK), **When** its unchanged extraction is written, **Then** the parent's bytes are kept and
   no overlap note is printed; a real KICK edit prints no overlap note either.

### Edge Cases

- An edit of a section whose lane has no TAKE yet and no notes, written with no notes: no-op, nothing is inserted.
- A new chart (no parent): the rule does not apply.
- A no-op with a stale `source_sha256`, wrong `locked_notes` or a changed protection record is refused as today.
- `chart-replace` and the no-LLM generator call the writer without the rule: their output bytes stay as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For an edit of an existing chart through `chart-write`, `chart-morph`, MCP `chart.write` or MCP
  `chart.morph` whose final section notes equal the parent's, the result's `source` MUST be the parent's text, with
  `source_sha256` its hash and `unchanged` true.
- **FR-002**: The receipt of such an edit MUST hold the SHA-256 of the parent's text and of the MIDI made from it.
- **FR-003**: The size, identity, written-row overlap, readback and checker checks MUST run on the text that is
  returned, so a no-op is never refused by them; every request and parent check MUST still run, and an edit that
  changes notes keeps every refusal it has today. The edit trace of a no-op has the parent's hash as `after_sha256`.
- **FR-004**: For an edit that changes notes, the result MUST hold `register_overlaps` (lane, with, bars) when the edit
  makes the lane share a register with another pitched lane where the parent did not, and no such field otherwise; the command line MUST print its
  note from that list, unchanged in wording; drum lanes are never compared.
- **FR-005**: The written bytes of every existing chart export, written chart and `chart-replace` result of the
  branch byte corpus MUST stay as on fb5dd0b012; `chart-replace` and the no-LLM generator keep today's writer path.
- **FR-006**: The MGL grammar and the MCP tool schemas MUST NOT change.

### Key Entities

- **Edit result**: the writer's JSON (`source`, `source_sha256`, `added`, `removed`, `receipt`, `edit_trace`, and now
  `unchanged` and `register_overlaps` from the writer).

## Success Criteria *(mandatory)*

- **SC-001**: In every no-op case of the tests (write with and without protection, morph, drum lane, near-limit chart,
  parent with overlaps), the written file's SHA-256 equals the parent's, `source_sha256` and the receipt's
  `source_sha256` equal it too, and the receipt's `midi_sha256` equals the SHA-256 of the written file's MIDI export with
  the chart's own credit line. On the code of fb5dd0b012 the case with a protection record and the near-limit case fail.
- **SC-002**: The MCP no-op and overlap cases give the same `source_sha256`, `unchanged` and `register_overlaps` as the
  command line for the same request.
- **SC-003**: `cli.cli_faults_bytes` stays equal to its fb5dd0b012 recording.

## Traceability

AC-1 → US1, FR-001, FR-002, SC-001. AC-2 → US2.1, FR-003. AC-3 → US3, FR-001, FR-004, SC-002. AC-4 → US2.2, US4 (morph no-op, its note, register overlaps the parent already had, drum lanes), SC-001.
Byte rule → FR-005, SC-003.

## Assumptions

- The MCP output schemas do not forbid extra fields, so `unchanged` and `register_overlaps` need no schema change.
- The near-limit chart is made by the test from funk-002 with comment padding; no new fixture file is needed.
