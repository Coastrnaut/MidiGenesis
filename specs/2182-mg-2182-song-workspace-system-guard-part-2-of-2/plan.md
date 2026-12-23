# Implementation Plan: Song workspace guards, part 2 (MG-2182)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/2182-mg-2182-song-workspace-system-guard-part-2-of-2/spec.md`; code read
on the branch at 390c9ab207 (contains origin/main 4ed0625108).

## Summary

Four small Qt-free changes, each with one new check program registered under the ledger's test name:

- **AC-1**: a `PartialConfirmation` (the preview hash plus a canonical key of the selection, tracks sorted as a set) made
  by `confirmPreview(preview)`, and an `acceptSelection` overload that takes it and refuses
  `cand.partial.selection_changed` when the preview's selection key differs, before the existing hash check. The current
  `std::string_view confirmedHash` overload stays for existing callers; moving the two studio callers
  (src/gui/candidate_decisions_panel.cpp:465, src/gui/compare_dock.cpp:396) onto the confirmation, and clearing a held
  confirmation when the selection widgets change, is the studio window split.
- **AC-2**: no product change. A new check proves the MG-1559 time lock allows velocity, articulation and controller
  changes and refuses move, resize, addition and removal, both by `regionLockViolations` and through a song-folder commit
  (`ws.service.locked`, message naming "time lock" and the reason).
- **AC-3**: no product change. A new check proves MG-745's whole-song merge check (`semanticFindings`, `commitMerge` with
  `ws.merge.semantic`) catches write skew: both sides changed since the base, each clean against the base, the merge has
  parallel fifths between the two new parts; refused without approval, stored with it.
- **AC-4**: `analysis::isSimilarityScreenMeasure(id)` beside the originality screen; the revision specialist refuses a
  screen objective with `orch.revision.screen_objective` before the "not registered" check; `validateLoopOptions`
  refuses a located constraint naming one (code `orch.auto.loop.options`), beside the seam-guard rule.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev builds)
**Primary Dependencies**: mg_core only (orchestration, workspace, analysis, core); no Qt, no network
**Storage**: song folders (SQLite store) in temporary test folders; no schema change, no migration
**Testing**: four new mg_core programs (Qt-free, offline), registered as `backlog.cap_0544.ac01..ac04_*`; regression:
`core.selective_acceptance_standalone`, `backlog.mg_2882.*`, `backlog.cap_0192.ac06_time_and_edit_locks`,
`core.region_locks`, `core.r6_semantic_merge`, `core.r6_semantic_merge_scripted_approval`, `core.r6_auto_loop`,
`core.orchestration_standalone`
**Target Platform**: Windows x64 of record; Linux/macOS dev builds
**Project Type**: desktop app with a Qt-free core, CLI tools and MCP
**Performance Goals**: none new (one string comparison per acceptance; one prefix test per objective)
**Constraints**: Qt-free core; refusals write nothing; zero outbound connections; existing codes and outputs unchanged
**Scale/Scope**: about 40 lines of product code (AC-1 ~25, AC-4 ~15) and four check programs (~120-200 lines each)

## Constitution Check

- I Native toolchains / Qt-free core: all product code in mg_core; the tests link mg_core only. PASS
- II Offline default: no provider, no network in product code or tests; the autonomous loop's mock-only rule unchanged. PASS
- III Safe integrations: no consent, budget or provider path touched; no resend, no switch. PASS
- IV Durable workspace (Studio 2.0): one workspace service; refusals are pre-commit and write nothing; existing approval
  of semantic merge findings kept; locks unchanged. PASS
- V Proportionate verification: one focused program per AC plus the existing regressions. PASS
- VI Honest quality: screens stay guards, never targets; no metric meaning changes (no CHART metric touched). PASS

Post-design re-check: PASS (no new dependency, schema, golden or public CLI/MCP name; two new diagnostic codes only,
`cand.partial.selection_changed` and `orch.revision.screen_objective`).

## Project Structure

### Documentation (this feature)

```text
specs/2182-mg-2182-song-workspace-system-guard-part-2-of-2/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md, analysis.md
├── contracts/guards.md
└── checklists/requirements.md, checklists/guards.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/selective_acceptance.h   # PartialConfirmation, selectionKey, confirmPreview, overload
src/orchestration/selective_acceptance.cpp                 # the three functions; overload checks key then hash
include/midigenesis/analysis/originality_screen.h          # isSimilarityScreenMeasure, kScreenObjectiveCode
src/analysis/originality_screen.cpp                        # the predicate (prefix list)
src/orchestration/specialists/revision_specialist.cpp      # screen check before findMetricSpec (objectives loop, :64-65)
src/orchestration/autonomy/autonomy_loop.cpp               # validateLoopOptions: located kinds (:349-351)
tests/core_standalone/confirmation_scope_check.cpp         # AC-1
tests/core_standalone/timing_lock_timbre_check.cpp         # AC-2
tests/workspace/semantic_merge/write_skew_merge_check.cpp  # AC-3
tests/core_standalone/screen_objective_check.cpp           # AC-4
tests/candidate_decisions.cmake                            # AC-1 row (after the MG-508 block, line 23)
tests/arrangement.cmake                                    # AC-2 row (after the MG-1559 block, line 89)
tests/core/CMakeLists.txt                                  # AC-3 row (after line 485) and AC-4 row (after the auto loop block, ~1170)
```

**Structure Decision**: product code stays in the files that own each rule; each AC gets its own program so a planted
failure in one does not hide another.

## Splits

- **Studio window slot (new id needed)**: the candidate decisions panel and the A/B compare dock hold a
  `PartialConfirmation` from the moment the person confirms, pass it to the new overload, and drop it when any selection
  widget (tracks, bars, chords, sections) changes; offscreen test. Until it lands the studio keeps today's behaviour.
- **Possible new id (ruling)**: adding the minor-second line clash (analysis::lineClashes) as a merge finding kind. It
  would change MG-745's contract and refuse merges that are stored today without approval, so it is not done here.

## Shared files and order

- selective_acceptance.{h,cpp}: MG-2882 propose path (already on main) is read, not changed; any later id on partial
  acceptance edits beside the new overload.
- autonomy_loop.cpp `validateLoopOptions`: one added rule next to the seam rule; other ids that add options rules touch
  the same function (merge by adding lines).
- tests/core/CMakeLists.txt: append-only rows; tests/candidate_decisions.cmake and tests/arrangement.cmake likewise.
- Lock ids MG-3928 and MG-3931..3938: not touched (classic .mgproj roll and the central lock check); AC-2 adds no lock
  code, so nothing is planned twice.

## Complexity Tracking

None.
