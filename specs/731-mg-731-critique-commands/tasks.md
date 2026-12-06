# Tasks: Critique commands (MG-731)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/studio-critique.md, quickstart.md
**Tests**: required (test-first).

## Phase 1: Setup

- [x] T001 Create tests/cli/studio/critique/critique.cmake (included from tests/CMakeLists.txt) registering core.r6_studio_critique_run (mg_core_tests program r6_studio_critique_check, mode run, links mg_studio_cli) and cli.r6_studio_critique (mode cli, midigenesis_ws when the target exists, Qt bin on PATH, transcript r6_studio_critique_transcript.txt); add the program to tests/r6/end_user_paths/honesty-reasons.json

## Phase 2: Foundational

- [x] T002 Declare `addCritiqueCommands` in src/cli/studio_core.h, register it in src/cli/studio_commands.cpp, map options `--critic`, `--role`, `--revision` (existing) to params, add the exact exit row `studio.critique.provider_required` (7) in src/cli/studio_core.cpp
- [x] T003 Critique record helpers in src/cli/studio_critique.cpp: event `studio.critique.recorded`, payload schema `mg.studio.critique/1` (id = event id, critic "independent|role", role, revision, content_hash, state "recorded|staged", basis "diagnostic, not quality", thresholds {flag_threshold, max_findings, metrics[]}, findings count, report, provenance {source "offline|mock|replay", provider_class, is_mock, live, cost_usd 0, calls, fallback_reason}, at); no transcript, prompt or credential; load scans at most 100000 events

## Phase 3: User Story 1 - Independent critic (P1)

- [x] T004 [US1] Write mode `run` part 1 of tests/cli/studio/critique/critique_check.cpp: result fields, basis, thresholds; two runs byte-identical reports equal to `orch::critique(CriticInput{score})` of the revision; `--revision` of an older revision; malformed and unknown revision exit 2 `ws.service.revision`; `--provider`/`--role` with the independent critic exit 2; dry run not recorded; an empty song exits 0 with the critic error in the report
- [x] T005 [US1] Implement `critique run` (independent) in src/cli/studio_critique.cpp

## Phase 4: User Story 2 - Role critic (P1)

- [x] T006 [US2] Extend mode `run`: role critic on a mock script (state staged, mock labels, 0 USD, commentary, main unchanged, one provider call); no `--provider` exits 7 `studio.critique.provider_required`; `local:` exits 7 `studio.provider.unavailable_in_cli`; a faulting mock exits 10, nothing recorded; a listening claim drops the commentary with the reason
- [x] T007 [US2] Implement the role critic path of `critique run` in src/cli/studio_critique.cpp

## Phase 5: User Story 3 - List and show (P2)

- [x] T008 [US3] Extend mode `run`: `critique list` (order, `--critic` filter), `critique show <id>` equals the run's record and report; unknown id exits 2 `studio.usage.critique`
- [x] T009 [US3] Implement `critique list|show` in src/cli/studio_critique.cpp
- [x] T010 [US3] Write mode `cli` of tests/cli/studio/critique/critique_check.cpp: midigenesis_ws on a temporary project (init, critique run twice, list, show, role critic with a mock) with the transcript; prints "skip: ..." and its OK line when midigenesis_ws is absent

## Phase 6: Polish

- [x] T011 Regenerate docs/lab/reference/cli/command-catalog.md, the studio action audit (tests/cli/studio/audit, docs/lab/reference/cli/studio-action-audit.*) and docs/cli/README.md exit rows; the catalog tests pass
- [x] T012 Build, run `ctest -R "^(core\.r6_studio_critique_run|cli\.r6_studio_critique)"` and the studio catalog/audit tests; write `.autonomy/evidence/MG-731/named-tests.log`

## Dependencies

T001-T003 before stories; US1 before US2 (same handler); US3 after US1. T011-T012 last.

## Parallel

T004 (test) and T003 (helpers) touch different files; otherwise the handler file serializes the work.

## Strategy

MVP is US1 (the independent critic); US2 and US3 follow in the same file.

## Phase 7: Convergence

- [x] T013 Document in specs/731-mg-731-critique-commands/data-model.md and contracts/ that the `studio.critique.recorded` event holds the report by reference (`report_hash`, a Diagnostic blob, because an event payload holds at most 16 KiB) and that `critique show` resolves it, per FR-006 (partial)
