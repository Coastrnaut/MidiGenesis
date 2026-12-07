# Contract: runner checks (MG-915)

Envelope mg.evidence.cli/1; `--root` default "."; repository-relative paths only.

| command | options | result | exits |
|---|---|---|---|
| preflight | --entry Exx, --bin-root DIR \| --dev-bin DIR, --dry-run, --mock, --use-fallback | PreflightReport | 0 pass, 7 refused, 2 usage, 3 io |
| result check | --entry Exx, --result FILE, --clusters N[,N...] | ResultCheck | 0 ran, 2 usage, 3 io |
| result wording | FILE... (none: every result.md under the results folder) | WordingReport | 0 clean, 5 violation, 3 unreadable |
| deviations | RUN_DIR, --write | DeviationReport | 0, 2, 3 |
| deviation-summary | RUN_DIR..., --out FILE | {text} (or the file) | 0, 2, 3 |

`mg_evidence_poll run [--timeout S] -- <command...>` and `mg_evidence_poll self-test` print PollReport JSON; exit 0
when the report was made (including not_supported), 2 usage, 3 the command could not start.
