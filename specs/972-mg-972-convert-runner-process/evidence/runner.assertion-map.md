old: tests/r6/runner/test_runner.py assertions: 24 new: tests/r6/runner/runner_harness.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND)

Subject: scripts/experiments/run_experiment.py and freeze.py (retained Python, run as subprocesses). Counting rule:
every `f.append`, `f += [...]` comprehension, early `return [...]` and `assert` of the old file is one assertion;
`f += check_songs(...)` lines are calls of the counted helper, not assertions. Planted cases and runner commands are
the old ones in the old order (spec clarifications).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 73 | `f.append(f"{mod}: a grandchild's error mode is {mode} (want 0x8003 {'clear' if mod == 'json' else 'set'})"` | runner | RN-001 | equivalent |
| 89 | `f.append(f"E93 dry run: exit {r.returncode} {r.stdout} {r.stderr}")` | runner | RN-002 | exact |
| 92 | `f += [f"manifest field missing: {k}" for k in FIELDS if k not in man]` | runner | RN-003 | exact |
| 96 | `f.append(f"manifest field empty: {k}")` | runner | RN-004 | exact |
| 98 | `f.append("dry run not marked dry / not of record")` | runner | RN-005 | exact |
| 100 | `f.append(f"seeds not the fixture manifest run seeds: {man.get('seeds')}")` | runner | RN-006 | exact |
| 102 | `f.append(f"compiler flags: {man.get('compiler_flags')}")` | runner | RN-007 | exact |
| 105 | `f.append("binary sha256 (informational) not recorded")` | runner | RN-008 | exact |
| 107 | `f.append("binary sha256 not marked informational")` | runner | RN-009 | exact |
| 111 | `f.append(f"attempt log calls: {calls}")` | runner | RN-010 | exact |
| 113 | `f.append("a call did not go through the studio CLI")` | runner | RN-011 | exact |
| 115 | `f.append("attempt log has no check lines")` | runner | RN-012 | exact |
| 117 | `f.append("deviations.md does not state none")` | runner | RN-013 | exact |
| 120 | `f.append(f"result: {res}")` | runner | RN-014 | exact |
| 125 | `f.append(f"evidence copy sha256 mismatch: {name}")` | runner | RN-015 | exact |
| 127 | `f.append(f"runner-run.json: {rr}")` | runner | RN-016 | exact |
| 134 | `f.append(f"home-directory path in {p.name}")` | runner | RN-017 | exact |
| 39 | `return [f"{run}: song not kept as a standard MIDI file: {mid}"]` | runner | RN-018 | exact |
| 41 | `f.append(f"{run}: plan source not kept beside the song")` | runner | RN-019 | exact |
| 47 | `f.append(f"{run}: index.csv does not list the song with its sha256: {rows}")` | runner | RN-020 | exact |
| 49 | `f.append(f"{run}: index.csv command column: {rows}")` | runner | RN-021 | exact |
| 53 | `f.append(f"{run}: manifest songs block: {rec}")` | runner | RN-022 | exact |
| 140 | `f.append("the second run removed the first run's song")` | runner | RN-023 | exact |
| 147 | `f.append(f"missing fixture manifest not recorded as null: {man['fixture_set_sha256']} {fx}")` | runner | RN-024 | exact |

Equivalent rows:
- old line 73: the child is started from C++ with this process's error mode cleared (SetErrorMode(0)) instead of CREATE_DEFAULT_ERROR_MODE.
