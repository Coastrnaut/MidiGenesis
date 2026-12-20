# Quickstart: MG-1041
1. Build through the build token. 2. `ctest -R "^export\.bundle_safety$"` and the targeted bundle/CLI/studio tests
through the test token. 3. `^(governance|docs)\.`.

## Behavior change

- Exporting a bundle into a folder that already has one now fails with `bundle.exists` unless the caller asks to
  replace it: CLI `midigenesis export ... --replace`, Studio prompt (Replace / Cancel, default Cancel). The old fixed
  `<name>.partial` / `<name>.previous` folders are gone: helper folders carry a unique token (process id, time,
  counter) and folders of those old names belong to the user and are never touched.

## Decisions (convergence T019, reversible)

- `studio export --format package --overwrite` passes replace: `--overwrite` is already the person's explicit choice
  (the studio refuses an existing target without it), so its behavior is unchanged.
- `cli.batch` has no replace choice (Clarifications answer 2), so a setup test `cli.batch_clean` empties its folder
  before each run; `cli.export` and `cli.export_midi_rewritten` re-export into the persistent cli-artifacts folder on
  purpose and pass `--replace`. The benchmark tool and the unit test's failing re-export pass replace explicitly.
- Write failures while staging are `bundle.io` with the writer's code in the message (FR-008); the test hook's failure
  is reported the same way.

## Amendment 001 (interrupted replace, one revision)

1. Build `mg_core_tests`, the CLI and the Studio through the build token.
2. Test token: `ctest -R "^(export\.bundle_safety|core\.r6_export_drop_report|core\.shell_recovery)"`, then the bundle, CLI
   export, parity, album and Studio recovery-message tests, then `^(governance|docs)\.`.
3. Expected: every outcome line of `export.bundle_safety` equals `expected.txt`; the lines from `stopped_` on belong to
   the amendment.

The fault-injection tests for a stop during export are written and compiled, not run: run deferred to the final test run
(owner direction 2026-12-12). No line of this section claims a test result.

Compiled 2026-12-12 at b66d32146, warnings as errors, 548 steps, exit 0: the targets of T031. Not linked: `mg_core_tests`
(the program that runs the tests), the Studio and `midigenesis_ws`. Windows only.

## Results (slot-8, round8/mg-1037-1041-smf)

- `export.bundle_safety`: passed, 18 hand-typed outcomes.
- Combined targeted run of the group (MG-1038..1041 code at 15508e7e0, `ctest --preset agent-ninja-release -j 4 --timeout 900 -R "smf|midi|golden|regression|mgl|import|decompile|production|export|bundle|album|parity|drop_report|gate_reasons|studio|^(governance|docs|oracle|cli)\." -E journal_kill_points`, test token, below normal): 884 of 887 passed. The 3 failures are not from this group: `governance.r6_evidence_build_record` (EBR-007, known), `governance.r8_dispositions` (16 r8 governance tests of other Round 8 features missing from tests/governance/dispositions.json), `governance.r8_loc_census` (no class-table row for resources/*, 20 paths, including files this group did not touch).

## Results (slot-3, feat/g-unblock-1 at main 452e22879c, 2026-12-20)

T032, through the test token (`ctest --preset agent-ninja-release -j 8 --timeout 900`, normal priority):
- `export.bundle_safety`, `core.r6_export_drop_report` and `core.shell_recovery` passed.
- Bundle, CLI export, parity, album and Studio recovery tests passed: `oracle.export_bundle`, `oracle.cli_bundle`,
  `governance.r6_bundle_canonical`, `governance.r6_bundle_verify`, `governance.r6_bundle_volatile_split`, `cli.export`
  and the other `cli.export_*` tests, `cli.r6_parity_golden`, `cli.r6_parity_execute`, `core.album`, `cli.lanes.album`,
  `test_export`, `test_shell_parity`, `test_recovery_messages`, `test_studio_recovery`, `test_recovery_journal_kept`,
  `core.revision_store_recovery`, `core.workspace_recovery_standalone`, the `export.smf_*` tests. 30 of 30 passed;
  `export.musicxml_xsd` reported skipped (its own skip rule).
- Amendment 002's dry-run test `core.r6_studio_export_manifest` passed (1 of 1).
- `^(governance|docs)\.` is not run by agents since owner decision 96 (cycle-time rule 2); the gate and CI run it.
