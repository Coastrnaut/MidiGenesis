# Quickstart: RP-169

```bash
python -I docs/lab/eng-support/tools/rp169_probe.py     # writes out/eng-support/rp169/probe.json (offline)
python -I docs/lab/eng-support/tools/rp169_report.py    # writes docs/lab/eng-support/cli-scriptability.md, exit 0 when the self-checks pass
```
Expected: probe exit codes identical on a re-run; report self-check prints `ok` with 42 experiments.
