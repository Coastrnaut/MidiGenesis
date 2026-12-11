# Implementation Plan: Scripted DAW edit and reimport compare

**Branch**: `round8/mg-1088-1090-daw` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

Two separable parts. **Part A (host-free, implemented now)**: an independent program `mg_oracle_daw_delta BEFORE AFTER
EDIT [--ppq N]` computes the expected after notes from the before report and the edit description and compares them, the
markers and the track names with the after report; CTest `daw.edit_delta` runs it on the MG-1088 odd-meter report, a
committed edited report and five planted negatives. **Part B (host step, owner, not implemented before the REAPER
install)**: an edit mode in `tools/daw/reaper_import_check.lua` (MIDI_GetNote / MIDI_SetNote / MIDI_Sort on a scratch
import, before and after reports), an owner script `cmake/owner/reaper_roundtrip.cmake` (import, scripted edit, host
Export Project MIDI (scripted; `unavailable` if the host cannot script it, never a manual step), reimport, Part A checks, record with host version and hashes; SKIPPED exit 4
without REAPER). Part B's tasks stay open after analyze, per the lead's brief.

## Technical Context

**Language/Version**: C++20 (standard library), CMake script driver; Part B: ReaScript Lua (host-required exception), CMake owner script
**Primary Dependencies**: `tests/oracles/metric_family/json.{h,cpp}`; `mg_add_oracle_target`
**Storage**: report files (read only)
**Testing**: CTest `daw.edit_delta`; targeted `^daw\.`, `^(governance|docs)\.`
**Target Platform**: Windows x64 of record; portable C++
**Project Type**: native test tool (Part A); owner host automation (Part B)
**Performance Goals**: < 60 s (SC-004)
**Constraints**: Part A touches only `tests/daw/` (and `tests/fixtures/pins-manifest.json` only if a hash literal is added: none planned); no DAW,
network or evidence access; Part B never runs in a gate, CI or the paid window, never downloads, never opens a user project
**Scale/Scope**: 16-note report pair, 5 planted cases

## Constitution Check

| Principle | Status |
|-----------|--------|
| I Native toolchains | Pass: C++/CMake; Lua only as the existing host-required exception (Part B). |
| II Offline | Pass: no network; Part B starts only a given local REAPER. |
| IV Verified MIDI correctness | Pass: expected delta computed independently of the host. |
| V Test-first | Pass: committed pair and planted rows before the program. |
| VI No unsupported claims | Pass: host roundtrip "not run"; no tested-in-REAPER/Live wording. |

Post-design re-check: Pass.

## Project Structure

```text
tests/daw/
├── delta_check.cpp            # Part A program (oracle family)
├── EditDelta.cmake            # driver
├── delta_planted.txt          # name|before|edit|old|new|fragment
└── fixtures/delta/after.json  # MG-1088 odd_meter report with Keys note 0 pitch 60 -> 61
tools/daw/reaper_import_check.lua        # Part B: MG_REAPER_EDIT mode (owner step, not implemented yet)
cmake/owner/reaper_roundtrip.cmake       # Part B: owner roundtrip script (not implemented yet)
```

## Design (Part A)

1. Parse args; EDIT `none` or `TRACK:INDEX:FIELD:AMOUNT` parsed from the right; usage errors exit 2.
2. Read both reports (`schema_version` 2 else "not a schema 2 report", exit 1). Per track (by name, in order): notes as
   (channel, pitch, velocity, start tick, end tick, muted/off-grid flag) with the MG-1088 tick rule.
3. Sort the before track's notes by (start, pitch, end, velocity, channel); apply the edit to note INDEX; range checks
   (exit 2). Expected = edited multiset.
4. Compare expected with the after track as sorted multisets: `TRACK: expected note missing in after: ...`,
   `TRACK: after note not expected: ...`; when the edited note is missing add `expected edit not found: TRACK note I FIELD
   old -> new`. Markers (qn, bpm, timesig), the track name list and each track's `event_list` (multiset) compared; differences listed.
5. Output `edit agree` or `edit DIFFER - lines`, then `edit delta: tracks=N notes=M differ=D`.

## Design (Part B, owner step)

- Lua: when `MG_REAPER_EDIT` is set, after import write the before report, pick note 0 of the first track with notes
  (sorted as above), `MIDI_SetNote` pitch ±1, `MIDI_Sort`, write the after report, then run the host's Export Project MIDI
  action to the given path if the host version supports it scripted, else stop and record the export `unavailable`
  (no manual export; amendment 001-no-manual-daw.md).
- Owner script: REAPER path given (-DREAPER), else SKIPPED exit 4; runs the scratch import+edit, then a second
  reaper_import run on the exported file; runs Part A twice (before/after with the edit, after/reimport with `none`);
  writes `roundtrip-record.json` (host version, edit, export method, SHA-256 of input, export and three reports).

## Complexity Tracking

| Deviation | Why | Simpler alternative rejected |
|-----------|-----|------------------------------|
| Part A in `tests/daw/` (plan entry lists only host files) | host-free check must be testable without REAPER, beside MG-1088/1089 fixtures | putting it in the Lua: untestable without the host |
