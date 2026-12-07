# Condition 9 real-shaped pair (MG-907)

Two development dry runs of E35 (tool-safety fuzz census; reads no registered fixture), captured in slot 6 with
the slot's Release binaries, seed 7 (not on the fixture manifest's run_seeds), fixed clock:

```text
python -I scripts/experiments/run_experiment.py E35 --dry-run --dev-bin build/windows-msvc-ninja/Release --out <a|b> --seeds 7 --clock 2000-01-01T00:00:00+00:00
```

Commit of the driving tree: 9dd4c6bb8a49f20ddaf568e3653e797c414df502 (branch feat/mg-906-909-evidence-core). Outcome of both runs: not_estimable
(dry runs before the freeze carry no primary estimate). sha256 of every file (first 16 hex digits):

| file | a | b |
|---|---|---|
| attempts.jsonl | c0ee5b7958863766 | c0ee5b7958863766 |
| counterexamples.json | 5a90dea0f5244bb1 | 5a90dea0f5244bb1 |
| coverage.json | b9e53d6d086356c6 | b9e53d6d086356c6 |
| deviations.md | 1ffbfd6f87e596dc | 1ffbfd6f87e596dc |
| manifest.json | 3374b292066ad360 | 3374b292066ad360 |
| per-class.json | d8e3e093a8107edb | d8e3e093a8107edb |
| result.json | df4bfb7fb6bc034c | df4bfb7fb6bc034c |
| result.md | 45bb8d1b964dc536 | 45bb8d1b964dc536 |
