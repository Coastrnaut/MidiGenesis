# Contract: brief robustness harness (MG-716)

## Command line (python -I)

```
python -I scripts/experiments/validity.py robustness run --ws <midigenesis_ws> --out <report.json> --work <dir>
       [--briefs main-01,main-08] [--mock-briefs main-01] [--max-paraphrases N]
python -I scripts/experiments/validity.py robustness check-report <report.json>
python -I scripts/experiments/validity.py robustness self-test
```

- `run`: exit 0 when the run completed (findings are data, not failures); exit 1 on a harness failure (review restored
  a field, report check failed, the paraphrase set does not match its manifest). Prints
  `brief robustness: <n> pairs, <f> flips, <s> silent defaults, <p> parse failures, mock rows labelled <m>/<m>`.
- `check-report`: exit 0 and `brief robustness report: OK` when every row is labelled and valid; 1 otherwise, naming
  each bad row.
- `self-test`: exit 0 and `brief robustness self-test: OK` when the planted flips equal the expected ids exactly, the
  control has 0 tempo flips and the planted comparator break and an unlabelled mock row are both caught; 1 otherwise,
  naming missed and extra ids.

## CTest

- `governance.r6_brief_robustness_selftest`: `validity.py robustness self-test`; pass line `brief robustness
  self-test: OK`.
- `cli.r6_brief_robustness`: `tests/r6/metamorphic/plan_path/robustness_cli.cmake` puts the Qt bin folder on PATH, runs
  `robustness run` on main-01 and main-08 (offline) and main-01 (mock), then `check-report`; pass line
  `cli.r6_brief_robustness: OK`.

## Studio commands used (R6-061 table, JSON in and out)

`studio song create`, `studio consent record`, `studio budget set`; plus `midigenesis_ws import` to make the mock
arm's project directory.
