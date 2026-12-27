# Outside converge: MG-3927 (the bundle schema's lineage query shape names its real fields)

Date: 2026-12-24. Commit: fc642405e1. Batch: batch-04 (outside converge, decision 446 A3, 5b).
Outcome: gaps (8 items, one cause: the feature's only test is labelled `full`, so the gate's product run left it out).

Entry point: the `mg_evidence` tool (engineering evidence CLI; no studio, CLI or MCP path writes or reads this schema).
Chain for the lineage query result: `mg_evidence lineage query` registered at tools/evidence/bundle_commands.cpp:92,
handler tools/evidence/bundle_commands.cpp:96 -> `lineageQuery` tools/evidence/lineage.cpp:609 -> the four fields at
tools/evidence/lineage.cpp:630-633. The schema itself is tools/evidence/record-schemas.json:4 (`$defs.lineage_query`);
no product code reads it at run time (readers: the test below and ai.untrusted_text_boundary, tests/ai/boundary/boundary.cmake:11).

Test: `evidence.bundle_schema_shapes` (labels evidence,full,tier_gate), tests/r6/experiments.cmake:56, source
tests/evidence/bundle_schema_shapes/bundle_schema_shapes.cpp. Not in gate 2's results (the `full` label is outside test-product).

| Item | Caller from entry point | Gate test | User-facing text | Gap |
|---|---|---|---|---|
| FR-001 required id/complete/missing/chain | record-schemas.json:4; written by lineage.cpp:630-633 via bundle_commands.cpp:92-96 | evidence.bundle_schema_shapes BSS-011 (evidence,full,tier_gate): not in gate | schema `description` of lineage_query; not checked | test not in gate |
| FR-002 no other fields | record-schemas.json:4 `additionalProperties: false` | evidence.bundle_schema_shapes BSS-020: not in gate | none | test not in gate |
| FR-003 other five shapes unchanged | record-schemas.json:4 write/verify/compare/lineage_write/lineage_check | evidence.bundle_schema_shapes BSS-011, BSS-021: not in gate | none | test not in gate |
| FR-004 no command output changes | lineage.cpp:609-634 writes the same four fields | evidence.r7_bundle (evidence,full,tier_gate): not in gate; governance.r6_bundle_canonical/verify/volatile_split (registered_run): not in gate | none | test not in gate |
| FR-005 the six-command check | ctest -> tests/r6/experiments.cmake:56 -> bundle_schema_shapes.cpp:110-137 (BSS-000..030) | evidence.bundle_schema_shapes: not in gate | failure messages of BSS-0xx; the test is the text | test not in gate |
| SC-001 6/6 match one shape | as FR-001 | BSS-010/011: not in gate | none | test not in gate |
| SC-002 0/2 invalid match | as FR-002 | BSS-020/021: not in gate | none | test not in gate |
| SC-003 no recorded output changes | as FR-004 | evidence.r7_bundle: not in gate | none | test not in gate |

Code matches the spec: the lineage_query shape has exactly the four required, typed properties and
`additionalProperties: false`, and the command writes exactly those four fields.

Gaps
1. The only proof (`evidence.bundle_schema_shapes`) and the output-unchanged tests are outside the gate (labels `full` /
   `registered_run`), so no FR or SC has a passed gate test at fc642405e1. Convergence task T007 appended.
