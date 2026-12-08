old: tests/r6/runner/test_claim_table_rules.py assertions: 5 new: tests/r6/runner/runner_harness.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND)

Subject: scripts/experiments/run_experiment.py and freeze.py (retained Python, run as subprocesses). Counting rule:
every `f.append`, `f += [...]` comprehension, early `return [...]` and `assert` of the old file is one assertion;
`f += check_songs(...)` lines are calls of the counted helper, not assertions. Planted cases and runner commands are
the old ones in the old order (spec clarifications).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 32 | `f += [f"rules file lacks: {s!r}" for s in REQUIRED if " ".join(s.split()) not in text]` | claim_table | CT-001 | exact |
| 35 | `f.append("rules sha256 differs from the frozen record")` | claim_table | CT-002 | equivalent |
| 43 | `f.append(f"missing rules: exit {r.returncode} {res.get('reason')}")` | claim_table | CT-003 | exact |
| 51 | `f.append(f"changed rules: exit {r.returncode} {res.get('reason')}")` | claim_table | CT-004 | exact |
| 56 | `f.append(f"dry run without rules: exit {r.returncode} {man.get('claim_table_rules_frozen')}")` | claim_table | CT-005 | exact |

Equivalent rows:
- old line 35: frozen.json read directly and the LF-normalized rules file hashed with the test-only sha256 instead of freeze.read_frozen / rules_sha256.
