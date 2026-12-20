# Implementation Plan: style profile from own MIDI folder (MG-1440)

**Branch**: `feat/g-brief-critique` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free mg_core `analysis::deriveStyleProfile(sources)` computes the statistics (first tempo per file; notes-only key
estimate per file; notes per bar; note counts per non-drum program) and `analysis::styleProfileJson` writes
`midigenesis.style_profile/1`; `analysis::styleProfileDefaults(json)` reads tempo and key back. A new CLI verb
`midigenesis style-profile --from DIR --declare-own-files --out PROFILE.json` (src/cli/style_profile_cli.cpp) checks the
declaration first, lists `.mid`/`.midi` files (not recursive, name order, at most 500), hashes and reads each, and writes
the profile only after all are read. `generate --style-profile FILE` (src/cli/main.cpp) fills `--tempo`/`--key` from the
profile when they are absent and prints `style profile: tempo N, key K (from FILE)`.

## Technical Context

**Language**: C++20 | **Dependencies**: midi import (readSmf, smfToComposition), estimateKey (NotesOnly), sha256File,
keyText | **Testing**: `cli.style_profile.from_own_midi`: a cmake -P script runs `mg_core_tests style_profile_check WORK`
(core statistics on planted songs; writes three planted .mid files into WORK/own), then the CLI: derive, refuse without
the declaration (no file written), refuse an empty folder, generate with the profile | **Constraints**: Qt-free core,
offline, no model, no learned weights

## Constitution Check

- Offline, no network, no model training (statistics only). PASS.
- No copied music: the profile holds numbers only, never notes. PASS.
- Qt-free core. PASS. No CHART reads touched. PASS.

## Project Structure

```text
include/midigenesis/analysis/style_profile.h, src/analysis/style_profile.cpp
src/cli/style_profile_cli.cpp, src/cli/main.cpp (dispatch, help, generate option), src/CMakeLists.txt
docs/cli/README.md
tests/core_standalone/style_profile_check.cpp, tests/cli/style_profile.cmake, tests/adherence.cmake (registration)
```

Artifacts: [research.md](research.md), [data-model.md](data-model.md), [contracts/style-profile.md](contracts/style-profile.md), [quickstart.md](quickstart.md). Post-design check: PASS.
