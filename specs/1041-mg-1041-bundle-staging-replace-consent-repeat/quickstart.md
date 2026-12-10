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
