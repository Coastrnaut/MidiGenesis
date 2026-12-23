# Implementation Plan: Recovery of unsaved work counts a complete record that lost only its final line break

**Branch**: `fix/recovery-record` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4202-mg-4202-recovery-counts-a-record-without-its-line-break/spec.md`

## Summary

The reading of the recovery file asks for a line break or the end of the file behind the song. That condition goes. In its place the song has to end
within its own line, which every song this program writes does. This keeps the work bounded: a line is checked for one record only.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none

**Storage**: the recovery file of a `.mgproj` song; its format and what is written stay as they are

**Testing**: CTest: `test_project` (records and long files), `test_ws_cli` (import on the command line), `test_recovery_journal_kept` (studio, offscreen)

**Target Platform**: Windows x64, Linux x64, macOS arm64

**Project Type**: desktop application with command line

**Performance Goals**: bounded by a fixed multiple of the file's length (FR-005)

**Constraints**: the core stays free of Qt and of network

**Scale/Scope**: one function, three test files

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I. Native toolchains: PASS
- II. Offline, deterministic core: PASS
- III. Modular engines: one function of the core. PASS
- IV. MIDI correctness: no note, controller or time is changed. PASS
- V. Proportionate verification: every scenario, one planted fault per criterion. PASS
- VI. No unsupported claims: a song is offered only when its length and check sum fit. PASS
- VII. Provenance, privacy: nothing is sent or logged. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/4202-mg-4202-recovery-counts-a-record-without-its-line-break/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/reading-the-recovery-file.md
└── tasks.md
```

### Source Code (repository root)

```text
src/core/project.cpp                       # reading of the recovery file
tests/unit/test_project.cpp                # records, damage, long files
tests/workspace_qt/test_ws_cli.cpp         # import on the command line
tests/gui/test_recovery_journal_kept.cpp   # the question at the start of the studio
```

**Structure Decision**: existing files; no new target.

## Complexity Tracking

None.
