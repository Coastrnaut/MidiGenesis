# Quickstart: RP-172

From the research worktree root:

```text
cmd //c "start /belownormal /wait /b python -I docs/lab/eng-support/tools/rp172_run.py --mode both --jobs 2"
cmd //c "start /belownormal /wait /b python -I docs/lab/eng-support/tools/rp172_hygiene_probe.py"
python -I docs/lab/eng-support/tools/rp172_report.py
```

Expected: out/eng-support/rp172/plain.json lists 21 checks with `plain` (and `trace` for the 20 Python checks);
`rp172_report.py` prints one row per check with opens, launches by kind, listings and top cumulative functions.
CI: `gh run list --workflow windows-ci --status failure`, then `gh run view <id> --log-failed > out/eng-support/rp172/ci/<id>.log`.
