# Implementation Plan: factory rerun asks before it pays again for a song that a usage limit stopped (MG-5423)

**Branch**: `feat/unlanded-u6` | **Date**: 2026-12-31 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5423-mg-5423-limit-rerun-asks-for-paid-part/spec.md`

## Summary

MG-4409 has one check in the shared runner for a song without a known end. The same check now also covers a song whose usage limit came after an answer, or where that can't be read. The
rule for "needs a yes" is one function on the state of a song; the runner and the studio's page both ask it. The option, the places of the check and the way of the yes stay those of MG-4409.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets), Qt 6 for the studio page only

**Primary Dependencies**: none new

**Storage**: the run folder; one more line kind in `events.log`; no change to `run.json`, `consent.json` or `record.json`

**Testing**: CTest: core.factory_run, cli.factory_rerun_uncertain (both programs over the stand-in for Claude Code), test_factory_panel

**Target Platform**: Windows x64 (record), Linux and macOS (development)

**Project Type**: desktop studio, command-line programs, Qt-free core

**Performance Goals**: none; one reading of the song's state per look, as before

**Constraints**: mg_core stays Qt-free; no text that is sent changes; no approval text changes; running lanes keep their binaries

**Scale/Scope**: 5 source files, 3 test files, 1 guide page

## Constitution Check

- II, offline core: file reading in the Qt-free runner. PASS.
- III, safe integrations: nothing is paid a second time without a yes; no silent resend. PASS.
- V, honest verification: tests use the stand-in and count its starts; nothing real is called. PASS.
- VII, privacy: the message holds the song's number, file names and the try's folder, no title, no song text and no account data. PASS.
- Studio 2.0, durable work: earlier tries stay as written. PASS.

Checked again after the design: no change.

## Project Structure

### Documentation (this feature)

```text
specs/5423-mg-5423-limit-rerun-asks-for-paid-part/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/rerun-refusal.md
├── checklists/requirements.md, payment.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/factory.h        limitNeedsYes; checkUncertainRerun of MG-4409 becomes checkSecondPayment
src/ai/factory/factory_limit.cpp        limitNeedsYes and the message for a paid part
src/ai/factory/factory_run.cpp          the check, at the two places of MG-4409; the event line
src/cli/factory_batch_cli.cpp           the sentence about the option for the new code; the help
src/gui/factory_run_page.cpp            the page asks by limitNeedsYes and hands its yes on
docs/cli/README.md                      the usage limit, rerun and --detach passages
tests/core_standalone/factory_run_check.cpp, tests/cli/factory/test_factory_rerun_uncertain.cpp, tests/gui/test_factory_panel.cpp
```

**Structure Decision**: no new module, no new test program. The test program of MG-4409 already types the command in both programs.

## Complexity Tracking

None.
