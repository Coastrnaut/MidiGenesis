# Implementation Plan: MG-4918 part alternatives can ask for motif continuity and a hard register

**Branch**: `feat/mg-4918-part-alternatives-motif` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4918-mg-4918-part-alternatives-motif/spec.md`

## Summary

`studio part alternatives` gains `--motif`, `--register-low N` and `--register-high N`. The command passes them through
`arrange::AlternativesRequest` to the library's region regeneration (`edit::RegenSpec::motif`, `registerLow`,
`registerHigh`, MG-1062), which already checks them: `regen.context_required` without `--context`, `regen.bad_register`
for a range that is not one, `regen.context_conflict` when the register cannot hold the notes that must stay. The
command keeps those codes (today `regen.bad_register` and `regen.context_conflict` would be turned into
`studio.validation.part`). The output schema does not change.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets), as the rest of the product

**Primary Dependencies**: mg_core (arrange, generators/edit); the studio CLI (midigenesis_studio_core)

**Storage**: none new; the command writes proposals as today (the test uses `--dry-run`)

**Testing**: CTest: `core.context_section_routes` (Qt-free, extended) and a new CMake script test
`cli.studio_part_motif_register`

**Target Platform**: Windows x64 (record), Linux and macOS dev

**Project Type**: CLI plus library

**Performance Goals**: none new (same number of library calls per version)

**Constraints**: mg_core stays Qt-free; same request and seed give the same notes; without the new options every output
is byte-identical

**Scale/Scope**: three options, one request struct, one CLI handler, one refusal mapping

## Constitution Check

- I. Native toolchains: C++ and CMake only. Pass.
- II. Local-first, offline, deterministic core: no network; the library's seeded regeneration is deterministic. Pass.
- III. Modular engines: no new engine; the library option is reached through the existing request. Pass.
- IV. Verified MIDI correctness: the register bound is the library's, already tested by MG-1062. Pass.
- V. Proportionate verification: one core oracle (equal event hash against the library) and one CLI test; each with a
  plant. Pass.
- VI. No unsupported claims: the feature claims only the pass-through, not musical quality. Pass.
- VII. Provenance, privacy and licence: no data leaves the machine; synthetic songs only. Pass.

Post-design re-check: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/4918-mg-4918-part-alternatives-motif/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/part-alternatives-options.md
└── checklists/requirements.md
```

### Source Code (repository root)

```text
include/midigenesis/arrange/part_proposals.h   # AlternativesRequest: motif, registerLow, registerHigh
src/arrange/part_proposals.cpp                 # composeAlternatives passes them to edit::RegenSpec
src/cli/studio/studio_part.cpp                 # options, parameter schema, description, refusal codes
tests/core_standalone/context_section_routes_check.cpp  # oracle: equal event hash against regenerateRegion
tests/cli/studio/part/motif_register_cli.cmake          # new: the CLI route
tests/cli/CMakeLists.txt                                # registers cli.studio_part_motif_register
```

**Structure Decision**: follow MG-3852's route for `--context-section` exactly (request member, spec member, CLI
parameter, the same two tests).

## Complexity Tracking

None.
