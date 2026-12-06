# Quickstart: MG-875

From the repository root (Python 3, no build needed):

```text
python -I scripts/experiments/theory_reference/test_theory_reference.py selftest   # -> theory reference selftest: OK
python -I scripts/experiments/theory_reference/test_theory_reference.py dev        # -> theory reference: OK
python -I scripts/experiments/theory_reference/test_theory_reference.py frozen     # -> theory reference frozen: OK
python -I scripts/experiments/theory_reference/theory_reference.py check tests/r6/theory/fixtures-v2/dev/vc.crossed_whole.notes.json --definitions 2
```

Expected: the three OK lines; `dev` prints per-version rule counts with 0 mismatches and "passages v1 415, v2 158";
the `check` call prints one vl.voice_crossing finding at tick 1920 with `persistence_ticks` 1920.
After any change to the two files: `... test_theory_reference.py hashes`, paste into the protocol's Frozen hashes block.
