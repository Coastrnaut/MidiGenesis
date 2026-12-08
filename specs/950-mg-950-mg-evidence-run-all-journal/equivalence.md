# Equivalence report: `mg_evidence run-all` against evidence.py run-all (MG-950)

Old code: `scripts/experiments/evidence.py` main's run-all rules, plan, run_all, run_entry, summarize_status, Journal,
checksum, stage_inputs, outputs_of, atomic_write and point. New code: `tools/evidence/runall.cpp` and
`tools/evidence/journal.cpp`, over the MG-908 registry and selfcheck libraries (preflight and postflight exposed as
`selfcheckPreflight` / `selfcheckPostflight`) and the MG-910 bundle writer. The kill-point hook lives in
`tools/evidence/files.cpp` (atomicWrite fires `atomic:<name>`; the bundle writer fires `bundle:mid`), inert unless
`--test-pause-file` is given. Each entry runs through `mg_evidence run --entry` (MG-951).

## Inputs and classes

- D: the repository's registry and experiments file, read only, for the `--dry-run` plan (row O1).
- P: the MG-786 planted pipeline root (tests/r6/pipeline/orchestrator, entries E81..E87: two censuses, one after both,
  a failing analysis and the entry after it, a paid and a live-model entry) with the dev binaries (row O2), and the
  MG-789 three-entry root of the resume and kill-point tests.
- S: the planted journal faults (torn last record, damaged earlier record, unlisted entry file) and a stand-in runner
  (`--test-runner`) writing a result without `outcome`.

Decision (reversible): row O2 uses the MG-786 planted fixture root rather than a 42-row synthetic mirror of the
registry; it covers every decision and status the mirror would (ran, failed, blocked_by, not_run cost class, waves of
two with `--jobs 2`) at a fraction of the run time.

## Comparisons

- O1: `run-all --dry-run` stdout bytes of both tools on the repository; usage refusals `--jobs 9`, unknown `--only`,
  `--bin-root` with `--dev-bin` exit 2 in both.
- O2: both tools on the same root, folder `run`, `--clock` fixed: exit, stdout document, plan.json, summary.json, every
  `content/` entry of bundle.zip and the content root. A planted changed byte is reported. The same comparison runs
  again with E82's registry entry_sha256 made stale (plan decision and summary outcome entry_hash_mismatch).
- Journal: the three faults resumed by each tool give the same exit, outcome, torn record, deviations, first_rerun,
  reused and rerun lists (stale_journal for the damaged record; `unlisted file: E-81/extra.txt`).
- Resume and kill points: governance.r6_journal_resume and the four governance.r6_journal_kill_points shards run their
  unchanged cases once per tool and require both tools' reference content roots to be equal.

Declared volatile in the comparison (not a tool difference): the summary entries' `manifest_sha256`, because the
studio CLI prints fresh workspace, branch and revision ids (uuid v7) on every call and the manifest hashes the
recorded-input index; two runs of the same tool differ the same way. The canonical bundle content still compares
equal. evidence.py's stdout is text mode (CRLF on Windows); mg_evidence writes LF; the comparison strips CR.

## Condition 10: old silent defaults

| Old default | New class |
|---|---|
| `(res or {}).get("outcome")` | required in an existing result.json: missing gives status failed `missing_key: outcome in E-NN/result.json`, exit 5 after the summary (declared) |
| `(res or {}).get("reason")` | optional (absent means null) |
| `(man or {}).get("songs")` | required in an existing manifest.json: `missing_key: songs in E-NN/manifest.json` |
| no result.json / manifest.json at all | as before (null outcome, `runner exit N`) |

## Condition 5: raise map

| Old | New |
|---|---|
| Fail(EXIT_IO) output folder not empty, no journal.jsonl | exit 3, same text |
| Fail(EXIT_USAGE) option rules | exit 2, same text |
| OSError when the runner cannot start (traceback) | status failed `runner start failed: <detail>` (declared) |
| subprocess timeout 7200 s gives `runner timeout` | the same: the entry starts through `mg_evidence_poll exec` with 7200 s; a timeout gives runner_exit null, `runner timeout`, no runner.log (planted case with the test-only `--test-entry-timeout 2`) |

## Declared differences (5.3)

- run.log and journal.jsonl are environment files (bundle environment part); journal `inputs_sha256` of entry stages
  follow runner.log, whose stderr text can differ when an analysis writes to stderr.
- Journal appends are flushed, not fsynced.
- `--test-runner` (test only) replaces the entry runner for the condition 10 case.
- New only: a sleeping stand-in runner with the test-only `--test-entry-timeout 2` gives runner_exit null, `runner
  timeout` and no runner.log, as evidence.py's TimeoutExpired path does at 7200 s.
