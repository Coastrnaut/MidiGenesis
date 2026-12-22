# Implementation Plan: MusicXML export, part 2 of 2 (MG-2320)

**Branch**: `feat/r7-g032-export` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

Proof feature: four named Qt-free tests hold behaviour that already exists (MG-1225 provenance mark, MG-1266 dynamics,
MG-2246 chord symbols). No product change unless a test finds a gap.

## Technical Context

**Language/Version**: C++20 · **Primary Dependencies**: mg_core (export) · **Storage**: N/A · **Testing**: CTest,
mg_core_tests program · **Target Platform**: Windows x64 of record, Linux/macOS development · **Project Type**: desktop app
with Qt-free core · **Performance Goals**: N/A · **Constraints**: Qt-free, offline, no output byte change ·
**Scale/Scope**: 1 test program, 4 tests

## Constitution Check

| Principle | Result |
|-----------|--------|
| I-III toolchain, offline core, modularity | pass (test only, mg_core) |
| IV MIDI correctness | pass (no writer change) |
| V Proportionate verification | pass (4 tests, each with a planted fault) |
| VI Honest quality | pass (the spec says the items were already met) |
| VII Provenance | pass (the mark holds no prompt, path or person) |

Re-check after design: pass.

## Project Structure

```text
specs/2320-mg-2320-extends-mg-102-musicxml-export-part-2-of-2/  plan.md research.md data-model.md quickstart.md contracts/ tasks.md
tests/core_standalone/mg2320_musicxml_part2_check.cpp   # ac1..ac4
tests/core/CMakeLists.txt                               # backlog.r8_047.ac01..ac04
```

## Design

- ac1: `toMusicXml(song, &mark)`: the `<identification>` block holds one `miscellaneous-field name="midigenesis-ai-provenance"`
  with `mark.text()`; `toMusicXml(song)` holds none.
- ac2: `exportBundle` with `BundleOptions::aiProvenance`: `score.musicxml` holds the field inside `<identification>`;
  `readMusicXml` gives `metadata["ai_provenance"] == mark.text()`.
- ac3: velocities 30, 30, 100 give `<dynamics><pp/>` and `<dynamics><f/>` with `<sound dynamics=...>`; the velocities drop item
  is "changed", none "dropped".
- ac4: chords C, Am7, F, G7: with `ScoreOptions{true}` four `<harmony>`; read back roots and starts equal; without, none.
