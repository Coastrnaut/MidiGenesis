# Implementation Plan: An interrupted export leaves the MIDI and its data from the same take

**Branch**: `feat/g-runs-export` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3524-mg-3524-export-same-take/spec.md`

## Summary

A small Qt-free core module `export/export_take` computes the take hash, writes the take text into an SMF, reads the
take texts back from SMF bytes and judges a pair (MIDI bytes + report JSON). `studio export --format mid --export-report`
adds the take text before the MIDI is written, then writes `take_sha256` and `midi_sha256` into the report; a new
test-only `ExportFaults::reportSave` step fails the report save. A new songless command `studio export verify --file F`
reads the pair and answers its verdict. Tests: one in-process check program (`mg_core_tests export_take_check`) with
modes `ac01` (takes in both files, three planted cuts, same/different takes, no take without --export-report) and
`ac02` (planted mixed pair and edited MIDI through the verify command).

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: mg_core (midi smf read/write, core hash), mg_studio_cli (studio export)

**Storage**: files in the export folder

**Testing**: CTest, `mg_core_tests` program linked with mg_studio_cli (in-process host with export fault switches)

**Target Platform**: Windows x64 (record), Linux, macOS

**Project Type**: CLI and core library

**Performance Goals**: verify reads two files once; no measurable cost

**Constraints**: exports without --export-report byte-identical; mg_core Qt-free; tests never kill processes

**Scale/Scope**: one core module, one changed export path, one new command, one test program

## Constitution Check

- II Offline deterministic: the take hash is a pure function of version and options. PASS
- IV Verified MIDI correctness: the take text is a standard text meta event; the reader parses the SMF with the product reader. PASS
- V Proportionate verification: planted cuts through the existing fault switch, planted mixed pair; no process kills. PASS
- VII Provenance: both files name the take; the report names the MIDI's sha256. PASS
- Qt-free core: export_take lives in src/export (mg_core). PASS

## Project Structure

### Documentation (this feature)

```text
specs/3524-mg-3524-export-same-take/ spec.md plan.md research.md data-model.md quickstart.md contracts/ checklists/ tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/export/export_take.h   # takeHash, addTakeToSmf, takesInSmf, judgePair
src/export/export_take.cpp
src/cli/studio/studio_core.h               # ExportFaults::reportSave (trailing member)
src/cli/studio/studio_album_export.cpp     # take text + report fields; `export verify` handler and row
tests/cli/studio/export/export_take_check.cpp
tests/core/CMakeLists.txt                  # program + backlog.mg3524.* tests
tests/cli/studio/parity/parity-map.json, docs/cli/README.md, generated catalog pages, interface index
```

**Structure Decision**: the take logic is core (reusable by the GUI's export later); the CLI only wires it.

## Complexity Tracking

None.
