# Implementation Plan: Translation fidelity test set

**Branch**: `feat/mg-3713-translation-fidelity` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3713-mg-3713-translation-fidelity-set/spec.md`; frozen definition
research-fidelity.md sha256 `ef73b4f74b57ed93f3b4579e46250dc71f87b94b906f548559fddfc8caa5e288`.

## Summary

Four Qt-free `mg_evidence` commands. `fidelity-members` writes and hashes set A and set B member lists.
`fidelity-compare` compares two MIDI files under the frozen equivalence and the 16 categories. `fidelity-run` drives
the round trips through one recorded product binary. `fidelity-report` writes the aggregates, the Wilson bounds and the
verdicts. The comparator library `tools/evidence/fidelity.{h,cpp}` reads files with `mg::midi::readSmf`, so the encoding
normalisations of amendment 1 are never visible to it. chart → MIDI runs the product's `midigenesis midi-export` via
`mg::platform::runCommand`. MIDI → chart is a named stage with no product importer today, so it yields category 2
(`no_midi_to_mgchart_importer`). The run of record waits for the importer decision (spec clarification).

## Technical Context

**Language/Version**: C++20, MSVC (Windows primary), GCC/Clang (Linux, macOS)
**Primary Dependencies**: mg_core (midi reader and writer, Json, sha256), mg_platform (runCommand); no Qt
**Storage**: TSV and JSON files in an out-dir outside every Git working tree (MidiGenesis-tmp)
**Testing**: CTest `evidence.fidelity_*`, synthetic SMFs written by the test itself
**Target Platform**: Windows x64 for the run of record; Linux and macOS build and test
**Project Type**: CLI subcommands of the existing evidence tool
**Performance Goals**: 800 files of round trips in well under an hour at `--jobs 1`
**Constraints**: byte-identical reruns, offline, no dataset file or per-song row committed
**Scale/Scope**: 400 + 400 members; 16 categories; 7 normalisations

## Constitution Check

- Qt-free core and tools (Principle on mg_core): the commands live in mg_evidence, which links mg_core and mg_platform only. PASS
- C++ tooling, no new Python: PASS
- Offline default: there is no network code, and the product binary is run with a fixed argument list and no provider flags. PASS
- No copied music or corpora in the repo: the out-dir is refused inside a Git working tree, and the examples carry positions and numbers only. PASS
- Spec Kit per MG id, checklists reviewed before analyze: followed. PASS

## Project Structure

### Documentation (this feature)

```text
specs/3713-mg-3713-translation-fidelity-set/
├── plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/cli.md
└── checklists/
```

### Source Code (repository root)

```text
tools/evidence/fidelity.h, fidelity.cpp          # comparator, categories, Wilson bound, member draw
tools/evidence/fidelity_commands.cpp             # four commands
tools/evidence/commands.h, commands.cpp          # register fidelityCommands()
tools/evidence/CMakeLists.txt                    # sources
tests/evidence/fidelity/test_fidelity.cpp        # planted cases
tests/evidence/CMakeLists.txt                    # tests evidence.fidelity_*
```

**Structure Decision**: extend the existing evidence tool, as MG-3704's lakh commands did.

## Complexity Tracking

None.
