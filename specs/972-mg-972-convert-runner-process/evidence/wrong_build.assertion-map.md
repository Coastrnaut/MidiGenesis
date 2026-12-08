old: tests/r6/runner/test_wrong_build.py assertions: 2 new: tests/r6/runner/runner_harness.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND)

Subject: scripts/experiments/run_experiment.py and freeze.py (retained Python, run as subprocesses). Counting rule:
every `f.append`, `f += [...]` comprehension, early `return [...]` and `assert` of the old file is one assertion;
`f += check_songs(...)` lines are calls of the counted helper, not assertions. Planted cases and runner commands are
the old ones in the old order (spec clarifications).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 20 | `f.append(f"{label}: exit {r.returncode} {res.get('reason')} {r.stderr[-300:]}")` | wrong_build | WB-001 | exact |
| 23 | `f.append(f"{label}: the analysis ran on a wrong build")` | wrong_build | WB-002 | exact |
