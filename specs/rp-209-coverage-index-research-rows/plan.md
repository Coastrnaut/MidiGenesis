# Implementation Plan: Coverage index research rows (RP-209, CR-11)

**Branch**: research/paper (no feature branch) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

Research text for the lead's next coverage-index revision, in `docs/lab/research-review-audit/rp-209/`:
`research-rows-delta.tsv` (2 refreshed rows, 51 new RP rows from b104's RP rule on the current ledger, 50 RT rows for
the red-team lines) and `record.md` (base pin, counts per family before/after, the 281 + 50 mapping, the check arguments
the lead would set, 19 residual dispositions, open items). Lead asks in `handoff.md`. Research writes nothing to the
index or the check.

## Technical Context

**Language/Version**: none for the deliverable (TSV + Markdown). The RP rows are produced by importing b104's
`build_rp` (`python -I`, read-only use of the committed module; its `main` is not run, so b104's TSV is not rewritten)
**Primary Dependencies**: lead index `docs/lab/engineering/backlog/coverage-index.tsv` at origin/chore/cr19-living-backlog
6fda6c88a (= b104, sha256 c1a75fea...); check at 4a617437b; `docs/lab/paper/ledger.json` (28f76ee28, 232 features);
b103 part 1 §3 (red-team lines); b101 (09cc69fc5); steer.md 844e3741f §7
**Storage**: files in the repository (research folder)
**Testing**: quickstart awk/python counts (fields, unique ids, family counts)
**Constraints**: no commit; no edit to coverage-index.tsv, tests/**, tools/** or b104 files; outcome blind; no build,
token or ctest
**Scale/Scope**: 103 delta rows; 19 dispositions

## Constitution Check

| Principle | Check |
|---|---|
| I, II | No build or binary; read-only python of committed research code. Pass |
| V | Counts reproducible by quickstart commands. Pass |
| VI | Count gap stated as open, not PASS. Pass |
| Workflow | Lead owns the index and check; research supplies text. Pass |

Re-check after design: pass.

## Project Structure

```text
specs/rp-209-coverage-index-research-rows/   spec, plan, research, data-model, quickstart, tasks, handoff, status, checklists/
docs/lab/research-review-audit/rp-209/research-rows-delta.tsv
docs/lab/research-review-audit/rp-209/record.md
```

**Structure Decision**: per-feature folder, as RP-200..202.

## Complexity Tracking

None.
