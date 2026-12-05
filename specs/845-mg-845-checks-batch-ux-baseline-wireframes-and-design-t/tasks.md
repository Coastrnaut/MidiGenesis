# Tasks: Checks batch: UX baseline, wireframes and design tokens

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md, quickstart.md
**Tests**: required (preamble S5). Named tests: `ux.usability_baseline`, `ux.wireframes`, `design.tokens`,
`governance.r6_repo_check_batch_parity`; kept harness tests `design.tokens_negative`, `ux.wireframes_negative`,
`ux.usability_baseline_negative`, `core.pianoroll_palette_oracle`.

## Phase 1: Setup

- [ ] T001 Configure the slot (`cmake --preset windows-msvc`), record `ctest --preset windows-msvc-release -N` as `.autonomy/evidence/MG-845/ctest-names-before.txt`
- [ ] T002 Record old verdicts of the current tree: `ctest -V -R "^(ux\.usability_baseline|ux\.wireframes|design\.tokens|core\.pianoroll_palette_oracle)"` log in `.autonomy/evidence/MG-845/old-ctest.log`

## Phase 2: Foundational (blocking)

- [ ] T003 [P] Header-only ordered JSON helper (parse keeping order, Python `==`, `json.dumps`, `repr`/`str`, `round`, fixed formatting, `PyError` kinds, UTF-8 code point utilities) in `tools/repo_check/helpers/py_json.h`
- [ ] T004 [P] Header-only XML reader (elements, attributes, text/tail, entities, comments, PIs, namespaces as `{uri}local`) in `tools/repo_check/helpers/xml_lite.h`
- [ ] T005 Tool-then-check driver (runs the tool with TIMEOUT 600, passes `--raw/--tool-exit/--tool-stderr/--elapsed-s`, optional `--revision`/`--date`) in `tests/repo_check/drivers/r6-269-tool-check.cmake`

## Phase 3: User Story 1 + 2 - design tokens (P1)

Goal: `design.tokens`, `design.tokens_negative`, `core.pianoroll_palette_oracle` verdicts unchanged in C++.
Independent test: `mg_repo_check design-tokens check`, `--self-test`, `oracle --dump`.

- [ ] T006 [US2] Planted cases (all 23 harness tests of test_design_tokens.py incl. track-style id stability, plus malformed tokens exit 2) written first in `tools/repo_check/checks/design_tokens.cpp` selfTest; they fail against an empty run body
- [ ] T007 [US1] Port evaluate/check_palette/check_icon/check_rest/report_text/run (`check`, `report`) in `tools/repo_check/checks/design_tokens.cpp`
- [ ] T008 [US1] Port the palette oracle as `design-tokens oracle` (driver inputs or `--dump FILE`; planted mismatch cases in selfTest) in `tools/repo_check/checks/design_tokens.cpp`

## Phase 4: User Story 1 + 2 - wireframes (P1)

Goal: `ux.wireframes`, `ux.wireframes_negative` unchanged. Independent test: `ux-wireframes check`, `--self-test`.

- [ ] T009 [US2] Planted cases (the 18 harness tests of test_ux_wireframes.py) first in `tools/repo_check/checks/ux_wireframes.cpp` selfTest
- [ ] T010 [US1] Port the renderer (byte-exact SVG and doc section), capability-map reader and `check` in `tools/repo_check/checks/ux_wireframes.cpp`

## Phase 5: User Story 1 + 2 - usability baseline (P1)

Goal: `ux.usability_baseline`, `ux.usability_baseline_negative` unchanged. Independent test: `ux-baseline verify`, `--self-test`.

- [ ] T011 [US2] Planted cases (the 23 harness tests of test_ux_baseline.py, synthetic raw from the MG-303 tables, committed baseline verifies) first in `tools/repo_check/checks/ux_baseline.cpp` selfTest
- [ ] T012 [US1] Port the MG-303 table parser, klm/stats/targets, render, verify, compare, `check`/`verify`/`render`/`write` in `tools/repo_check/checks/ux_baseline.cpp`

## Phase 6: User Story 3 - parity, switch and delete (P2)

- [ ] T013 [US3] Reconfigure and build Release; run the named and kept tests still on Python (green) and every new self-test
- [ ] T014 [US3] Parity runner `.autonomy/evidence/MG-845/parity_run.py`: old vs new on the current tree and every planted harness case; writes `parity.md` and `tests/repo_check/parity/r6-269.json` with repository-relative paths only (no personal paths or credentials, FR-013)
- [ ] T015 [US3] Red test: a parity record with one differing verdict makes `governance.r6_repo_check_batch_parity` fail (log `.autonomy/evidence/MG-845/red-batch-parity.log`)
- [ ] T016 [US3] Switch commit: registrations in `tests/repo_check/batches/r6-269.cmake`, `tests/round3_ux.cmake`, `tests/qt/CMakeLists.txt`, `tests/pianoroll.cmake`; delete the 7 Python files; parity record; same commit
- [ ] T017 [US3] Reconfigure; `ctest -N` names after as `ctest-names-after.txt`, `ctest-names.diff` empty; current-tree `ux.usability_baseline` new verdict from `ctest -V`
- [ ] T018 Wording commit: generated sections and prose name the replacement commands (design-system.md, usability-baseline.md, wireframes.md, screens.json/tokens.json notes, palette check comments, scripts inventory if checked); regenerate with the new commands; checks stay green

## Phase 7: Polish

- [ ] T019 Portability scan of the new files (no windows.h, Win32, COM, cmd, powershell) logged in `.autonomy/evidence/MG-845/portability.log`
- [ ] T020 Test-count check: `ctest --preset windows-msvc-release -N -R "^(ux\.usability_baseline|ux\.wireframes|design\.tokens|governance\.r6_repo_check_batch_parity)"` lists the 4 named tests plus the 3 kept `_negative` tests (Total Tests: 7); the `$`-anchored regex gives Total Tests: 4; record both (SC-001)
- [ ] T021 Run the named tests plus kept harness tests (Release); core-release build and tests skipped (B6, gate covers)
- [ ] T022 Merge main, Release build, full Release ctest `-j 8` below normal; evidence summary `.autonomy/evidence/MG-845/summary.md` (command, exit, log sha256, revision); scan evidence for personal paths (FR-013)
- [ ] T023 Checklist count 0 for every file; P9 report

## Dependencies

T001-T002 → T003-T005 → (Phase 3, 4, 5 in any order; each check file is independent) → T013 → T014 → T015-T016 → T017 → T018 → Phase 7.

## Parallel examples

T003 and T004 are disjoint headers; T006-T008, T009-T010 and T011-T012 touch disjoint check files.

## Implementation strategy

MVP: design tokens (Phase 3), which also carries the palette oracle; then wireframes and baseline; switch only after all
three have parity.
