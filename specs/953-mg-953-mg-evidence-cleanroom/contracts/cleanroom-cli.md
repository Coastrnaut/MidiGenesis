# Contract: `mg_evidence cleanroom` (MG-953)

```text
mg_evidence cleanroom --reference BUNDLE --candidate BUNDLE [--report-dir DIR] [--root DIR] [--json]
mg_evidence cleanroom --reference BUNDLE --commit REV [--dev-bin DIR] [--report-dir DIR] [--root DIR] [--json]
```

| case | stdout | exit |
|---|---|---|
| compare or clean room finished (any outcome, including cleanroom_failed and invalid_bundle) | the report (cleanroom_report.v1), evidence.py's bytes | 0 |
| no `--reference`; both or neither of `--candidate` and `--commit`; `--dev-bin` without `--commit`; unknown option | `error: cleanroom needs --reference and exactly one of --candidate and --commit (--dev-bin only with --commit)` (unknown option: cli usage text) | 2 |
| a compare-mode bundle missing; the reference missing in commit mode | `error: bundle <name> missing` / `error: reference bundle <name> missing` | 3 |
| the report cannot be written; an internal error after the worktree was removed | `error: ...` | 3 |
| a bundle without a valid bundle-manifest.json; a missing required key (condition 10) | `error: ...` naming the key or file | 5 |
| a path option under the holdout, its backup or a registered fixture set; a secret-like argument | `error:` with the MG-907 / MG-908 code | 5 |

- Report files: `<report-dir>/cleanroom-report.json` (pretty, sorted keys, `ensure_ascii=False`, final newline) and
  `cleanroom-report.md` (evidence.py `cleanroom_md`). Default report folder: `<root>/out/cleanroom/compare-report`
  (compare) or `<root>/out/cleanroom/<run id>-report` (commit mode).
- With `--json` the document is wrapped in the mg.evidence.cli/1 envelope (docs/cli/schema/evidence-cleanroom.schema.json).
- Inside the clean room: `mg_evidence run-all --root <run>/src --out <run>/run (--dev-bin DIR | --bin-root <run>/bin)`,
  timeout 7200 s; worktree add and remove 600 s.
- Keys read from other programs (condition 10): plan.md census. Raises to records (condition 5): plan.md map.
- `evidence.r7_cleanroom` prints `r7_cleanroom: OK` only when every comparison is identical (or a declared field) and
  the planted failing verdict failed as expected; FAIL lines otherwise, matched by FAIL_REGULAR_EXPRESSION `FAIL `.
