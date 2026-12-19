# Implementation Plan: chart-import keeps sections, title and names; no trailing empty bar

**Branch**: `feat/mg-3728-import-fidelity` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

The importer reads marker events as section starts, track 0's name as the title and each track's name as its lane's
exported name, and stops laying bars past the last onset when the remaining note ends and map events fit the export's
four-quarter tail. The chart format gains one optional LANE option, `name="TEXT"`; the expander uses it as the lane's
track name and, in MAP charts only, lets TAKE notes ring past their section's end (into later sections, and up to four
quarters past the song end). Amended after Music's test-drive (clarification session 2026-12-19 (b)): section starts
sit exactly at the marker bars; a note sounding across a start stays in the earlier TAKE and is counted.

## Technical Context

**Language/Version**: C++20, CMake presets
**Primary Dependencies**: mg_core (src/mgl, src/midi); Qt-free, no I/O
**Testing**: CTest `core.chart_import` (planted SMF bytes), `cli.chart_import` unchanged
**Target Platform**: Windows x64 of record; Linux, macOS development
**Project Type**: library + CLI + MCP tool (same core)
**Performance Goals**: MG-3714's 10,000 notes under 5 s still holds
**Constraints**: charts without `name=` and without MAP lines build byte-identically; reruns byte-identical
**Scale/Scope**: four source files, one test file

## Constitution Check

- I C++/CMake only: PASS. II Qt-free deterministic core: PASS (all orderings fixed). IV MIDI correctness: the
  self-check is unchanged and still refuses any note, program or map difference: PASS. V own tests only: PASS.
  VI no claims beyond planted tests; real-song counts are Music's and research's: PASS. VII planted fixtures only: PASS.

## Project Structure

```text
include/midigenesis/mgl/chart.h   LaneMidi::name
src/mgl/chart_reader.cpp          LANE name="..." (last option)
src/mgl/chart_expand.cpp          lane track name from LANE name=; last-section TAKE overhang (MAP charts)
src/mgl/chart_import.cpp          markers -> sections, title, name=, bar layout, name and marker accounting
tests/mgl/chart_import_check.cpp  planted AC-1..AC-4, research cases, SC-006 (anticipations, off-grid, two on one bar)
```

## Design

1. Reading: collect FF06 markers (tick, track, index, text) instead of counting them as text_dropped; keep every FF03
   per track (first counts; later ones counted dropped at once).
2. Bars: `needOn` = last onset + 1; `tail` = 4 * PPQ. Lay bars for `needOn`; if a note end or map tick lies after the
   song end + tail, lay bars for the full need as in MG-3714. layBars no longer adds a bar for a time signature exactly
   on the final bar line (a signature inside the last bar still makes the bars plain containers).
3. Sections (amended, session 2026-12-19 (b)): bars are laid to cover the last onset and every marker tick (FR-011).
   Each marker -> its bar if on a bar line, else the nearest bar line (earlier on a tie, earlier when the later is the
   song end) with `marker_moved` per marker. Markers on an already-taken bar line -> `markers_merged` loss (the first
   keeps bar and name). Starts never move for a crossing note; each note sounding across a section start counts
   `notes_cross_section`. Leading bars "Part 1"; each segment still split by the MG-3714 greedy free-line rule (pieces
   "Name 2", ...; `no_section_cut` unchanged). No markers: MG-3714 behaviour plus `no_markers`.
4. Title: track 0's first non-empty name, quotes and line breaks removed, cut to 200 bytes; else options.title and
   `no_title`. `ImportOptions::title` becomes empty by default (empty = from the file, fallback "Imported MIDI").
5. Names: `name="..."` on a primary lane when the source name (cleaned) differs from the dialect name. Name accounting
   per FR-010.
6. Expander: `bl.info.trackName = name` when set. TAKE end check (amended): in a chart with MAP lines the per-section
   check is skipped and, after all sections are built, every literal note must end at most 4*PPQ after the song end
   (else "TAKE exceeds section"); every other chart keeps the per-section check unchanged (byte-identical builds).
7. docs/cli/README.md: list the report codes notes_cross_section and markers_merged if the codes are listed there.

## Complexity Tracking

None.
