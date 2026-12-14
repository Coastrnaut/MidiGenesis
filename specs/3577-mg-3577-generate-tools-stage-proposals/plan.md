# Implementation Plan: Generate-class tools stage proposals; a shared theme is isolated before a local edit

**Branch**: `feat/mg-3575-3579-protect-writes` | **Date**: 2026-12-14 | **Spec**: [spec.md](spec.md)

## Summary

Two Qt-free pieces. (1) A write-class table for MCP tools, two labels each, and one check over a registry that names
generate-class tools able to change the song and host controls an AI role could call. (2) Theme isolation in MGL: list
the cells that play a theme, and clone the theme for one cell so a later replace_motif changes only that cell.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja + sccache presets)
**Primary Dependencies**: mg_core (mgl), mg_mcp (tool registry, role tools); no Qt, no network
**Storage**: none
**Testing**: one core check program, `protect_writes_core_check`, two CTest names; written, not run (BUILD-1000)
**Target Platform**: Windows x64 (Linux and macOS compile the same Qt-free code)
**Project Type**: library code in mg_core and mg_mcp
**Constraints**: core stays Qt-free; new sources picked up by the existing globs; no edit to shared registries, catalogs,
presets or root CMake files (rule 10)
**Scale/Scope**: about 80 registered tools; plans with up to tens of tracks and sections

## Constitution Check

| Principle | Status |
|---|---|
| Qt-free core | Pass: new files in src/mgl (mg_core) and src/mcp (mg_mcp, links mg_core only) |
| Offline default, no provider calls | Pass: none |
| Locks, transactional change, user approval | Pass: cloning is a plan edit through the caller's own transaction; merge/promote unchanged |
| Preserve fixture hashes | Pass: cloning changes no notes; no existing output changes |
| Tests | Written, not run until the pinned gate after MG-3570..3584 |

## Project Structure

```text
include/midigenesis/mcp/write_class.h      NEW  Produces, Keeps, WriteClass, writeClassOf, isGenerateClass,
                                                 isHostControl, WriteClassReport, checkWriteClasses
src/mcp/write_class.cpp                     NEW  (glob mcp/*.cpp)
include/midigenesis/mgl/theme_isolation.h   NEW  ThemeCell, themeConsumers, cloneThemeForCell
src/mgl/theme_isolation.cpp                 NEW  (glob)
tests/core_standalone/protect_writes_check.cpp NEW program protect_writes_core_check (modes: tools, theme)
tests/generators/CMakeLists.txt             EDIT register core.protect_writes_tools, core.protect_writes_theme
```

The test program links mg_mcp (as other mcp checks do) and is registered in tests/generators/CMakeLists.txt beside
core.selection_scope.

## Design

- `writeClassOf(spec)`: from the declared side effect and the name. ReadOnly → produces evidence (dry run for
  `*.preview`, `*.compare`, `evaluate.*`; musical material for a generate-class tool), keeps nothing. CandidateWrite → produces stored candidate (generate-class) or
  musical material, keeps a candidate only. ProjectMutation → host action, keeps the song only with the person's
  approval. Export → output file, keeps a file.
- `isGenerateClass(name)` / `isHostControl(name)`: the fixed lists of the spec's Clarifications (prefix `workspace.` and
  `export.` for host controls).
- `checkWriteClasses(registry)`: for each registered tool, a generate-class tool whose keeps label is not
  "nothing" or "candidate only" goes to `generateThatKeepSong`; a host control with `classifyTool(spec)` other than
  Inadmissible goes to `hostAdmissible`; a listed generate-class name not registered goes to `missing` (reported only).
  `ok()` is true when the first two lists are empty.
- `themeConsumers(plan, theme)`: every track's sections (the plan's SECTION list) in which the track plays the theme:
  directly when the cell's theme (section override, else track theme) is the name; through a phrase when the cell's
  phrase uses the theme. Muted cells are left out.
- `cloneThemeForCell(plan, theme, track, section)`: on a copy, checks (codes of the spec), adds the ThemeStmt copy under
  the free name and sets that track's override for that section to it; returns the new plan and name. The caller's
  plan is unchanged on refusal.
