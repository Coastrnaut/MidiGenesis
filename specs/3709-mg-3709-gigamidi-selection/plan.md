# Implementation Plan: GigaMIDI selection of known released songs (MG-3709)

**Branch**: `feat/mg-3709-giga-select` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

A new `mg_evidence giga-select` command streams the GigaMIDI metadata CSV twice: pass 1 collects the G1/G2 labels per
artist key for the G3 majority (with the Lakh corpus T1/T2 labels), pass 2 applies the isolated eligibility decision
(release evidence, identity, genre) and the Lakh MD5 check. The surviving candidates' MIDI files are read in parallel
once each: one parse gives the shared note-content hash and the section 1.4 facts. Content duplicates are resolved
against the Lakh corpus hashes and then by lowest MD5, the filters run, folds and lead lanes are assigned, and
corpus.tsv, lead_map.tsv and the counts-only selection.json are written, outside any repository.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang; warnings as errors)
**Primary Dependencies**: mg_core (SMF reader, JSON, sha256, analysis loader and lead-lane rule); mg_evidence_lib
**Storage**: input files in MidiGenesis-tmp; outputs in an operator-chosen folder outside every Git working tree
**Testing**: CTest `evidence.giga_*` on synthetic inputs created in a temporary folder
**Target Platform**: Windows x64 of record; portable standard C++ (std::thread for workers)
**Performance Goals**: the real run (about 2.1 M CSV rows, about 50 k candidate MIDI reads) under 2 h
**Constraints**: Qt-free; offline; no process started; no dataset content in the repository; std::stable_sort only
**Scale/Scope**: about 4 new source files plus a shared function in lakh.cpp; one test program

## Constitution Check

- I Native toolchains: portable C++ in the existing tool. PASS
- II Local-first, Qt-free core: mg_evidence stays Qt-free (configure guard); no network. PASS
- III Optional integrations: none. PASS
- IV MIDI correctness: reads MIDI through the core SMF reader; writes no MIDI. PASS
- V Proportionate verification: synthetic unit and command tests; a real run for counts. PASS
- VI Honest claims: counts only; "known released songs", never "good"; no quality claim. PASS
- VII Provenance and licences: inputs pinned by sha256; GigaMIDI CC BY-NC 4.0 attribution recorded; no dataset file,
  path list or per-song row committed (the outputs are refused inside a repository). PASS

Post-design re-check: all PASS.

## Project Structure

```text
specs/3709-mg-3709-gigamidi-selection/  plan.md research.md data-model.md quickstart.md contracts/cli.md tasks.md
tools/evidence/lakh.h, lakh.cpp           # + noteContentHash, fileFactsAndHash (shared, FR-009)
tools/evidence/giga.h, giga.cpp           # pure rules: CSV records, genre map, eligibility, tiers, majorities
tools/evidence/giga_commands.cpp          # giga-select: inputs, workers, outputs
tools/evidence/commands.h, commands.cpp, CMakeLists.txt  # registration
tests/evidence/giga/test_giga.cpp, tests/evidence/CMakeLists.txt
```

**Structure Decision**: follow MG-3704's split (rules library plus command file); the lead-lane helper of
lakh_commands.cpp is moved to a small shared function so both commands use it.

## Complexity Tracking

Worker threads in a tool that is otherwise single-threaded: needed to read about 50 k files in time; results are
stored by candidate index, so the output never depends on scheduling (FR-015).
