# Implementation Plan: An offline auto run lists the novelty of every song it kept

**Branch**: `fix/midi-faults` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

When a loop run ends, the selector hears about the song the run kept. The archive selector, if it has built no archive
yet, makes the archive of that one song (the same calculation as every archive, MG-764/MG-1256), so `studio auto run
--novelty-guard` lists it as one row. Nothing else reads that report, so the decision log, the stored songs and the
draft branch keep their bytes. A new mock script whose repair ties with the first song and is more novel shows, through
the command, that the option decides.

## Technical Context

**Language/Version**: C++20, CMake presets (MSVC primary).
**Primary Dependencies**: none new.
**Storage**: none (the report lives in the selector for the run).
**Testing**: CTest. Core `core.auto_novelty_guard` (library cases), CLI `cli.auto_novelty_guard` (extended) through
`midigenesis_ws studio auto run`.
**Target Platform**: Windows x64 of record; Linux and macOS use the same code.
**Project Type**: desktop studio, command line and library.
**Performance Goals**: one archive of one song at the end of a run (one fingerprint and one novelty value).
**Constraints**: mg_core stays Qt-free; offline and mock only (the run refuses other providers, studio_auto.cpp:312-315);
no new measure (AC-3).
**Scale/Scope**: about 25 lines of product code, two tests extended, one mock script.

## Constitution Check

- I Native toolchains: unchanged. Pass.
- II Local-first, offline, deterministic: offline and mock only; the row is a pure function of the kept song. Pass.
- III Modular engines and safe integrations: a default no-op on the selector interface; other selectors unchanged. Pass.
- IV Verified MIDI correctness: no song changes. Pass.
- V Proportionate, honest verification: each AC has a test on the person's way (the command) with a planted fault; the
  mock script is a fixture, never a model result. Pass.
- VI No unsupported claims: the novelty value stays "a measurement, not quality" (MG-1256 FR-007). Pass.
- VII Provenance: unchanged. Pass.

Post-design re-check: unchanged, pass.

## Project Structure

```text
specs/4124-mg-4124-auto-run-lists-kept-novelty/  plan.md, research.md, quickstart.md, tasks.md
include/midigenesis/orchestration/autonomy_loop.h     CandidateSelector::finished(kept), default nothing
include/midigenesis/orchestration/autonomy_select.h   ArchiveSelector::finished
src/orchestration/autonomy/autonomy_select.cpp       the archive of the kept song when none was built
src/orchestration/autonomy/autonomy_loop.cpp         finish(): tell the selector the kept song (`best`)
tests/core_standalone/auto_novelty_guard_check.cpp   library cases (PF: finished does nothing)
tests/fixtures/mg4124/novelty_tie_repair.json        mock script: tie on the checks, repair more novel
tests/cli/auto_novelty_guard.cmake                   offline satisfied run (AC-1) and the tie script on/off (AC-2)
src/cli/studio/studio_auto.cpp                       the comment at the archive rows (:487); no other change
```

No user document describes `--novelty-guard`, and its help text is unchanged (the generated command reference under
tests/resources/generated stays as it is).

The mock script does not go into tests/r6/autonomy/scripts: auto_loop_mock_scripts_check.cpp:41 expects exactly five
scripts there.

## Complexity Tracking

None.
