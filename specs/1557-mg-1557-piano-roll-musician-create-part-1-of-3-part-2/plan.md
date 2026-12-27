# Implementation Plan: MG-1557 A seed that changes only the rhythm is reported

**Branch**: `spec/mg-1557-seed-pitches` (spec ahead) | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

## Summary

Add a pitch-only comparison next to the whole-note comparison of the seed measurement and a new seed-note text for "notes differ, pitches equal". Extend the CAP-0181 AC1 test with a planted engine that moves starts by seed and keeps pitches.

## Technical Context

**Language/Version**: C++20, Qt-free (src/generators, mg_core)
**Primary Dependencies**: `measureSeedSensitivity` and `seedIndependenceNote` (include/midigenesis/generators/math.h:151-159; src/generators/catalog.cpp:1002-1021); engines return one `std::vector<Note>` per run; `catalogFingerprint` (catalog.cpp:83)
**Testing**: tests/core_standalone/seed_note_check.cpp (backlog.cap_0181.ac01_engine_seed_sensitivity_reported, `mg_core_tests seed_note_check`, tests/generators/CMakeLists.txt:304-305, PASS "seed_note_check: OK"); the CLI engine description (`seed_note=`, src/cli/main.cpp:1701) checked through the existing CLI test of that command or a new cmake -P check
**Constraints**: every existing note text unchanged (FR-002); no generator changed; plant in the test only
**Scale/Scope**: about 1.5 h

## Design

1. New function `measurePitchSensitivity(reg, id, input)` (math.h, catalog.cpp): runs seeds 1 and 2 like `measureSeedSensitivity`, sorts each run's notes by (start, pitch) and compares the pitch lists; `nullopt` when a run fails.
2. `seedIndependenceNote`: after the existing "measured independent" branch, when the notes differ but `measurePitchSensitivity` is false, return "seed leaves the pitches unchanged (measured: seeds 1 and 2 give the same pitch sequence on the catalogue fixture)" plus the existing `limited` suffix. Declared-independent, unknown and limited texts unchanged.
3. Test: planted `toy_rhythm_only` lead engine whose note starts shift by `rng` while its pitches stay 62, 64, 66, 68: its note must start with "seed leaves the pitches unchanged (measured"; the planted copy is a local lambda that reproduces today's rule (whole notes only) and must give the empty note for the same engine, proving the test would catch the old code. The built-in loop prints every engine that now gets the new note (SC-002).
4. CLI: `midigenesis describe <id>`-style command at src/cli/main.cpp:1690-1701 prints the note unchanged by code; a check runs it for one built-in engine listed by step 3, if any; if none is rhythm-only, the CLI path is shown with the existing note and the new text is proven at the function (named in the converge table).

## Constitution Check

- Qt-free core, offline, no generator output changes. PASS
- Planted fault in the test only; the old rule is a test-local copy. PASS
- Display text only; no fixture hash changes. PASS

## Project Structure

```text
include/midigenesis/generators/math.h
src/generators/catalog.cpp
tests/core_standalone/seed_note_check.cpp
```

No contracts folder: the seed note is an existing free-text field of the CLI and MCP descriptions; only a new value appears.
