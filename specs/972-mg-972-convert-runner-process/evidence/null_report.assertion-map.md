old: tests/r6/runner/test_null_report.py assertions: 15 new: tests/r6/runner/runner_harness.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND)

Subject: scripts/experiments/run_experiment.py and freeze.py (retained Python, run as subprocesses). Counting rule:
every `f.append`, `f += [...]` comprehension, early `return [...]` and `assert` of the old file is one assertion;
`f += check_songs(...)` lines are calls of the counted helper, not assertions. Planted cases and runner commands are
the old ones in the old order (spec clarifications).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 24 | `f.append(f"E90: exit {r.returncode} outcome {res.get('outcome')}")` | null_report | NR-001 | exact |
| 27 | `f.append(f"E90 primary.{k} missing")` | null_report | NR-002 | exact |
| 29 | `f.append(f"E90 raw p {p.get('p_raw')}")` | null_report | NR-003 | exact |
| 31 | `f.append("E90 result.md does not state the MDE")` | null_report | NR-004 | exact |
| 33 | `f.append("E90 paper consequence not quoted from the entry")` | null_report | NR-005 | exact |
| 39 | `f.append(f"E91: exit {r.returncode} outcome {res.get('outcome')}")` | null_report | NR-006 | exact |
| 41 | `f.append(f"E91 reason/coverage: {res.get('reason')} {res.get('coverage')}")` | null_report | NR-007 | exact |
| 43 | `f.append("E91 result.md uses the null wording")` | null_report | NR-008 | exact |
| 45 | `f.append("E91 quotes a paper consequence")` | null_report | NR-009 | exact |
| 48 | `f.append(f"E91 exclusion not logged: {ex} {res.get('exclusions')}")` | null_report | NR-010 | exact |
| 50 | `f.append("E91 manifest exclusion count")` | null_report | NR-011 | exact |
| 52 | `f.append("E91 coverage table not rendered")` | null_report | NR-012 | exact |
| 58 | `f.append(f"E97 missing MDE accepted: exit {r.returncode} {res}")` | null_report | NR-013 | exact |
| 60 | `f.append("E97 refusal does not name the MDE")` | null_report | NR-014 | exact |
| 62 | `f.append("E97 result.md uses the null wording for a not_run")` | null_report | NR-015 | exact |
