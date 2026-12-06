# Contract: evidence build freeze commands

Both commands are offline, stdlib Python, run with `python -I`, and use the R6-061 exit classes only: 0 the command
did its job (verdict in the JSON `outcome` on stdout), 2 usage, 3 io (unreadable file, git or cmake not startable),
5 validation (malformed ledger, parser-inputs or record JSON). No other code.

## build-freeze

```
python -I scripts/experiments/evidence.py build-freeze [--commit REV] [--check-only] [--rebuild] [--root DIR]
```

- `--commit` default `main`; must resolve to a commit that is `main` or an ancestor of it.
- `--check-only`: preconditions only; nothing is built or written.
- `--rebuild`: allowed only when a record for the same commit exists; builds into
  `out/r6-evidence/<commit>-rebuild-<n>/` and reports whether its version fields equal the record (never the sha256).
- Outcomes: `frozen` (record written), `preconditions_ok` (check-only), `refused_preconditions` (open ids listed in
  `problems`), `refused_parser_inputs`, `refused_commit_not_on_main`, `already_frozen`, `build_failed` (configuration
  and step named), `build_inconsistent` (CLIs of one configuration disagree, or sourceCommit differs from the freeze
  commit), `rebuild_matches`, `rebuild_differs`.
- Reads only: the ledger, parser-inputs.json, evidence-build-preconditions.json, tests/fixtures/r6/manifest.json and
  tests/fixtures/r6/holdout/sealed.sha256 at the freeze commit, git metadata, the built trees. Never the sealed
  holdout folder or its backup.
- Writes: `{main}/out/r6-evidence/<commit>/{src (removed at the end),trees,logs,release,core-release,fp-fast-probe}`
  and docs/lab/engineering/rounds/round6/evidence-build.json in `--root`.

## build-check

```
python -I scripts/experiments/evidence.py build-check record|after-products|configurations [--root DIR]
```

- Outcomes: `ok`, `pre_freeze` (no record), `build_input_after_freeze`, `history_missing`, `predecessor_open`,
  `checked_list_differs`, `record_incomplete`, `fp_split_wrong`, `qt_split_wrong`, `compiler_differs`,
  `built_outside_bin_root`, `parser_inputs_undecided`, `runner_check_failed`, `absolute_path_in_record` (a drive
  letter, UNC or leading-slash path anywhere in the record, FR-015).
- Last line `evidence build <check>: OK` only for `ok` and `pre_freeze`.

## Runner (unchanged, MG-666)

`run_experiment.py ... --bin-root {main}/out/r6-evidence/<commit>` compares each listed CLI's `--version --json`
(sourceCommit, buildType, fpMode, qt, compiler) with the record; a mismatch is `not_run: wrong_build`.
