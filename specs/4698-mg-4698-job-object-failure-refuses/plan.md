# Implementation Plan: A factory call whose job object cannot be made is refused before anything is sent

**Branch**: `feat/mg-4698-4973-money-faults` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4698-mg-4698-job-object-failure-refuses/spec.md`

## Summary

The Claude Code runner puts a factory call's program into a job object right after its start. Today, when that step
fails, the runner forgets the job and goes on to write the request. After this change, a failed job step first looks
without waiting whether the program has already ended. If it has, its own result is read as today. If it has not, the
runner ends the program (up to 5 s), writes nothing to it, and returns a refusal `cli.job_object` that counts as not
started. The song factory maps that code to a refused cell of category `job_object` whose run pauses. A test seam on
the fake program's route plants the failure for one chosen call; tests use only the fake program.

## Technical Context

**Language/Version**: C++20 (MSVC on Windows of record; GCC/Clang on Linux and macOS for development).

**Primary Dependencies**: Qt 6 (QProcess) in `mg_qt`; Win32 job objects; no new dependency.

**Storage**: The factory's existing run folder (cell attempt records); no new file.

**Testing**: CTest. One test program through `midigenesis_ws factory` with the fake program
(`tests/cli/factory/test_factory_job_object.cpp`, three modes), and the existing runner, factory and studio route tests unchanged.

**Target Platform**: Windows x64 (the job object exists only there). Linux and macOS: no change (the child sets its own
process group before the program runs).

**Project Type**: Desktop application with a command line; this feature is in the Qt layer and the Qt-free factory core.

**Performance Goals**: None new. The extra look costs no wait; the refusal waits at most 5 s for the program it ended.

**Constraints**: Nothing is written to the program before its job step has succeeded. No send again by itself. The
test seam reaches only the fake program (as MG-4574's `testExtraArgs`). `mg_core` stays Qt-free: the factory mapping is
plain C++ in `src/ai/factory/factory_run.cpp`.

**Scale/Scope**: One code path in the runner, one mapping line in the factory, one seam, one test program (three modes) and the
fake program's one new mode.

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- **I. Native toolchains**: no new tool; Windows code inside the existing `#ifdef _WIN32` block. Pass.
- **II. Local-first, offline core**: no outbound connection is added; the fix sends less, never more. `mg_core` is
  untouched by Qt (the factory mapping is Qt-free). Pass.
- **III. Safe optional integrations**: the Claude Code route keeps "no silent fallback, no automatic resend": a refused
  cell is sent only by `factory rerun`. Pass.
- **IV. MIDI correctness**: not touched. Pass.
- **V. Proportionate verification**: the feature's own tests, the runner/factory/studio area tests, and planted faults
  for each claim. Pass.
- **VI. Honest claims**: tests use the fake program only; nothing claims a real model. Pass.
- **VII. Privacy**: no credential is read; the seam adds no recorded value. Pass.

Re-check after Phase 1: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/4698-mg-4698-job-object-failure-refuses/
├── plan.md              # this file
├── research.md          # Phase 0
├── data-model.md        # Phase 1
├── quickstart.md        # Phase 1
├── contracts/
│   └── job-object-refusal.md
├── checklists/
└── tasks.md             # /speckit-tasks
```

### Source Code (repository root)

```text
include/midigenesis/qt/claude_cli.h        # ClaudeCliConfig: test seam testJobFail (0 none, 1 fails while the program runs,
                                            # 2 fails after the program ended by itself)
src/qt/claude_cli.cpp                      # job block: look without waiting, end own child, refused(cli.job_object), started=false
include/midigenesis/qt/factory_cli_route.h # FactoryCliRouteFacts: testJobFailCell, testJobFailMode (fake only)
src/qt/factory_cli_route.cpp               # sets cfg.run.testJobFail for the send of that cell number, fake program only
src/cli_ws/factory_host.cpp                # --fake-job-fail N and --fake-job-fail-after-exit N: song N (fake only)
src/ai/factory/factory_run.cpp             # cli.job_object -> {job_object, refused, pause, "nothing was sent; ..."}
tests/tools/fake_claude_cli.cpp            # FAKE_CLAUDE_MODE=exit_now:N: exits before reading standard input
tests/cli/factory/test_factory_job_object.cpp  # through midigenesis_ws factory with the fake only; modes refused, ended_itself,
                                            # unchanged (CTest cli.factory_job_object_<mode>, Windows only; tests/cli/CMakeLists.txt)
```

**Structure Decision**: The change stays in the existing runner, factory route and factory mapping. The seams follow the
MG-4574 pattern (fake program only, set by the host's `--fake-*` options).

## Agreement with related branches

Checked with `git merge-tree --write-tree` against this branch's base (c4f3744e99) on 2026-12-25: MG-4848
(`feat/mg-4848-cli-loops-stop` 68027c392b), MG-4562 (`feat/mg-4562-early-unsaved-stop` 02d73949df) and MG-4749
(`feat/mg-4749-cancel-stops-sends` 7ee47362d5) merge cleanly into the base except `tests/test-audit.tsv` on MG-4562 (a
generated list, renewed last). The check runs again after the implementation, against this branch's tip.

- MG-4848 adds a refusal before the start (`cli.ended_now`) through the same `refused()` helper and a look for the stop
  key inside the read loop. This feature uses the same helper and adds its refusal after the start, before the write;
  the hunks are apart (MG-4848 changes the lines before `p.start()` and inside the loop).
- MG-4562 adds the transcript seam `testTranscriptFail` and changes the lines after the write. This feature's seam has
  the same form (an int on `ClaudeCliConfig`, set only for the fake program).
- MG-4749 does not change the runner; it changes the studio's provider files. No overlap.
- `src/ai/factory/factory_run.cpp` is also changed by MG-4848 and MG-4562; this feature adds one mapping line next to
  `factory.argv_mismatch`. Any textual conflict is resolved at the join by keeping every mapping line.

## Complexity Tracking

No constitution violation; nothing to justify.
