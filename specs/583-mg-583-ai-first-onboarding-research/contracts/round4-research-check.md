# Contract: scripts/round4_research_check.py

```text
python -I scripts/round4_research_check.py --feature MG-583 [--root DIR] [--register PATH]
```

- Exit 0: valid; last line `round4 research MG-583: <d> decisions, <n> new sources cited, <s> sources cited, 7/7 topics, 5/5 owner decisions, 0 defects`.
- Exit 1: one `ERROR <rule>: <detail>` line per violation, then the summary line with the defect count.
- Exit 2: unreadable input (note or register missing or not JSON).
- Rules: `structure`, `decision`, `source`, `range`, `topic`, `owner-decision`, `limits`, `fabrication`, `hygiene`.
- Offline, standard library only; never writes.

```text
python -I tests/scripts/test_round4_research_check.py
```

- Applies mutations to a temporary copy of the note and register; last line
  `round4 research negative: <k>/<k> mutations rejected, 0 failures`.
