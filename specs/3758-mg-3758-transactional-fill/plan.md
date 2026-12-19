# Implementation Plan: transactional fill into the next section

**Branch**: `feat/mg-3756-3761-mgl-arrange` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

A core builder `fillTransaction` turns a fill request (track, section, bars, seed, strategy) into one MGL patch transaction: set the fill strategy, regenerate the window bars, set the track's engine back. It refuses locked notes in the window before anything runs; the transaction refuses locked tracks and sections. `mgl fill` applies it like `mgl patch` and prints the receipt; undo is the transaction's own exact snapshot.

## Technical Context

**Language/Version**: C++20, CMake presets
**Primary Dependencies**: mg_core (src/mgl, src/generators); Qt-free, no I/O in core
**Testing**: CTest `core.mgl_arrange_group` subcases (planted plans in the test source) and `cli.mgl_*` cases
**Target Platform**: Windows x64 of record; Linux, macOS development
**Project Type**: library + CLI
**Constraints**: bars outside the window keep every note (ids included); the project is unchanged on any refusal
**Scale/Scope**: a few source files, one test file

## Constitution Check

- I C++/CMake only: PASS. II Qt-free deterministic core: PASS (core code in src/mgl, no Qt, no I/O; same seed, same
  bytes). III modular, opt-in: PASS. IV MIDI correctness: compiled songs still pass the score validator: PASS.
  V own tests only (feature regexes, cli mgl suite): PASS. VI no quality claim; contrast and endings are described, not
  scored: PASS. VII planted fixtures only, no copied music: PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

```text
include/midigenesis/mgl/fill.h       FillRequest, FillWindow, fillWindow(), fillTransaction()
src/mgl/fill.cpp                      builder and lock check
src/cli/mgl_cli.cpp                   mgl fill
tests/core_standalone/mgl_arrange_group_check.cpp, tests/mgl/CMakeLists.txt
```

## Design

1. fillWindow(plan, section, bars): first bar of the named section minus bars .. minus 1; refusals
   mgl.fill.unknown_section, mgl.fill.no_bar_before, mgl.fill.bars (0, > 4, or longer than the section before).
2. fillTransaction(project, request): window; a section override with another engine in the window refuses
   (mgl.fill.section_override); a locked note of the track starting in the window refuses (mgl.fill.locked, names the
   bar). Ops: adjust_track engine=strategy; regenerate_phrase from..to seed; adjust_track engine=own (or "").
   baseRevision = revisionOf(project).
3. CLI: options --track, --before, --seed, --bars, --strategy, --dry-run | --out-plan/--out-project. Dry run applies to a
   copy. Receipt JSON: ok, beforeRevision, afterRevision, fromBar, toBar, notesAdded, notesRemoved, notesModified.
   Refusals print `error: [code] message` and exit 5 (validation).

## Evidence

- `mgl.arrange.fill_keeps_groove` (AC-1, SC-001): 1-bar and 2-bar fills; notes outside the window identical, engine kept.
- `mgl.arrange.fill_lock_refused` (AC-2, SC-002): locked note, track and section; revision unchanged.
- `mgl.arrange.fill_undo` (AC-3, SC-003): undo gives the before revision.
- `cli.mgl_fill_dry_run`, `cli.mgl_fill_first_section` (FR-006 receipt and refusal exit 5).

## Complexity Tracking

None.
