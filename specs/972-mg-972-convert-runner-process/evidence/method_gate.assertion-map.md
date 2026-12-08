old: tests/r6/runner/test_method_gate.py assertions: 9 new: tests/r6/runner/runner_harness.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND)

Subject: scripts/experiments/run_experiment.py and freeze.py (retained Python, run as subprocesses). Counting rule:
every `f.append`, `f += [...]` comprehension, early `return [...]` and `assert` of the old file is one assertion;
`f += check_songs(...)` lines are calls of the counted helper, not assertions. Planted cases and runner commands are
the old ones in the old order (spec clarifications).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 24 | `f.append(f"absent method: exit {r.returncode} {res}")` | method_gate | MGT-001 | exact |
| 26 | `f.append("analysis ran despite the refusal")` | method_gate | MGT-002 | exact |
| 32 | `f.append(f"fallback run: exit {r.returncode} {res.get('outcome')} {man.get('fallback_used')}")` | method_gate | MGT-003 | exact |
| 34 | `f.append(f"fallback deviation not logged: {dev_md}")` | method_gate | MGT-004 | exact |
| 36 | `f.append(f"manifest method gate: {man.get('method_gate')} {man.get('methods_refused')}")` | method_gate | MGT-005 | exact |
| 43 | `f.append(f"unvalidated fallback accepted: exit {r.returncode} {r.stdout}")` | method_gate | MGT-006 | exact |
| 49 | `f.append(f"failed method: exit {r.returncode} {res}")` | method_gate | MGT-007 | exact |
| 54 | `f.append(f"missing validated list: exit {r.returncode} {res}")` | method_gate | MGT-008 | exact |
| 58 | `f.append(f"census did not skip the gate: exit {r.returncode} {man.get('method_gate')}")` | method_gate | MGT-009 | exact |
