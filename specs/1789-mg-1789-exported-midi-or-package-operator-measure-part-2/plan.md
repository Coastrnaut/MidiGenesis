# Implementation Plan: Note-level revision compare (MG-1789)

**Branch**: `feat/spec-ahead-9` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

`studio branch diff` gains `--notes`. With it, the result adds `notes` (one entry per `NoteChange` of the same `VersionDiff`
the counts come from) and `bars` (per-bar note F1 between the two revisions' scores, matched by track, onset tick and pitch).
Without it the result is unchanged. A small pure Qt-free helper in mg_core computes the bar rows.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core (workspace/version_diff, core/time TimeMap), mg_studio_cli (studio_branch.cpp); no Qt
**Storage**: reads the workspace only
**Testing**: CTest; in-process Qt-free check program (mg_core_tests), like core.r6_studio_branch
(tests/core/CMakeLists.txt:1267)
**Target Platform**: Windows x64 of record; Linux, macOS CI
**Project Type**: CLI (studio commands, also reached through MCP and the window's command host)
**Performance Goals**: none (one pass over the notes of two versions)
**Constraints**: output without `--notes` byte-identical; read only; offline
**Scale/Scope**: about 120 lines product code, one test program

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I | no new tools | Pass |
| II | helper in mg_core, Qt-free, deterministic (sorted output) | Pass |
| III | one command, same result over CLI/MCP/window host | Pass |
| IV | read only | Pass |
| V | feature test plus the existing branch check | Pass |
| VI | no metric registry row (decision 325); F1 is a compare field only | Pass |
| VII | none | Pass |

Post-design: pass.

## Design (real code)

1. include/midigenesis/workspace/version_diff.h (+ src/workspace/version_diff.cpp): add
   `struct BarMatch { int bar; std::size_t fromNotes, toNotes, matched; double f1; };` and
   `std::vector<BarMatch> barMatches(const Composition& from, const Composition& to);` Bars come from `to.timeMap`
   (`positionAt(start).bar + 1`, the rule of barBeat in src/orchestration/candidates/candidate_note_diff.cpp:22); the `from`
   notes are placed with `to.timeMap` too, so both sides use one bar grid. Key = (track id, start tick, pitch); matched = the
   multiset intersection; f1 = 2*matched/(fromNotes+toNotes), 1.0 when both are 0. Bars 1..max(last bar holding a note on either
   side, number of bars of `to`), every bar listed.
2. src/cli/studio/studio_branch.cpp `cmdBranchDiff` (line 183): keep `diffVersions(inv.service, from, to)` for the counts (the
   parity map's `calls` entry "diffVersions(" stays true). When `inv.params["notes"].asBool()`: resolve both sides with
   `resolveVersionRef` (the same refs; content is verified), and add
   - `out["notes"]`: for each `v.notes` entry in order: `id`, `kind` (added, removed, modified, moved), `track` (to-side track
     id, from-side for removed), `bar`, `beat` (from the shown side's time map), `fields`, `before`, `after` (pitch, start,
     duration, velocity, or null);
   - `out["bars"]`: `barMatches` rows as `{bar, from_notes, to_notes, matched, f1}` with f1 rounded to 6 decimals;
   - `out["f1_rule"] = "notes match by track, onset tick and pitch"`.
3. Catalog row (studio_branch.cpp line 555): add `"notes": {"type": "boolean", ...}` to the params and `notes`, `bars`,
   `f1_rule` to the output schema (optional properties, not required); one example `--notes`. Regenerate
   tests/resources/generated/reference/cli/command-catalog.md and the MCP tool schema files if the catalog drives them.
4. Parity map tests/cli/studio/parity/parity-map.json "branch diff" (line 1182): add "resolveVersionRef(" and "barMatches(" to
   its `calls` list.
5. Test tests/cli/studio/branch/revision_note_diff_check.cpp (in process, Qt-free, the `studio(...)` helper pattern of
   studio_branch_core_check.cpp): an 8-bar fixture song in an in-memory store; revision B = one note's pitch changed in bar 3;
   C = one note added in bar 5 and one removed in bar 7; checks (SC-001..004): A->B 1 entry kind modified fields [pitch], bars
   1-2,4-8 f1 == 1.0 and bar 3 < 1.0; A->C 2 entries; A->A 0 entries and all f1 1.0; a velocity-only change lists 1 entry and its
   bar stays 1.0; without `--notes` the result JSON equals today's shape (no `notes`/`bars` keys) and its dump equals the
   dump produced by the pre-feature field set. Planted (in the test only): `whole-bar-listing` feeds the verdict a list holding
   every note of bar 3 and `extra-note` adds one unchanged note; the verdict must reject both. Prints
   `revision_note_diff_check: OK`.
   Registered in tests/core/CMakeLists.txt after core.r6_studio_branch: `mg_test_program(mg_core_tests
   revision_note_diff_check ...)`, link `mg_studio_cli mg_core`, `add_test(NAME backlog.cap_0301.ac02_revision_note_diff_exact
   ...)`, PASS_REGULAR_EXPRESSION `revision_note_diff_check: OK`, TIMEOUT 300.

### Stored data and goldens
Read only. No MIDI golden changes. Generated: command-catalog.md (and MCP schema files if generated from the catalog).

## Project Structure

```text
include/midigenesis/workspace/version_diff.h; src/workspace/version_diff.cpp
src/cli/studio/studio_branch.cpp; tests/cli/studio/parity/parity-map.json
tests/cli/studio/branch/revision_note_diff_check.cpp; tests/core/CMakeLists.txt
tests/resources/generated/reference/cli/command-catalog.md
```

**Structure Decision**: existing layout.

## Complexity Tracking

None. About 2 h; no split.
