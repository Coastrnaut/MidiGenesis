# Tasks: Lab arm declared-key check (MG-889)

**Input**: specs/889-mg-889-lab-arm-declared-key-check-declared-key-and/ (spec, plan, research, data-model,
contracts/lab-arm-key-report.md, quickstart)
**Tests**: test-first (cli.r6_lab_arm_key_report is written before the option exists and fails with a usage error).

## Phase 1: Setup

- [X] T001 Confirm the estimator settings adherence uses for KeyEvidence::NotesOnly (src/analysis/analysis.cpp) and record them in research.md if they differ from KeyMode::NotesOnly with default profile and input

## Phase 2: Foundational

- [X] T002 Register cli.r6_lab_arm_key_report next to cli.r6_studio_lab_commands in tests/cli/CMakeLists.txt (midigenesis_ws, -DWS -DREPO -DWORK, PASS_REGULAR_EXPRESSION "cli.r6_lab_arm_key_report: OK", TIMEOUT 900, the Qt PATH environment)

## Phase 3: User Story 1 - See the declared and the realised key (P1)

**Independent test**: cli.r6_lab_arm_key_report.

- [X] T003 [US1] Write tests/cli/studio/lab/r6_lab_arm_key_report.cmake: P001 text, `--prompt-id P001 --genre-hint ambient --tempo-hint 66 --seed 2026`, arms A0, A1, A2 with `--key-report` twice (byte-identical), `key_report.declared` "D minor", `notes_only` present, `pc_histogram` 12 numbers summing to 1 within 1e-5, `mode_agrees`/`tonic_agrees` boolean or null; the run without the option has no `key_report` and the same `smf_sha256`, and equals the option run with `key_report` removed
- [X] T004 [US1] include/midigenesis/evolution/lab_commands.h: `ArmRequest::keyReport` (bool, default false); comment the key_report member in ArmOutput
- [X] T005 [US1] src/evolution/lab_commands.cpp runArm: `key_report` per data-model.md ("declared: string or null", "stored: null when the song does not declare one", "notes_only: the MG-736 canonical key result (KeyMode::NotesOnly, kk, duration)", "pc_histogram: duration share per pitch class C..B over pitched tracks, 6 decimals; all 0 without pitched notes", "mode_agrees/tonic_agrees: null if either missing or the estimate is undefined")
- [X] T006 [US1] src/cli/studio_lab.cpp: `key_report` boolean param in the `lab arm` catalog row and the output schema; cmdArm sets q.keyReport (ignored with --replay)
- [ ] T007 [US1] Regenerate the CLI docs that list the catalog (docs/lab/reference/cli/command-catalog.md, cli.md, parity report) with their generators after the build

## Phase 4: User Story 2 - Trace P001 and route the cause (P1)

- [ ] T008 [US2] Run the three arms with `--key-report` on the slot build and write specs/889-mg-889-lab-arm-declared-key-check-declared-key-and/trace.md: declared, stored, estimate (key, score, runner-up, margin), histogram per arm, the verdict (a)/(b)/other with its evidence, and the proposed follow-up id

## Phase 5: Polish

- [ ] T009 Run `ctest -R "^(cli\.r6_studio_lab_commands|cli\.r6_lab_arm_key_report)$"` and the governance/docs ctest on the slot build

## Dependencies

T001 -> T002 -> T003 (fails) -> T004 -> T005 -> T006 -> build -> T007 -> T008 -> T009.

## Implementation strategy

MVP is US1 (T003-T006); US2 uses the built option.
