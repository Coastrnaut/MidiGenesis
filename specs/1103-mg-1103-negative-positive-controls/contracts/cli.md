# CLI contract: kit controls (MG-1103)

Envelope `mg.evidence.cli/1`; exits 0, 2 usage, 3 io, 5 findings, 7 refused.

| Command | Result | Notes |
|---|---|---|
| `kit controls generate --briefs DIR --seed N --out DIR [--expect DIR] [--expect-commit REV]` | control folder + `controls.json` | `not_run` rows for missing prerequisites; never writes expectations |
| `kit controls compare --controls DIR --expect DIR --product DIR --oracle DIR --out FILE` | `mg.kit.control_compare/1` | exit 5 on any non-match; 7 `expectation_changed` |

`kit controls` is one mg_evidence command with the positional `generate` or `compare` (command names are at most two
words). `--expect-commit REV` is recorded as each row's `expectation_commit` (null when absent); the command starts no
process. Refusals: exit 7 `evidence.kit.n2_identical_locks`, `derangement_failed`, `expectation_changed`,
`source_failed`; exit 5 `evidence.kit.exists` (non-empty `--out`), `control_brief`, `expect_invalid`, `p2_invalid`,
`controls_mismatch`.
