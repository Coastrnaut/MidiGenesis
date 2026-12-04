# Data model: MG-838

## Entities

- **Ledger copy** (`py/ledger.json`, `cpp/ledger.json` per case): the real ledger with at most one planted change,
  in platform newline form for write cases.
- **Gate manifest**: `run_id`, `source_revision`, `kind` (default `native-windows`), `steps[]` (`name`, `command`,
  `exit_code`, `log`, `log_sha256`); read with an optional UTF-8 BOM. The recorded manifest used is MG-836's
  `evidence[0]` (a real gate run, committed).
- **Check** (written by record): keys in order `name, command, exit_code, log, log_sha256, kind, run_id, tests`.
- **Wording note**: `note, source_revision, blobs{spec.md, plan.md}, utc`.
- **Round block** (written by extend): `baseline_revision, baseline_count, new_count, baseline_records_sha256, plan,
  historical_plan, append_manifest, owner_plan, scope_note`.
- **Lint finding**: `(code, id, path, detail)` printed as `CODE ID PATH (DETAIL)`.
- **Case**: a `.cmake` file setting `doc` edits, `CASE_ARGS`, `EXPECT`, `EXPECT_EXIT`, `EXPECT_EMPTY_STDOUT`,
  `COMPARE_FILES`, `WRITES`.

## Cases

Pass features used: MG-836 (index 835, pass, holds the recorded manifest), MG-327 (index 326, stale-evidence setups of
MG-837). Pending features are planted (state `pending`, no checks, no revision, no start) on MG-869 (index 868) and
MG-867 (index 866), so no case depends on the ledger's live progress.

| Folder / case | Command | Scenario | Expect |
|---|---|---|---|
| record/01-record-pending | record MG-869 <MG-836 manifest> | US1-1 | exit 0, `recorded` |
| record/02-record-again-tests | record MG-836 <manifest> --tests ^gov | US1-2 | exit 0 |
| record/03-record-replace | record MG-836 <manifest> --replace | US1-2 | exit 0 |
| record/04-record-started | record MG-838 <manifest> (start time from started.json) | US1-3 | exit 0 |
| record/05-record-bom | record MG-869 <BOM copy in CASE_DIR> | US1-4 | exit 0 |
| record/06..09 | unknown id, missing manifest, no `steps`, manifest outside the root | US1-5 | exit 1, empty stdout |
| record/10..12-extend-check-4/5/6 | extend --round N --check-manifest | US1-6 | exit 0, `manifest up to date` |
| record/13-extend-write-manifest | extend --round 6 --write-manifest --manifest @SIDE@/m.json | US1-6 | exit 0, file equal |
| record/14..16 | extend --round 6 (declared), --round 4 --dry-run, --round 7 | US1-6 | exit 1, 1, 2 |
| record/17-extend-append | extend --round 6 on the cut copy | US1-7 | exit 0, `extended round 6` |
| record/18-extend-dry-run | same with --dry-run | US1-7 | exit 0, `dry run` |
| record/19-extend-bad-manifest | cut copy, --manifest with one record renamed | US1-8 | exit 1, `differs from manifest` |
| record/20-extend-bad-baseline | cut copy, --baseline-rev nosuchrev | US1-8 | exit 1, `not found` |
| set/01-in-progress | set MG-869 in_progress | US2-1 | exit 0 |
| set/02-blocked-options | set MG-869 blocked --blocker --next --divergence --note | US2-1 | exit 0 |
| set/03-fake-pass | set MG-869 pass | US2-2 | exit 1, `pass without checks` |
| set/04-unticked-checklist | MG-836 with absolute spec_path to a copy with `- [ ]`; set pass | US2-3 | exit 1, `unchecked item` |
| set/05-no-reopen | set MG-836 pending | US2-4 | exit 1, `never reopened` |
| set/06-reopen-owner | set MG-836 pending --reopen-owner R | US2-4 | exit 0 |
| set/07-pass-note | set MG-836 pass --note N | US2-1 | exit 0 |
| set/08..09 | invalid state, unknown id | US2-5 | exit 1, empty stdout |
| set/10-wording-ok | wording MG-836 --note N | US2-6 | exit 0 |
| set/11..15 | wording: no revision, absolute spec_path, empty note, spec missing at revision, id set changed | US2-7 | exit 1 |
| lint/01-real-before | lint --before <copy of real> | US3-1 | exit 0 |
| lint/02-real-base | lint (default --base HEAD) | US3-1 | exit 0 |
| lint/03-transitions-no-frozen | planted reopen, attempts, no start; --before real; --no-frozen | US3-2 | exit 1 |
| lint/04-transitions-frozen | same with the frozen part | US3-2 | exit 1 |
| lint/05-transitions-from-137 | same with --from 137 --no-frozen | US3-2 | exit 1 |
| lint/06-frozen-drift | pass R6 features: revision = root commit, null revision, unknown revision | US3-3 | exit 1 |
| lint/07..08 | --before missing, --before not a ledger | US3-4 | exit 2 |
