# Implementation Plan: An edit isn't rejected only because the key estimate flipped

**Branch**: `fix/mg-4237-key-flip` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4237-mg-4237-flipped-key-estimate-does-not-reject-an-edit/spec.md`

## Summary

The brief re-check (`recheckBriefConstraints`) gets a key rule version. `estimate_v1` is today's rule, unchanged. The new
rule `scale_share_v2` (named by the studio window and new callers; every default stays `estimate_v1`) keeps the key field, with a warning, when the notes-only estimate leaves the asked key but the song
still declares the same key (or the asked key) and the share of note time inside the asked scale did not fall. In that case,
and whenever the estimate leaves the asked key, the result carries a key detail (both estimates, margins, shares, declared
keys, rule, outcome). The critique iteration and the autonomous loop pass the configured rule; `studio auto run`, `auto album` and `auto revise` take
`--key-recheck estimate-v1|scale-share-v2` (absent: `estimate-v1`). The estimate, the instrument and the loop's own checks are not touched.

## Technical Context

**Language/Version**: C++20 (MSVC on Windows of record; GCC/Clang on Linux and macOS)

**Primary Dependencies**: mg_core only (analysis, orchestration); the CLI change is in the studio command layer

**Storage**: the loop's decision log (`mg.auto.decision/1` records in the workspace); two optional step keys are added

**Testing**: one core test in `mg_core_tests` (`core.mg4237_key_flip_recheck`) and one CLI script test through
`midigenesis_ws studio auto run` / `studio auto log` (`cli.mg4237_key_flip_auto_run`), both registered in
`tests/task_runs.cmake`

**Target Platform**: Windows x64 (record), Linux x64, macOS arm64

**Project Type**: desktop application with a Qt-free core and CLI

**Performance Goals**: one extra pass over the notes of both songs, only when the estimate left the asked key

**Constraints**: Qt-free core; offline; byte-identical records for every case outside the flip; no MGL schema change; files
owned by other agents untouched (`revision_arms.cpp`)

**Scale/Scope**: 6 source files, 2 new tests, 1 test registration file

## Constitution Check

- I. Native toolchains: plain C++ and CMake; no new tool. Pass.
- II. Local-first, offline, deterministic core: the rule is a pure function of the two songs and the brief; mg_core gains no
  Qt or network. Pass.
- III. Modular engines: the rule is chosen by an option with a named default; the old rule stays callable by name. Pass.
- IV. Verified MIDI correctness: the CLI test reads the run back through `studio auto log`, as a person would. Pass.
- V. Proportionate verification: one core test (precise values, planted old rule) and one user-path test. Pass.
- VI. Honest, no unsupported claims: the warning says that the estimate moved and that the edit is kept; it makes no claim
  that the song is in key. Pass.
- VII. Provenance and privacy: no new data leaves the machine; records hold only key names and numbers. Pass.

Post-design re-check: unchanged, all pass.

## Project Structure

### Documentation (this feature)

```text
specs/4237-mg-4237-flipped-key-estimate-does-not-reject-an-edit/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/key-recheck.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/critique_iteration.h   KeyRecheckRule, BriefFieldStatus status, RecheckResult key detail + warnings, IterationOptions.keyRecheck
src/orchestration/critique_iteration.cpp                  the v2 rule in recheckBriefConstraints; recheckGate; iterateCritique passes the rule
include/midigenesis/orchestration/autonomy_loop.h        LoopOptions.keyRecheck; LoopStep.warning, LoopStep.keyCheck
src/orchestration/autonomy/autonomy_loop.cpp              recheck step uses the rule, records warning and key_check
src/cli/studio/studio_auto.cpp                            --key-recheck parameter, catalog schema text
src/cli/studio/studio_core.cpp                            flag -> parameter mapping
tests/orchestration/recheck/key_flip_recheck_check.cpp    core test (new)
tests/orchestration/recheck/key_flip_auto_run.cmake       CLI test (new)
tests/orchestration/recheck/key_flip/*.json               mock scripts (new)
tests/task_runs.cmake                                     registrations
```

**Structure Decision**: single project; the rule lives next to the re-check it changes (orchestration), reading the frozen
analysis functions only.

## Complexity Tracking

No constitution violation.
