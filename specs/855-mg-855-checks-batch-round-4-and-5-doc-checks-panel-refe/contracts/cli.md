# CLI contract: mg_repo_check subcommands of MG-855

Every subcommand takes `--root DIR`, `--self-test` and `--plant DIR` (writes the planted roots, prints
`<sub>: N planted cases written`).

## panel-reference
`mg_repo_check panel-reference [--root DIR] [--write]`
- `DEFECT <class> ...` lines (classes input, duplicate_anchor, undocumented, extra, field, stale), then
  `panel reference: N entries, G groups, D defects`; exit 1 when D > 0, else 0.
- `--self-test`: `panel reference selftest: all 15 defects detected`.

## prompt-kit-ab / songwriter-guide-ab
`mg_repo_check prompt-kit-ab [--root DIR]`, `mg_repo_check songwriter-guide-ab [--root DIR]`
- `defect: ...` lines then `prompt kit A/B MG-625: B briefs, A arms, P providers, S seeds, M metrics, K pinned prompts,
  D defects` (songwriter: `... K pinned prompts, C capped runs, D defects`); exit 1 on defects.
- `--self-test`: `self-test: N/N mutations detected` (exit 0) or `self-test: mutation not detected: <name>` lines (exit 1).

## round4-journeys
`mg_repo_check round4-journeys [--root DIR] [--write] [--record R] [--doc D]`
- `DEFECT <class> ...` lines (exit 1) or `round4 scripted journeys: OK journeys=J runs=R`; unreadable record:
  `round4 scripted journeys: cannot read the record (<ExceptionClass>)`, exit 2; unknown option: usage text, exit 2.
- `--self-test`: `round4 scripted journeys selftest: all 5 defects detected`.

## round4-accessibility-gate
`mg_repo_check round4-accessibility-gate [--root DIR]`
- `ERROR ...` lines (exit 1) or `round4 accessibility gate: OK surfaces=N`; missing report:
  `ERROR docs/lab/engineering/rounds/round4/accessibility-gate.md: missing` (exit 1); unknown option: usage text, exit 2.
- `--self-test`: `round4 accessibility gate selftest: all 6 defects detected`.
