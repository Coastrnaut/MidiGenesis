# Implementation Plan: Compose refusal on a locked song names the lock (MG-3700)

**Branch**: `feat/mg-3700` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

The full-song workflow refuses, before its first write, when the song on main holds any locked material. The refusal
(`ws.service.locked`) names the first locked item the new song would change, in plain words, with the new song's chord
for a locked chord, the count of the rest, "nothing was written" and the way on. Songs without locks are unaffected.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_core only (orchestration, state lock rule)
**Storage**: none new; the refusal comes before any save
**Testing**: new CLI driver `cli.compose_locked` (tests/cli/compose_locked.cmake); existing compose and full-song tests for byte-identity (core.full_song_standalone, core.compose_route, cli compose drivers)
**Target Platform**: Windows x64 of record; Linux and macOS build the same code
**Project Type**: library + CLI
**Performance Goals**: one lock rule pass over the song before composing (milliseconds)
**Constraints**: nothing written on refusal; lock rules and exit codes unchanged; no override
**Scale/Scope**: one function in the workflow, one helper, one test driver

## Constitution Check

- I native toolchains: C++/CMake. Pass. II offline deterministic core: Qt-free, deterministic text. Pass.
- III safe integrations: no provider involved; refusal before any provider call. Pass. IV MIDI: no MIDI change. Pass.
- V verification: one driver plus the existing compose tests. Pass. VI honest: the message states only facts of the song. Pass.
- VII provenance/privacy: the message holds track names, bars and chord symbols of the person's own song, printed locally. Pass.

## Project Structure

```text
src/orchestration/full_song_workflow.cpp   # lock check before the plan-stage save; describeComposeLock helper
tests/cli/compose_locked.cmake             # the CLI driver (locked fixture, lock-free song, planted old message)
tests/cli/CMakeLists.txt                   # registers cli.compose_locked
tests/r6/end_user_paths/honesty-reasons.json  # the driver's honesty row
```

## Design

1. After `mainHead` and before `ws::saveCandidate(... "song/plan" ...)`: `head = mainHead.envelope.score`;
   `summary = lockSummaryOf(head)`; when the summary has any entry (tracks, notes, chords, sections, regions):
   `v = lockViolations(head, reference)`; the first item is `v.front()` when v is not empty, else the first entry of the
   summary (described as "would be removed").
2. `describeComposeLock(head, reference, key)` turns a lock key into words: `chord:I` -> "the locked chord Am of bar 2
   (the new song puts F there | has no chord there)"; `track:NAME[#n]` -> "the locked track NAME"; `note:ID` -> "a
   locked note of track T in bar B"; `section:L` -> "the locked section L (bars a-b)"; `region:ID` -> "the region lock
   ID"; any other key verbatim.
3. Message: "compose writes a new song, which would change locked material: <item>[; and N more locked items]; nothing
   was written. Unlock it in the studio, or compose into a new song folder." Code `ws.service.locked`.
4. The command line passes the error through `refuse` (exit 7 by its existing code table); no CLI change is needed.
