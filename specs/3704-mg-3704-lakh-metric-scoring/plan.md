# Implementation Plan: Score the Lakh MIDI Dataset with every metric (statistics only)

**Branch**: `feat/mg-3704-lakh-scoring` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3704-mg-3704-lakh-metric-scoring/spec.md`

## Summary

Two new `mg_evidence` commands, both Qt-free C++ in `mg_evidence_lib`: `lakh-select` builds the stage 1 corpus (best
track per file, score cut, MSD mismatch exclusion, one file per track, artist presence, validity filters) and the
stage 2 list (every other lmd_full file), with every drop counted by reason and artist folds assigned; `lakh-summary`
turns the selection summary and the `studio metrics batch` tables into counts only. Scoring itself is MG-3703's
`studio metrics batch`, unchanged. The real-dataset run is an operator step (quickstart), never a test; the test builds
a synthetic Lakh-shaped folder with synthetic MIDI written by the product SMF writer.

## Technical Context

**Language/Version**: C++20 (MSVC on Windows; GCC/Clang on Linux and macOS through the existing presets)
**Primary Dependencies**: mg_core (Json, sha256, `midi::doc` SMF reader and writer); no new library
**Storage**: plain files; inputs under `C:/GIT/MidiGenesis-tmp/lakh`, outputs in an operator-chosen folder in MidiGenesis-tmp
**Testing**: CTest; one C++ test executable `mg_evidence_lakh_test` (pattern of `mg_evidence_harmonise_test`), tests
`evidence.lakh_select`, `evidence.lakh_summary`, `evidence.lakh_refusals`
**Target Platform**: Windows x64 of record; Linux and macOS compile it through the existing evidence target
**Project Type**: CLI tool (mg_evidence subcommands)
**Performance Goals**: selection over 45,129 matched entries and about 178k directory entries in minutes, parsing only
the about 18k one-per-track files (the validity filters need the MIDI); scoring time is MG-3703's (about 0.5 s per
full song at `--jobs 1`)
**Constraints**: offline; Qt-free; deterministic byte-identical outputs; nothing from the dataset in any repository;
the build, tests and gates never read the dataset; no metric code touched
**Scale/Scope**: 45,129 matched files, about 18,110 after one-per-track, about 178,561 lmd_full files in stage 2

## Constitution Check

- I Native toolchains: C++ and CMake only; no Python added (the run is commands in quickstart.md). PASS.
- II Local-first, offline, deterministic: no network; outputs byte-identical on rerun (FR-011, SC-003). PASS.
- III Modular engines: lives in the evidence tool, not in the product; mg_core gains nothing. PASS.
- IV Verified MIDI correctness: uses the existing SMF reader; no change to the product importer or metrics. PASS.
- V Proportionate verification: synthetic-folder tests plus the operator's real-run counts in evidence. PASS.
- VI Honest quality claims: counts only; the summary says "diagnostic values, not quality judgements" by reference to
  MG-3703's table; no claim about Lakh songs. PASS.
- VII Provenance, privacy and licence: input sha256 checks; attribution S1261-S1264 recorded; no dataset content, path
  list or per-file row committed (owner amendment 2026-12-18). PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3704-mg-3704-lakh-metric-scoring/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/cli.md
├── checklists/
├── evidence/            # counts-only summary and attribution after the real run (implement phase)
└── tasks.md
```

### Source Code (repository root)

```text
tools/evidence/
├── lakh.h / lakh.cpp            # selection steps, validity checks, folds, summary (pure functions over bytes and text)
├── lakh_commands.cpp            # lakh-select and lakh-summary: argument parsing, file I/O, atomic writes
├── commands.cpp / commands.h    # register lakhCommands()
└── CMakeLists.txt               # add the two sources
tests/evidence/
├── lakh/test_lakh.cpp           # synthetic Lakh folder, expected selection and summary, refusals
└── CMakeLists.txt               # mg_evidence_lakh_test and its three tests
```

**Structure Decision**: mg_evidence already hosts the experiment evidence commands, links mg_core only and has a
configure-time Qt-free guard, so the selection belongs there (FR-012). Nothing goes into src/.

## Complexity Tracking

None.
