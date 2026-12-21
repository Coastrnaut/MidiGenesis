# Feature Specification: MG-1492 Drum fill before a section, previewed and undoable

**Feature**: `1492-mg-1492-evaluation-rhythm-musician-create` · **Created**: 2026-12-12 · **Status**: Implemented for the AI route (MCP tool `rhythm.apply`)
**Input**: ledger AC-1 of MG-1492; lead direction 2026-12-12 21:19 EST ("exists partly: `tr_drum_fill`, MCP `rhythm.fill`").

## User Scenarios & Testing

### User Story 1 (Priority: P1)

As a musician (or the AI working for one) I want to put a drum fill in the last bar before a section, see it before it
is kept, and undo it exactly.

**Acceptance Scenarios**:

1. **Given** an opened project, **When** `rhythm.apply` is called with `fill_before: <section>` and strategy `tr_drum_fill`, **Then** a candidate (preview) is created and the opened project is unchanged.
2. **Given** that candidate, **Then** only the drum track's notes in the one bar before the section differ; every other bar and track is identical and the track keeps its engine.
3. **Given** that candidate, **When** `edit.undo` is called, **Then** the opened project's exact revision is restored and the candidate is gone.
4. **Given** that the previewed change was kept, **When** it is undone, **Then** the song has the exact revision and drum notes from before the fill.

### Edge Cases

- `fill_before` names the first section (no bar before it) or an unknown section: refused (`mcp.rhythm.fill_section`), nothing written.
- `fill_before` together with `section` or `from_bar`/`to_bar`: refused (`mcp.generator.region`).
- A section override that selects another engine in that bar: refused as for any region (`mcp.generator.section_override`).
- A locked drum track or locked notes: kept by the transaction (`mgl.tx.locked_track`).

## Requirements

- **FR-001**: `rhythm.apply` accepts `fill_before` (a section name); the region is the single bar just before that section.
- **FR-002**: The track's plan engine is restored after the bar is regenerated, so only that bar changes.
- **FR-003**: The result is a candidate only (preview); committing goes through the existing promotion path; `edit.undo` restores the parent state exactly, and undoing a kept fill does the same.
- **FR-004**: Provenance names `from_bar` = `to_bar` = the fill bar.
- **FR-005**: Nothing outside the drum track's fill bar may change: no other bar, track, meter, section or length.

## Success Criteria

- **SC-001**: `backlog.cap_0161.ac01_drum_fill_last_bar_only` passes, and fails when the fill reaches earlier bars.
- **SC-002**: Existing `rhythm.apply` behaviour with `section` or `from_bar`/`to_bar` is unchanged.

## Clarifications

### Session 2026-12-12

- Q: Which route first? → A: MCP (the AI's route), in `rhythm_tools.cpp` (lead's group 4 files); the window route is outside this feature (see Out of scope).
- Q: Must the strategy be `tr_drum_fill`? → A: no; any drum strategy is allowed, `tr_drum_fill` is the documented choice for a fill.

## Out of scope

- A button in the studio window. The acceptance names the behaviour, not the window; the window has no "insert fill"
  today. Proposed as its own feature: "The studio window can insert a drum fill before the selected section: the piano
  roll shows it as a preview, Keep stores one revision, Discard leaves the song, Undo restores the exact revision."
  Test `gui.insert_fill_preview_keep_undo` [fail: the fill is stored before Keep, or Undo leaves notes of the fill].

## Assumptions

- "Boundary" is the start of a named section of the plan; the fill bar is the last bar before it.
- The tool works offline on the opened session; it sends nothing and stores nothing by itself.
