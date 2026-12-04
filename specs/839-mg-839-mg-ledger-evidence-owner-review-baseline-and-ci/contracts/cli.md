# Contract: mg_ledger report, baseline and CI evidence commands

All accept the global `mg_ledger [--root DIR]` (repository root). Exit 2 = usage error (stderr). Exit 1 where the
Python tool raises: nothing on stdout, reason on stderr. No exit codes beyond 0, 1 and 2 (the codes the Python tools use) are introduced.

| Command | Output | Exit |
|---|---|---|
| `evidence` | writes docs/lab/engineering/reports/feature-evidence.md (or `--out FILE`); prints `wrote <path> (<n> lines)` | 0 |
| `evidence --stdout` | page on stdout | 0 |
| `evidence --check` | stderr `<path> is out of date; run python scripts/feature_evidence.py` when stale | 0 / 1 |
| `owner-review` | page + newline on stdout | 0 |
| `owner-review --write [--out FILE]` | `wrote <posix path>` | 0 |
| `owner-review --check [--out FILE]` | `owner review up to date` / `STALE <path> differs from the ledger; run owner-review --write` | 0 / 1 |
| `baseline check [--root R] [--no-git]` | defect lines (`DIGEST ...`, `HISTORY ...`, `EVIDENCE-MISSING p`, `EVIDENCE-HASH p`), summary line | 0 / 1 / 2 |
| `baseline report [--root R] [--check-stale]` | `wrote ...` / `reconciliation report current` / `STALE reconciliation report: ...` | 0 / 1 |
| `baseline freeze [--snapshot REV] [--force] [--root R]` | `froze 136 records from <sha>` / `refusing to overwrite ...` / `snapshot ... is not readable from Git` | 0 / 2 |
| `baseline evidence-paths [--root R]` | one cited evidence path per line (MG-001..MG-136; test helper) | 0 / 2 |
| `ci-evidence record --run ID --commit SHA --from-json FILE [--out DIR]` | `recorded <path> (<n> steps, conclusion <c>)` / `REFUSED in_progress|not_success|commit_mismatch (...)` / `ERROR ...` | 0 / 1 / 2 |

Environment: `MG_LEDGER_PATH` selects the ledger for `evidence` and `owner-review`. No network; `gh` is never run.
