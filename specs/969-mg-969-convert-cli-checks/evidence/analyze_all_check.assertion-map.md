old: tests/scripts/analyze_all_check.py assertions: 14 new: tests/scripts/analyze_all_check.cpp
guard: old=if(Python3_EXECUTABLE) new=none (tests/cli/CMakeLists.txt; FIXTURES_REQUIRED cli_song kept)

Counting rule (research R6): one site per `check(` call (12), plus the two raising reads of the old check: the
registry `json.load` (line 38) and the `json.loads` of an analyze output (line 29). The `check` inside `analyze()`
(line 27) is one site called three times; the `for key in (...)` check (line 63) is one site over five keys. Subject:
the real `midigenesis analyze` (a process only) against the sha256-pinned registry export
docs/metrics/metric-registry.json (fixture-pins.txt); no registry code is called.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 27 | "exit %d for %s: %s" (non-zero analyze exit) | run | AA-001 | exact |
| 29 | `json.loads(out)` of an analyze output (raised on non-JSON) | run | AA-014 | equivalent |
| 38 | `json.load` of the registry export (raised when unreadable) | registry | AA-013 | equivalent |
| 41 | "registry export lists %d ids but count is %d" | registry | AA-002 | exact |
| 44 | "default analyze reports %d metrics, expected the %d baseline metrics" | default | AA-003 | exact |
| 46 | "default analyze output gained metricCount (must stay unchanged)" | default | AA-004 | exact |
| 50 | "analyze --all reports %d metrics, the catalogue has %d" | all | AA-005 | exact |
| 51 | "metricCount %r != catalogue size %d" | all | AA-006 | exact |
| 52 | "analyze --all ids differ from the registry ids: missing %s extra %s" | all | AA-007 | exact |
| 56 | "metric %s has keys %s, expected the default entry shape" (first offender, then break) | all | AA-008 | exact |
| 60 | "baseline metric %s differs between default and --all" (first offender, then break) | all | AA-009 | equivalent |
| 63 | "analyze --all lost the %s block" (melodySource, songMetrics, composite, hardGatePassed, note) | all | AA-010 | exact |
| 66 | "metric order differs between two --all runs" | repeat | AA-011 | equivalent |
| 67 | "analyze --all output is not identical across runs and flag positions" | repeat | AA-012 | exact |

Equivalent rows:
- AA-014 / AA-013: the old check raised (traceback, exit 1, no OK line) on a non-JSON analyze output or an unreadable
  registry; the new program prints a FAIL line (the registry case also stops, as nothing can be compared) and exits 1.
- AA-009: the old check compared parsed Python values (`1.0 == 1`); the new program compares the test-only reader's
  values, which keep the number spelling. Both outputs come from the same program run in the same process, so the
  spellings of one value agree; a spelling-only difference would now fail (stricter, never weaker).
- AA-011: the old check compared the key order of Python's ordered dictionaries; the test-only reader keeps members
  sorted, so the new program reads the member order of `metrics` from the raw output text (a small scanner in the
  file). Same order, same verdict.
Pass line unchanged: `analyze_all_check: OK metrics=<n>` with n the number of `--all` metrics (124 at the base).
