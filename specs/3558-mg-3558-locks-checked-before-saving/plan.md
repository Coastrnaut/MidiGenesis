# Implementation Plan: Every command that writes a song checks all locks before saving

**Branch**: `feat/b1000-commands` | **Date**: 2026-12-13 | **Spec**: [spec.md](spec.md)

## Summary

One function compares the song before and after a change with the rule that already exists and returns a refusal in plain words. Each command of FR-001 calls it once, after its change and before its first write. `beat-feel` first learns to keep the notes of locked bars.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core only (Qt-free)

**Storage**: files as before; no new format

**Testing**: one Qt-free check program (function and commands), new cases in the MCP test; written, not run (BUILD-1000 rule)

**Target Platform**: Windows x64, Linux and macOS alike; no platform code

**Project Type**: library and command line

**Performance Goals**: one comparison per save; linear in notes, plus one pass per lock

**Constraints**: songs without locks byte-identical; registered and frozen files untouched

**Scale/Scope**: one new file pair, five call sites, one compiler step

## Constitution Check

- II Offline, deterministic: no network, no clock, no randomness. Pass.
- III Modular: the function lives with the rule it uses, in the Qt-free orchestration library. Pass.
- V Tests: every half of every MUST has a named test; they are written and compiled, and run in the one full test run. Pass with that note.
- VI Honest claims: the limits of the rule are in the spec. Pass.

Checked again after the design: no change.

## Project Structure

```text
include/midigenesis/orchestration/lock_check.h   new: checkLocksBeforeSaving
src/orchestration/lock_check.cpp                 new
src/cli/main.cpp                                 beat-feel, pipeline; helper for the Mac's three commands
src/cli/mgl_cli.cpp                              compile --base, patch
src/mgl/compiler.cpp                             region locks carried over; same notes keep their id in locked bars
src/mcp/workspace.cpp                            createCandidate
src/mcp/tools/edit_tools.cpp                     edit.preview says what edit.apply would say
src/mcp/tools/authoring_tools.cpp                same words in mgl.compile_candidate
src/mcp/tools/evolution_tools.cpp                evolve.search turns such a result down while it searches
tests/core_standalone/locks_before_saving_check.cpp   new, two parts: function, commands
tests/unit/test_mcp_edit.cpp, test_mcp_evolution.cpp  new cases
tests/ab_player.cmake or tests/cli/CMakeLists.txt     registration
docs/cli/README.md, docs/mcp                          words for the person
```

## Design

1. **The check** (FR-001, FR-002, FR-008). `lockViolations` gives the keys. The function adds one case that the rule leaves out: a region lock of the old song that the new one no longer holds in the same form. For each key it writes one sentence: kind, name, bars, tracks that differ, reason. Bars come from the old song's time map, counted from 1. At most eight sentences, then "and N more".
2. **Order** (FR-002, FR-005). Every call stands before the first write of its command. `mgl patch` writes the plan first, so its call stands before that. The dry run applies the change to a copy and calls the same function.
3. **beat-feel** (FR-003). Spans are the locked sections, and the region locks that protect notes and cover the track. A note that sounds in a span is held as locked while the feel is applied. Afterwards each other note that now sounds in a span gets its old place back and is counted. The shared check still runs at the end; it refuses when the region locks cannot be read.
4. **pipeline** (FR-004). Checked only with `--out`, since without it nothing is written. A new track is covered by the rule, because the notes of every track in locked bars are compared.
5. **compile --base** (FR-007). The compiler copies the region locks of the base. The rule compares notes with their numbers, and the compiler gives every generated note a new number; so without more, any base with a locked section that has generated notes would always be refused, also when nothing in it changed. Therefore a generated note that sounds in locked bars and equals a base note in track, place, length, pitch, strength, articulation and motif keeps the number of the base note. A song without locked bars is not touched by this step.
6. **MCP** (FR-001). `createCandidate` is the one door for all `*.apply` tools and for `evolve.search`; it keeps its code `mcp.workspace.transaction_refused` and carries `locks.refused: ...` in the text, like the other refusals there. `evolve.search` checks each individual, so that a search does not end at its last step.
7. **The Mac's commands**. `main.cpp` gets one small helper; `shape`, `restyle` and `harmonize` can call it with one line before they save. This feature does not edit them.

## Complexity Tracking

Nothing to justify.
