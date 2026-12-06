# Contract: deviation report

## Runner (every finished run)

`deviations.md` = the runner's existing lines (`# Deviations Exx`, list or `none`, optional `## Notes`), then:

```text
<!-- mg-deviation-report:begin -->
## Generated deviation report

Registry: internal. Entry Exx sha256 <hash> is frozen in scripts/experiments/frozen.json of this repository (driving commit <c or none>, run started <t>); no third-party registry was used.

- D1 (major) comparison_not_run: arm B declared n 40, achieved 0
(or: none)

Not declared: <checks>   (only when some are)
Not checked: D6 (no git history)   (only when so)
<!-- mg-deviation-report:end -->
```

The outcome, exit code, result.json and manifest.json are unchanged by the findings.

## `python -I scripts/experiments/run_experiment.py deviations <run_dir> [--root DIR] [--write]`

- stdout: the report JSON (data-model.md), sorted keys
- `--write`: replace the marked section in `<run_dir>/deviations.md` (append it if the markers are absent); keep all
  other bytes
- `--root`: repository root for entry, declaration and git (default: the script's repository)
- exit 0 (findings or not), 2 usage, 3 run folder unreadable (manifest.json missing or not JSON)

## `python -I scripts/experiments/run_experiment.py deviation-summary <run_dir>... [--out FILE] [--root DIR]`

Markdown: `# Round 6 deviation summary`, the registry statement (internal, repository, no third-party registry), a
table `| Entry | Outcome | Major | Minor | Classes |` (one row per folder, sorted by entry), exit codes as above.

## stats.py

`stats.CALLS`: a list of `{"function", "method"}` dicts, one per outermost call of a logged method. The runner
clears it before the analysis and copies it into attempts.jsonl.
