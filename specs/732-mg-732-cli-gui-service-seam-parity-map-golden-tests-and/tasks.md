# Tasks: CLI-GUI service-seam parity map, golden tests and repeat identity (MG-732)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/parity-check.md, quickstart.md
**Tests**: required (test-first: the check program is the test).

## Phase 1: Setup

- [x] T001 Create tests/cli/studio/parity/parity.cmake (included from tests/CMakeLists.txt) registering governance.r6_cli_parity (mode map, repo root), cli.r6_parity_golden (mode golden), cli.r6_parity_execute and cli.r6_studio_repeat_identity (modes execute|repeat, midigenesis_ws or `none`) on the mg_core_tests program r6_cli_parity_check (links mg_studio_cli, mg_core)

## Phase 2: Foundational

- [x] T002 Map loader and rules in tests/cli/studio/parity/parity_check.cpp: schema `mg.cli_parity.map/1`; command kinds "seam|cli_only|divergent", IA kinds "seam|divergent|exempt"; `cli` hops [{file, calls[]}] required for every command entry; `gui` hops required for seam commands and divergent entries; `reason` required for divergent; `class` one of `exemption_classes` for exempt

## Phase 3: User Story 1 - Checked map (P1)

- [x] T003 [US1] Mode map: completeness against `builtinRegistry().rows()` and IA items of kind action|dialog (unmapped, stale), field rules, static token scan of every hop file, deterministic report (counts per kind, divergent pairs with reasons, and every studio action audit coverage-map row (tests/cli/studio/audit/coverage-map.json) whose command the parity map disagrees with) written with `--write` and compared otherwise; prints `PARITY <kind> <detail>` per defect and `r6_cli_parity_check: OK map ...`
- [x] T004 [US1] Write docs/lab/reference/cli/parity-map.json: exemption classes; 6 seam commands (branch merge, branch promote, branch switch, revision restore, history search, plan apply) with CLI chain; export divergent (the window turns on the originality screen) and GUI hops; divergent commands (song create, role run, proposals accept|reject|list|show, consent show|record, provider send, budget show|check|set) with GUI hops and reasons; every other command cli_only with its handler file and main call; every IA action and dialog
- [x] T005 [US1] Generate docs/lab/reference/cli/parity-report.md with `r6_cli_parity_check map <root> --write`

## Phase 4: User Story 2 - Golden parity (P1)

- [x] T006 [US2] Mode golden: one case per golden seam command (merge, promote, switch, restore, history search, plan apply) on equal in-memory fixtures, plus an export divergence probe that expects exactly manifest.json and originality_screen.json to differ: CLI through `studio::run`, direct through the seam calls as src/gui/document.cpp (and history_search_dialog.cpp, mainwindow.cpp) make them; compare content hashes / canonical results / bundle file hashes; a golden command without a case fails; transcript r6_parity_golden_transcript.txt

## Phase 5: User Story 3 - Execute and repeat identity (P1)

- [x] T007 [US3] Script fixtures tests/cli/studio/parity/scripts/<command>.jsonl (setup lines then the command line) for every seam command, run with `studio run --script S --transcript T --input F --clock 2026-01-01T00:00:00Z --seed 1`
- [x] T008 [US3] Mode execute: every script through midigenesis_ws; exit 0 and every line ok (cli.r6_parity_execute); `skip: ...` without midigenesis_ws
- [x] T009 [US3] Mode repeat: every script twice in fresh processes in the same folder, stdout bytes equal; in process the dry-run vs committed content hash of every writing seam command; transcript r6_studio_repeat_identity_transcript.txt (cli.r6_studio_repeat_identity)

## Phase 6: Polish

- [x] T010 Build, run the four tests and the governance/docs tests; write `.autonomy/evidence/MG-732/named-tests.log`; report the divergent pairs found as engineering follow-ups in the plan's notes

## Dependencies

T001-T002 first; US1 (T003-T005) before US2/US3 (the map names the seam and golden commands). T007 before T008-T009.

## Parallel

T004 (map data) and T003 (checker code) are different files.

## Strategy

MVP is US1 (the checked map); golden and repeat tests follow in the same program.

## Phase 7: Convergence

- [ ] T011 Add an "Engineering follow-ups" note to specs/732-mg-732-cli-gui-service-seam-parity-map-golden-tests-and/plan.md listing the divergent commands (export among them) and the studio action audit disagreements found, pointing to docs/lab/reference/cli/parity-report.md, per FR-008 / T010 (partial)
