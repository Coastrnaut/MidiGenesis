old: tests/scripts/test_workspace_envelope.py assertions: 8 new: tests/scripts/test_workspace_envelope.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND) (registration left in its block; guard unchanged, T2)

Counting rule (research R6): one site per failure branch (`return 1` after the check run, each `errors.append(`) and
one for the implicit json.loads failure (line 47 raised and exited 1; the new oracle reports ENV-008 and exits 1).
Subject: the dump of workspace_envelope_core_check (component files `<kind>-<sha256>.bin`, the envelope object).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 30 | returncode != 0 or "workspace_envelope_check: OK" not in stdout -> "FAIL (check executable failed)" | exe | ENV-001 | exact |
| 42 | "<file>: oracle hash <digest>" | hash | ENV-002 | exact |
| 45 | "expected exactly one envelope component" | count | ENV-003 | exact |
| 47 | json.loads(envelope) raises (exit 1, traceback) | json | ENV-008 | equivalent |
| 49 | "envelope schema field" | schema | ENV-004 | exact |
| 52 | "envelope field <field> does not name the dumped component" | field | ENV-005 | exact |
| 54 | "plan hash present with plan state none" | plan | ENV-006 | exact |
| 58 | "envelope bytes are not in sorted-key, whitespace-free form" | canonical | ENV-007 | exact |

Independence (T1): hashlib becomes the test-only sha256 of tests/harness/files.cpp (FIPS 180-4, its own self-test
vectors SHA-001..003); json.loads/json.dumps(sort_keys) become tests/harness/json_canon.cpp. Neither links mg_core.
Planted dumps that change the envelope text (json, schema, plan, canonical) also change its hash, so ENV-002 fires
beside the targeted id; the per-case logs under the work folder name both. The json row is equivalent: a reported
error line replaces the traceback, the verdict (exit 1, no OK line) is the same.
