# Implementation Plan: Insert a drum fill before the selected section

**Branch**: `feat/g-pianoroll-3` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free core function works out the fill on a copy of the song with the existing scoped regeneration (one bar, one
drum part, `tr_drum_fill`), and a commit function applies it only while the song is still the one previewed. The section
inspector gets a fill row (part, variation, Preview, Keep, Discard). The studio shell draws the previewed changes over
the piano roll with the existing read-only proposal overlay and makes the timeline's activated section the inspector's.

## Technical Context

**Language/Version**: C++20; Qt 6 Widgets for the panel only.
**Primary Dependencies**: `edit::regenerateRegion`, `tl::songFingerprint`, `roll::diffProposal`, `StudioDocument::apply`.
**Storage**: none new; Keep goes through the existing document step (one stored version in a song workspace).
**Testing**: `core.section_fill` (core program), `gui.insert_fill_preview_keep_undo` (offscreen Qt test).
**Target Platform**: Windows x64 first; Linux and macOS build the same sources.
**Project Type**: desktop studio plus core library.
**Performance Goals**: one bar of notes; computed on the click.
**Constraints**: offline; core has no Qt; no new generator; the MCP tool and `mgl fill` are unchanged.
**Scale/Scope**: one core module, one panel row, two shell connections.

## Constitution Check

| Principle | Result |
|---|---|
| Platforms and Qt-free core | Pass: `src/arrange/section_fill.cpp` links only core; the panel is in `src/gui` |
| Offline default, no silent fallback | Pass: nothing is sent; refusals are shown |
| Locks and user approval | Pass: preview first, Keep is the person's act; locks refuse or keep notes |
| No copied music, no artist imitation | Pass: existing rule-based engine |
| Evidence | Pass: planted failure recorded in tasks.md |

No violations.

## Project Structure

```text
include/midigenesis/arrange/section_fill.h        # request, preview, commit, drum part list
src/arrange/section_fill.cpp
src/gui/section_edit_panel.h/.cpp                 # fill row
src/gui/studio_shell.cpp                          # roll overlay, timeline -> inspector section
tests/core_standalone/section_fill_check.cpp      # core.section_fill (tests/arrangement.cmake)
tests/gui/test_insert_fill.cpp                    # gui.insert_fill_preview_keep_undo (tests/qt/CMakeLists.txt)
tools/repo_check/data/ux/capability-map.md        # five new rows
docs/guides/professional.md                       # one paragraph
```

**Structure Decision**: the fill logic sits beside the section edit and shorten previews in `arrange`, which the same
panel already uses.

## Complexity Tracking

None.
