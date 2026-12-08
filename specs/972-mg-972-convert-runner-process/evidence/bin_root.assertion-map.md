old: tests/r6/runner/test_bin_root.py assertions: 9 new: tests/r6/runner/runner_harness.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND)

Subject: scripts/experiments/run_experiment.py and freeze.py (retained Python, run as subprocesses). Counting rule:
every `f.append`, `f += [...]` comprehension, early `return [...]` and `assert` of the old file is one assertion;
`f += check_songs(...)` lines are calls of the counted helper, not assertions. Planted cases and runner commands are
the old ones in the old order (spec clarifications).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 29 | `f.append(f"matching tree: exit {r.returncode} {res} {r.stderr[-400:]}")` | bin_root | BR-001 | exact |
| 35 | `f.append(f"manifest evidence commit / of record: {man.get('evidence_source_commit')}")` | bin_root | BR-002 | exact |
| 37 | `f.append("manifest lacks the CLI version JSON or the informational binary sha256")` | bin_root | BR-003 | exact |
| 39 | `f.append(f"manifest compiler/preset: {man.get('compiler')} {man.get('preset')}")` | bin_root | BR-004 | exact |
| 41 | `f.append("manifest driving tree not recorded clean")` | bin_root | BR-005 | exact |
| 46 | `f.append(f"recorded result overwritten or rerun accepted: exit {r2.returncode}")` | bin_root | BR-006 | exact |
| 51 | `f.append(f"{field} differing: exit {r.returncode} {res.get('reason')}")` | bin_root | BR-007 | exact |
| 56 | `f.append(f"dirty tree: exit {r.returncode} {res.get('reason')}")` | bin_root | BR-008 | exact |
| 60 | `f.append(f"fixture mismatch: exit {r.returncode} {res.get('reason')}")` | bin_root | BR-009 | exact |
