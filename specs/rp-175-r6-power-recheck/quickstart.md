# Quickstart: Round 6 power recheck (RP-175)

```powershell
python -I docs/lab/round6/tools/power_recheck.py > $env:TEMP\pr1.json
python -I docs/lab/round6/tools/power_recheck.py > $env:TEMP\pr2.json
fc.exe $env:TEMP\pr1.json $env:TEMP\pr2.json   # expect: no differences
```

Expected: exit 0, `coverage.missing` and `coverage.extra` empty, 21 entries, an `e63` block and a `holm` block.
Then read docs/lab/round6/power-recheck.md; every flagged row has a fix.
