# Feature Specification: Chart write: explicit empty TAKE (silence and hook-deletion edits) (MG-3673)

**Feature Branch**: `feat/mg-3673-factory-next`

**Created**: 2026-12-17

**Status**: Draft

**Input**: Research R7 deviation 6 (chart-write findings, 2026-12-17). The chart writer refuses an emptied section (`chart.write.notes`, "Supply 1 to 4096 note records"), and the chart grammar needs at least one note group per `TAKE`. Silence and hook-deletion edits, which the factory post-step and the no-LLM conformance companion need, therefore cannot be written. Predecessor: MG-3644.

## Background

A chart's `TAKE LANE preserve ...` line replaces one lane's notes in one section with explicit notes. In preserve mode the notes that cross the section's edges (locked notes) are kept as they are. An edit that removes every note a lane starts in a section (a silence, or deleting a hook) cannot be written today, because:
- chart-write refuses an empty note list, which also protects against a caller sending an empty list by mistake;
- a TAKE line with no notes does not read.

This feature adds an explicit empty take. It is a deliberate request that cannot happen by accident, and it uses the same checks as every other write.

## Clarifications

### Session 2026-12-17

- Q: How is the empty take written in a chart? → A: `TAKE LANE preserve empty`, optionally with the lane's existing `order N k1..kN` clause before `empty` (`TAKE LANE preserve order N ... empty`), so a lane's same-tick order is kept when its ordered take is emptied. (Lead decision, reversible.)
- Q: How is it version-gated? → A: Two ways. (1) A chart reads the empty form only when it declares `CHART 3` or later; `CHART 2` and version-1 charts refuse it with a read error. (2) Readers built before this feature refuse the line, because it has no note groups, so no old reader can misread it as something else. (Lead decision, reversible.)
- Q: How does a caller ask for it? → A: In the chart-write request, `"empty": true` with an empty `notes` list (or `notes` omitted). It requires preserve mode (an intact preserve extraction with `locked_notes` and `scope_sha256`). Without `empty: true`, an empty or missing note list is still refused with `chart.write.notes`. (Lead decision, reversible.)
- Q: How are removals reported? → A: As for every write, `removed` lists every note taken out. An empty write also returns `emptied`: one entry per removed note with its 1-based index in the extraction, pitch, onset (section-relative start), duration and velocity. (Lead decision, reversible.)
- Q: Does chart-replace (MG-3644) use it? → A: Not in this feature; chart-replace keeps refusing a section that would end empty. A later id may adopt the empty take there. (Lead decision, reversible.)

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Silence a lane in one section (Priority: P1)

A post-step or a person removes every note a lane starts in one section (a silence, or a hook deletion). Notes that cross the section's edges stay. Every removed note is reported, and the rest of the song's MIDI is unchanged.

**Why this priority**: This is the edit R7 could not express. The factory post-step and the conformance companion need it.

**Independent Test**: On a synthetic CHART 3 chart, extract one section of a lane in preserve mode and write it with `empty: true`. Check the written line, the removals and the locked notes, and check that the MIDI of every other lane and section is byte-identical.

**Acceptance Scenarios**:

1. **Given** a preserve extraction of section s of lane L in a CHART 3 chart, **When** it is written with `empty: true` and no notes, **Then** section s carries `TAKE L preserve empty`, the lane starts no note in section s, `removed` and `emptied` list every extracted note, and the write passes the protected-MIDI check.
2. **Given** a note of lane L that starts before section s and sounds into it (a locked note), **When** section s is emptied, **Then** that note keeps its start, length, pitch and velocity.
3. **Given** the emptied chart, **When** it is read and built again, **Then** it gives the same MIDI, and extracting the section again fails with `chart.extract.notes`, because nothing is left to edit.

---

### User Story 2 - Accidental empty writes are still refused (Priority: P1)

**Why this priority**: An empty list must never silently delete a section.

**Independent Test**: Send each malformed request and check the code; no source is returned.

**Acceptance Scenarios**:

1. **Given** a write with `notes: []` and no `empty`, **When** it runs, **Then** it is refused with `chart.write.notes`.
2. **Given** `empty: true` with notes, **When** it runs, **Then** it is refused with `chart.write.empty`.
3. **Given** `empty: true` without preserve mode, or on a new chart (no source), **When** it runs, **Then** it is refused with `chart.write.empty`.
4. **Given** `empty: true` on a CHART 2 or version-1 base, **When** it runs, **Then** it is refused with `chart.write.version`.

---

### User Story 3 - Version gate in the reader (Priority: P1)

**Why this priority**: Old charts must behave exactly as before, and a version that cannot express the form must refuse it.

**Independent Test**: Read a chart with the empty form under CHART 3 (accepted) and CHART 2 (refused). Check that every existing chart test and golden still passes.

**Acceptance Scenarios**:

1. **Given** `TAKE BASS preserve empty` under `CHART 3`, **When** it is read, **Then** it is accepted as an empty preserve take.
2. **Given** the same line under `CHART 2` or with no CHART line, **When** it is read, **Then** it is refused with a read error that names CHART 3.
3. **Given** `TAKE BASS empty` (no preserve), or `empty` followed by note groups, **When** it is read, **Then** it is refused.

### Edge Cases

- An empty take on a lane with a pinned order keeps the order clause, so other sections' same-tick order is unchanged.
- Emptying a section whose lane already has no editable notes: the extraction itself already refuses (`chart.extract.notes`), so there is nothing to empty.
- The section table lists every lane that has a take in the section, so an emptied lane is still listed for that section; this table is a read-out only and does not change the MIDI.
- MCP `chart.write` and CLI `chart-write` take the same request. The CLI also has `--empty`, which sets `empty: true` and replaces the request's notes with an empty list (refused with `--notes-from-midi`).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The chart reader MUST accept `TAKE LANE preserve [order N k1..kN] empty` as a take with no notes, only in charts that declare `CHART 3` or later. It MUST refuse the form in earlier versions, without `preserve`, or with note groups after `empty`.
- **FR-002**: The builder MUST treat an empty take like any preserve take: the lane's notes that start and end inside the section are dropped, notes that cross the section's edges are kept unchanged, and no new note is added.
- **FR-003**: The chart-write request MUST accept `empty: true` with `notes` empty or absent. It is refused with `chart.write.empty` when notes are given, when preserve mode is missing, or for a new chart, and with `chart.write.version` when the base chart is not CHART 3 or later.
- **FR-004**: Without `empty: true`, an empty or missing note list MUST still be refused with `chart.write.notes`.
- **FR-005**: An empty write MUST write exactly one line, `TAKE LANE preserve [order ...] empty`, either replacing the lane's existing take in that section or inserted after the section line. It MUST run the same readback, locked-note, protection and protected-MIDI checks as every write.
- **FR-006**: An empty write MUST report every removed note in `removed` and in `emptied` (index from 1 in the extraction, pitch, onset, duration, velocity), and `note_count` 0.
- **FR-007**: The MCP `chart.write` tool MUST accept `empty` and an empty `notes` list, and return `emptied`. `chart.morph` MUST NOT accept `empty`. The CLI `chart-write` MUST accept `--empty`.
- **FR-008**: Charts without the empty form MUST read, build and write exactly as before (byte-identical MIDI and unchanged goldens).

### Key Entities

- **Empty take**: a preserve TAKE line with no notes, optionally carrying the lane's order clause.
- **Emptied list**: the removal report of an empty write.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the synthetic fixture, an empty write removes every editable note of the section, keeps every locked note, and leaves the MIDI of every other lane and section byte-identical.
- **SC-002**: Every accidental or malformed empty request in User Story 2 is refused with its code.
- **SC-003**: The reader accepts the empty form under CHART 3 and refuses it under CHART 2 and version 1.
- **SC-004**: All existing chart tests (core and MCP chart_write, format3, lossless, protection) still pass.

## Assumptions

- Preserve-mode extraction (`chart.extract` with `boundary_policy: preserve`) is how callers get `locked_notes` and `scope_sha256`.
- Tests use synthetic charts only.
