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

## Results (slot-8, round8/mg-1037-1041-smf)

- `export.bundle_safety`: passed, 18 hand-typed outcomes.
- Combined targeted run of the group (MG-1038..1041 code at 15508e7e0, `ctest --preset agent-ninja-release -j 4 --timeout 900 -R "smf|midi|golden|regression|mgl|import|decompile|production|export|bundle|album|parity|drop_report|gate_reasons|studio|^(governance|docs|oracle|cli)\." -E journal_kill_points`, test token, below normal): 884 of 887 passed. The 3 failures are not from this group: `governance.r6_evidence_build_record` (EBR-007, known), `governance.r8_dispositions` (16 r8 governance tests of other Round 8 features missing from tests/governance/dispositions.json), `governance.r8_loc_census` (no class-table row for resources/*, 20 paths, including files this group did not touch).
