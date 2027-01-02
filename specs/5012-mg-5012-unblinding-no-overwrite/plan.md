# Implementation Plan: A second unblinding never replaces a listening result (MG-5012)

**Branch**: `feat/mg-5012-unblind-no-overwrite` | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/5012-mg-5012-unblinding-no-overwrite/spec.md`

## Summary

`cmdUnblind` (src/cli/studio/studio_listen_sheet.cpp) builds `results` and `countsText` in memory and today writes them with
two `writeBytes` calls at the end (lines 347-348), which truncate. The change puts one small step between building and
writing: pick the two file names (plain, or `-NAME` from `save_as`), read any existing file of each name, refuse with
`studio.output.exists` when one differs, skip the write when both are equal, otherwise write the missing ones and remove the
first again if the second fails. `save_as` is read and checked with the other parameters at the top, before anything is
read. The catalog gains the parameter and three output fields; studio_core.cpp passes `--save-as` through.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: none new (std::filesystem; the listen helpers `readBytes`, `writeBytes`, `sha256Hex`)
**Storage**: the key folder's two result files
**Testing**: CTest `listen.cli_unblind` (cmake -P through the real `midigenesis_ws`, made-up packet and sheets in the build's
scratch folder)
**Target Platform**: Windows x64 (primary), Linux, macOS
**Project Type**: CLI (studio command family mg.studio.cli/1)
**Performance Goals**: n/a (two small files)
**Constraints**: mg_core untouched (the command lives in the studio CLI); no real listening folder; existing refusals and the
first-run bytes unchanged
**Scale/Scope**: one function, one catalog, one option pass-through, one test block

## Constitution Check

- Qt-free core: untouched (src/cli/studio only). PASS
- Offline, no provider: the command makes no connection. PASS
- Evidence and records: protects the owner's listening record from silent loss (research ruling 363). PASS
- Every feature with an MG id through Spec Kit: this folder. PASS
- Tests with plants outside the repo: C:/GIT/MidiGenesis-tmp/spec-handover/mg-5012/. PASS
- No frozen or golden hash changes: first-run bytes unchanged; the generated command catalog and docs/cli/README.md change
  (new parameter and output fields) and are renewed in the last commit by the build. PASS (named)

## Project Structure

### Documentation (this feature)

```text
specs/5012-mg-5012-unblinding-no-overwrite/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/unblind-result-files.md
├── checklists/requirements.md, review.md
└── tasks.md
```

### Source Code (repository root)

```text
src/cli/studio/studio_listen_sheet.cpp   # cmdUnblind: save_as check at the top; keepResultPair() before the end
src/cli/studio/studio_listen.cpp         # unblindCatalog: save_as parameter, written/results_file/counts_file output
src/cli/studio/studio_core.cpp           # --save-as passed as save_as for listen commands
tests/cli/studio/listen/listen_cli.cmake # PART=unblind: second-run, same-run, half-pair and save-as cases
```

**Structure Decision**: all in the existing listen command files; no new file.

## Complexity Tracking

None.
