old: tests/r6/runner/test_raw_p_only.py assertions: 7 new: tests/r6/runner/runner_harness.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND)

Subject: scripts/experiments/run_experiment.py and freeze.py (retained Python, run as subprocesses). Counting rule:
every `f.append`, `f += [...]` comprehension, early `return [...]` and `assert` of the old file is one assertion;
`f += check_songs(...)` lines are calls of the counted helper, not assertions. Planted cases and runner commands are
the old ones in the old order (spec clarifications).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 33 | `f.append(f"E94: exit {r.returncode} {res.get('outcome')}")` | raw_p_only | RP-001 | exact |
| 35 | `f.append(f"E94 raw p / raw predicate: {p.get('p_raw')} {p.get('support_predicate_raw')}")` | raw_p_only | RP-002 | exact |
| 38 | `f.append(f"adjusted keys in the result: {bad}")` | raw_p_only | RP-003 | exact |
| 42 | `f.append(f"E95 Holm p accepted: exit {r.returncode} {res}")` | raw_p_only | RP-004 | exact |
| 44 | `f.append("E95 rejected result still carries an adjusted key")` | raw_p_only | RP-005 | exact |
| 52 | `f.append(f"freeze.py calls Holm or uses the statistics package beyond the power gate: {sorted(used)}")` | raw_p_only | RP-006 | exact |
| 54 | `f.append(f"{src.name} calls Holm or imports the statistics package")` | raw_p_only | RP-007 | exact |
