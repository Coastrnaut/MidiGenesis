# Implementation Plan: MG-3016 Album repairs named with score before, after and difference

**Branch**: `feat/spec-ahead-5` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Record on each `AlbumRepair` the album score before (and, when a candidate was checked, after) the repair, and write in the album run result per repair: `name` (the taxonomy meaning of the code), `score_before`, `score_after`, `score_difference` and `kept`. The decision log records keep their exact content, because the result gets its own writer and `AlbumRepair::toJson` (used for the log steps) is not changed.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core composer (album loop), orchestration (failure taxonomy)
**Storage**: the result JSON only; the decision log is untouched
**Testing**: a new case in a core standalone program under `tests/r6/autonomy/album/` using the existing planted albums of `auto_album_locality_check.cpp`; existing `core.r6_auto_album_loop`, `core.r6_auto_album_locality`, `cli.r6_auto_album` keep passing
**Target Platform**: Windows x64 of record; Linux and macOS development
**Project Type**: Qt-free core plus studio command
**Performance Goals**: none (a few integers per pass)
**Constraints**: offline or mock provider only; deterministic; record steps byte-identical
**Scale/Scope**: 2 source files, 1 header, 1 schema string, 1 test file, CMake registration

## Constitution Check

- I toolchains: C++20. PASS
- II offline deterministic: the album loop stays offline/mock, no wall clock in the new fields. PASS
- III modular, Qt-free core: mg_core only. PASS
- IV MIDI correctness: not touched. PASS
- V proportionate verification: planted albums that already produce accepted, held_broken and lock repairs; 3 planted wrong results. PASS
- VI honest claims: the score is the loop's decision score, named as such; not a metric. PASS
- VII provenance: test albums are made-up fixtures. PASS

Post-design: PASS.

## Project Structure

### Documentation

```text
specs/3016-mg-3016-cap-evaluation-metrics-repair-report-eng/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/album-repair-entry.md
└── tasks.md
```

### Source Code

```text
include/midigenesis/composer/autonomous_album.h   EDIT AlbumRepair: + satisfiedBefore, faultsBefore (int),
                                                       std::optional<int> satisfiedAfter, faultsAfter; + Json resultJson() const
src/composer/autonomous_album.cpp                 EDIT fill the new members in the pass loop (lines ~576-644); NEW AlbumRun::resultJson()
                                                       = toJson() with `repairs` from AlbumRepair::resultJson(); AlbumRun::toJson and
                                                       AlbumRepair::toJson unchanged (toJson feeds the album_stop record, lines 430-435)
src/cli/studio/studio_auto.cpp                    EDIT line ~871 `run.value().resultJson()` instead of `toJson()`; kAlbumOutput (line ~894): `repairs` items description names the new keys
tests/r6/autonomy/album/album_repair_report_check.cpp  NEW
tests/core/CMakeLists.txt                         EDIT register program and entries (pattern lines 1792-1796)
tests/r6/end_user_paths/honesty-reasons.json      EDIT reviewed entry
tests/resources/generated/reference/interfaces/interface-index.json  REGENERATE if the output schema text is indexed
```

Code read for this plan:
- `src/composer/autonomous_album.cpp:136-145` `AlbumRepair::toJson` (pass, track, code, accepted, reason, branch): used for the `album_repair` log step in both branches (line ~605 directly, line ~637 as `rev` plus `outcome`, `seed`, `satisfied_before`, `satisfied_after`, `located_cleared`). Not changed.
- `:147-166` `AlbumRun::toJson` writes `repairs` from `r.toJson()`; it is also the `album_stop` record body (`:430-435`), so it stays unchanged and a new `AlbumRun::resultJson()` carries the added keys.
- `:509-540` `CheckState{report, faults, satisfied}`; `:89-99` `satisfiedCount`, `betterScore`.
- `:570-644` the pass: `current` (before), `after.value()` (candidate), reasons lock / not_better / held_broken / accepted; `!candidate[i]` = no realised candidate.
- `include/midigenesis/orchestration/autonomy_faults.h:26-31` `FailureCode{code, family, meaning, ...}`, `failureCode(code)`.
- `src/orchestration/autonomy/autonomy_faults.cpp:34-37`: the four album codes and their meanings.
- `tests/r6/autonomy/album/auto_album_locality_check.cpp:70-160`: planted albums giving a duplicate repair (t3), an accepted relation repair (t2) and a held_broken repair (t2); reused via `album_loop_common.h`.
- `src/cli/studio/studio_auto.cpp:889-899` `kAlbumOutput` (`repairs` items are untyped objects).

**Structure Decision**: separate result writers (`AlbumRepair::resultJson`, `AlbumRun::resultJson`) so the log record bytes cannot change.

## Complexity Tracking

None.
