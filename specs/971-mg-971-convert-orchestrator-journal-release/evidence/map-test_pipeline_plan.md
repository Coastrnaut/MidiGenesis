old: tests/r6/pipeline/orchestrator/test_pipeline_plan.py assertions: 11 new: tests/r6/pipeline/orchestrator/pipeline.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND) and if(TARGET mg_evidence) (recorded guard change; the old form fell back to evidence.py without the target)

Counting rule (MG-970 research R6): one site per `f.append` (or `raise SystemExit`) call in the old file, a loop body counted once. Subject: `mg_evidence run-all` (and `registry check|write`) run as a subprocess on planted roots built by tests/r6/hb (the old side ran evidence.py; MG-950 made `mg_evidence run-all` the migrated form).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 25 | repository `evidence.py check`: exit 0, outcome complete, entries == preregistered | repo | PLN-001 | equivalent |
| 29 | committed evidence_registry.json equals `evidence.generate(REPO)` dumped | repo | PLN-002 | equivalent |
| 32 | repository registry has no arm/arms and only offline entries | repo | PLN-003 | exact |
| 46 | planted variants (missing, duplicate, not preregistered, cost mismatch, paid arm, stale hash): outcome naming the entry | registry | PLN-004 | equivalent |
| 64 | stale-hash run: E81 ran, E82 entry_hash_mismatch, E83 blocked_by, no E-82 folder | registry | PLN-005 | exact |
| 76 | cycle and bad JSON registries exit 5 | registry | PLN-006 | exact |
| 79 | missing registry exits 3 | registry | PLN-007 | equivalent |
| 82 | bad option exits 2 | registry | PLN-008 | exact |
| 91 | dry-run plan byte-identical across invocations and registry orders | golden | PLN-009 | exact |
| 96 | dry-run plan equals plan-golden.json | golden | PLN-010 | exact |
| 98 | plan order E81, E82, E83 | golden | PLN-011 | exact |

Equivalent rows: PLN-001 and PLN-007 call `mg_evidence registry check` (the old side called `evidence.py check`, the same check before MG-908 migrated it). PLN-002 compares the committed registry with `mg_evidence registry write --registry <scratch file>` (the old side imported `evidence.generate` in process; the registry generator moved to mg_evidence in MG-908) after CRLF normalization, as the old byte comparison did. PLN-004 runs `mg_evidence registry check --registry <variant>` (old: `evidence.py check --registry`). The `--write-golden` maintenance switch of the old file is not carried over (it is not an assertion).
