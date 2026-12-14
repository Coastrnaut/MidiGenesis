# Implementation Plan: 32-lane identity and channel plan wired into export, import and MCP

**Branch**: `feat/mg-3588-3592-proof-d` | **Date**: 2026-12-14 | **Spec**: [spec.md](spec.md)

## Summary

One Qt-free export entry (`exportMidiPlanned`) runs `planChannels` (MG-3582) on every MIDI export, keeps document
channels where they do not clash, writes one file per used port with `portSongs`, and returns an export report. The CLI,
the studio and MCP export call it. SMF import records each track's source port and channel. A shared lane resolver
(`findLane`, MG-3580) is used by every MCP tool with a track field, refusing ambiguous bare names. Layout and chart
creation call `declareLanes` (MG-3581).

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core (export/channel_plan, core/lanes, midi/smf, midi/song_open, export/lane_export), mg_mcp
(track-field tools), midigenesis CLI (export command options), mg_gui (export dialog)
**Storage**: MIDI files; project documents (source routes on tracks)
**Testing**: Qt-free `core.export_planned` (goldens byte-identical, 32-lane one/two ports, needs_ports, invalid, report),
`midi.import_source_routes` (port/channel recorded, replay hash equal), `mcp.lane_id_fields` (registry: every track
field accepts id:<n>; ambiguous/unknown), CLI `cli.export_ports` (golden), GUI export dialog choice (offscreen)
**Target Platform**: Windows x64 of record; Linux and macOS compile
**Project Type**: desktop app + CLI + MCP + libraries
**Performance Goals**: plan adds under 10 ms to a 32-lane export
**Constraints**: byte-identical existing exports and proof A corpus; 256-track read limit unchanged; Qt-free core
**Scale/Scope**: up to 256 lanes read, 32 lanes exercised

## Constitution Check

- IV Verified MIDI correctness: pass (no silent clashes; byte-identity pinned by goldens and proof A).
- II Deterministic core: pass (plan deterministic in song order).
- Preserve fixture hashes: pass (no golden changes allowed; any change fails the feature).
- Qt-free mg_core: pass.

Post-design re-check: pass.

## Project Structure

```text
specs/3591-mg-3591-lane-channel-wiring/ plan.md research.md data-model.md quickstart.md contracts/export-planned.md tasks.md
```

```text
include/midigenesis/export/export_planned.h   NEW  exportMidiPlanned(song, options) -> files + ExportReport
src/export/export_planned.cpp                 NEW
src/midi/smf.cpp / src/midi/song_open.cpp     EDIT import records Track::sourcePort (port meta FF 21 when present, else 0) and sourceChannel (first channel event)
src/cli/main.cpp (export command)             EDIT --ports N, --no-source-routes; prints the report
src/mcp/tools/export_tools.cpp                EDIT ports, keep_source_routes arguments; returns report and file names
src/gui/ (export dialog)                      EDIT "Split across files when needed" and "Keep source routes" choices; report view
src/mcp/tools/*_tools.cpp (track fields)      EDIT resolve tracks with findLane; lane.ambiguous, lane.unknown
src/arrange or src/workspace (layout, chart import) EDIT declareLanes for layouts and chart projects
tests/export/test_export_planned.cpp          NEW  core.export_planned
tests/midi/test_import_source_routes.cpp      NEW  midi.import_source_routes
tests/mcp/test_lane_id_fields.cpp             NEW  mcp.lane_id_fields
```

**Structure Decision**: one export entry so the three front ends cannot diverge.

## Complexity Tracking

None.
