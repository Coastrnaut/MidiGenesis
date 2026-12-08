old: tests/r6/runner/test_refuses_changed_hash.py assertions: 12 new: tests/r6/runner/runner_harness.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND)

Subject: scripts/experiments/run_experiment.py and freeze.py (retained Python, run as subprocesses). Counting rule:
every `f.append`, `f += [...]` comprehension, early `return [...]` and `assert` of the old file is one assertion;
`f += check_songs(...)` lines are calls of the counted helper, not assertions. Planted cases and runner commands are
the old ones in the old order (spec clarifications).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 18 | `f += [f"repository frozen file: {p}" for p in probs]` | changed_hash | RH-001 | equivalent |
| 22 | `f.append(f"baseline E94 dry run: exit {ok.returncode} {ok.stdout} {ok.stderr}")` | changed_hash | RH-002 | exact |
| 26 | `assert planted != text` | changed_hash | RH-003 | equivalent |
| 31 | `f.append(f"changed entry not refused: exit {r.returncode} {r.stdout}")` | changed_hash | RH-004 | exact |
| 33 | `f.append(f"changed entry result: {res}")` | changed_hash | RH-005 | exact |
| 35 | `f.append("freeze_mismatch reason does not name the registered and computed hashes")` | changed_hash | RH-006 | exact |
| 38 | `f.append(f"analysis or later checks ran after a freeze mismatch: {man['checks']}")` | changed_hash | RH-007 | exact |
| 45 | `f.append(f"entry + Index edit not refused by the frozen file: exit {r.returncode} {r.stdout}")` | changed_hash | RH-008 | equivalent |
| 48 | `f.append(f"freeze.py --write changed a recorded hash (exit {code}): {msgs}")` | changed_hash | RH-009 | equivalent |
| 52 | `f.append(f"unknown entry: exit {r.returncode}, folder written {pl.dry_dir('E99').exists()}")` | changed_hash | RH-010 | exact |
| 55 | `f.append(f"malformed entry id: exit {r.returncode}")` | changed_hash | RH-011 | exact |
| 60 | `f.append(f"E96 without analysis: exit {r.returncode} {res}")` | changed_hash | RH-012 | exact |

Equivalent rows:
- old line 18: `freeze.py --check --root REPO` as a subprocess (exit 0 and `frozen: OK`) instead of the in-process freeze.check list.
- old line 26: `assert` (traceback) becomes a failed check that ends the case.
- old line 48: `freeze.py --write --root` as a subprocess, exit 7 expected, instead of the in-process freeze.write code.
- old line 45: the Index hashes are recomputed with the test-only entry-text rule and sha256 instead of freeze.entry_texts / sha256_text.
