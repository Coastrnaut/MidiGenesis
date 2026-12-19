# Implementation Plan: chart-import keeps sections, title and names; no trailing empty bar

**Branch**: `feat/mg-3728-import-fidelity` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

The importer reads marker events as section starts, track 0's name as the title and each track's name as its lane's
exported name, and stops laying bars past the last onset when the remaining note ends and map events fit the export's
four-quarter tail. The chart format gains one optional LANE option, `name="TEXT"`; the expander uses it as the lane's
track name and, in MAP charts only, lets last-section TAKE notes ring past the song end by up to four quarters.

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
tests/mgl/chart_import_check.cpp  planted AC-1..AC-4 and research cases
```

## Design

1. Reading: collect FF06 markers (tick, track, index, text) instead of counting them as text_dropped; keep every FF03
   per track (first counts; later ones counted dropped at once).
2. Bars: `needOn` = last onset + 1; `tail` = 4 * PPQ. Lay bars for `needOn`; if a note end or map tick lies after the
   song end + tail, lay bars for the full need as in MG-3714. layBars no longer adds a bar for a time signature exactly
   on the final bar line (a signature inside the last bar still makes the bars plain containers).
3. Sections: marker starts -> nearest bar line (marker_moved) -> nearest free bar line strictly between neighbours
   (else markers_dropped) -> segments; leading bars "Part 1"; each segment cut by the MG-3714 greedy rule, pieces after
   the first named "Name 2", ... . No markers: MG-3714 behaviour plus `no_markers`.
4. Title: track 0's first non-empty name, quotes and line breaks removed, cut to 200 bytes; else options.title and
   `no_title`. `ImportOptions::title` becomes empty by default (empty = from the file, fallback "Imported MIDI").
5. Names: `name="..."` on a primary lane when the source name (cleaned) differs from the dialect name. Name accounting
   per FR-010.
6. Expander: `bl.info.trackName = name` when set; in the TAKE loop the end check becomes `<= section length + 4*PPQ`
   when the chart has MAP lines and the section is the last one.

## Complexity Tracking

None.
