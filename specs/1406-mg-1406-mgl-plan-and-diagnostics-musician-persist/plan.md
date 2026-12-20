# Implementation Plan: Best-of-N plan attempts in `studio song create` (MG-1406)

**Branch**: `feat/g010-mgl` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

`studio song create --attempts N` (1..8) realises the reviewed generation plan at seeds seed..seed+N-1 at the generate step, through the same compile path the draft commit uses (`orch::wb::loadPlan` over the draft's current score), scores each with the MG-086 composite of the profile `studio analyze --composite` chooses (`analysis::chooseCompositeProfile` then `analysis::weightProfileFor`, which never returns an ungated range profile), keeps the best (exact ties to the lowest seed), commits only that seed, and stores the attempt list in the flow record. A pure selection function (`studio::bestAttempt`) holds the rule so the test can check it with planted ties and failures.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: `mg_studio_cli` (Qt-free), `mg_core` (analysis composite, MGL compile through the workbench loader)
**Storage**: flow record on the draft branch (`attempts` field added)
**Testing**: Qt-free check in `mg_core_tests`, CTest name `cli.studio_song.best_of_n_plan`
**Target Platform**: Windows x64 (Linux, macOS via CI)
**Project Type**: CLI command option
**Performance Goals**: N compiles plus N metric passes; N at most 8
**Constraints**: the plan request is made once (no extra provider call); no change without `--attempts`
**Scale/Scope**: src/cli/studio/studio_song.cpp, a new small header/source pair for the selection rule, docs/cli/README.md, one test

## Constitution Check

- Qt-free core: no change to mg_core; the CLI library stays Qt-free. PASS
- No silent remote behaviour: no provider is asked again; attempts are local compiles. PASS
- Transactional changes: only the kept attempt is committed; when all fail nothing is committed. PASS
- Metrics as guards, not quality claims: the result names the profile; the composite is reported as the selection score only. PASS
- Optimisation targets: profile resolution goes through `weightProfileFor`, which refuses ungated range profiles (MG-3706). PASS

## Project Structure

```text
src/cli/studio/studio_song.cpp           # --attempts, attempts block, flow record
src/cli/studio/studio_song_attempts.h    # Attempt struct, bestAttempt(), attemptsJson()
src/cli/studio/studio_song_attempts.cpp
src/cli/studio/CMakeLists.txt (or the file listing mg_studio_cli sources)
docs/cli/README.md
tests/cli/studio/song/best_of_n_check.cpp
tests/core/CMakeLists.txt                # registers cli.studio_song.best_of_n_plan
```

## Complexity Tracking

None.
