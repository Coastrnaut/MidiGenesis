# Outside converge: MG-3438

- Date: 2026-12-24
- Commit: 8d6b3e0d23
- Batch: groups-1378-g1 (decision 446, dialogue A, A3; group-brief 5b)
- Reader: outside converge sub-reader (built none of this feature)
- Outcome: **converged**

Scope: the spec states "no end-user behaviour changes" (spec.md US1, Audience); every FR and SC is an obligation on a
core test, and FR-004/SC-003 forbid changing the checker or the schema. The checker the test calls is the product's:
`ai::checkProviderSchema` (src/ai/provider/structured.cpp:303), reached in the product from the MCP role tools
(src/mcp/tools/role_tools.cpp:128,156), the provider tool loop (src/ai/provider/toolloop.cpp:61,69) and
structured.cpp:351. The shipped MGL schema itself is not sent to any provider by product code (no src/ reader of
docs/mgl/mgl-1.schema.json), which matches the spec: the result is a known fact for engineers and research, and AC-2's fix
is left to an owner or research decision (FR-004).

| Item | (a) caller | (b) registered gate test (labels, result in join-r1-product.log) | (c) promise text, checked? | Verdict |
|---|---|---|---|---|
| FR-001 test asserts result on mgl-1.schema.json | tests/core_standalone/mgl_schema_provider_check.cpp:50-76 calls the product checker (structured.cpp:303) | core.mgl_schema_provider (tier_gate, Passed); tests/mgl_schema_provider.cmake, included tests/CMakeLists.txt:258 | none (no user text) | met |
| FR-002 pinned tally per category | mgl_schema_provider_check.cpp:64-79 (140 problems, 98 optional, other 0) | core.mgl_schema_provider (Passed) | n/a | met |
| FR-003 planted keyword refused | mgl_schema_provider_check.cpp:87-98 (minimum, oneOf) | core.mgl_schema_provider (Passed) | n/a | met |
| FR-004 no checker or schema change | no product change by design | n/a | n/a | met |
| SC-001 full tally counted | :76,:79 (`other` 0) | core.mgl_schema_provider (Passed) | n/a | met |
| SC-002 2 planted keywords refused | :89,:98 | core.mgl_schema_provider (Passed) | n/a | met |
| SC-003 0 goldens changed | no schema/golden edit in scope | n/a | n/a | met |
| US1/AC3 missing or non-JSON file fails clearly | :53 "cannot read", :60 "is not JSON" | core.mgl_schema_provider (Passed, happy path only) | message not tested (low) | met |

Gaps: 0. Note for the lead (not a gap of this id): the shipped MGL schema is refused by the provider checker
(140 problems), so constrained decoding with it is not possible until the owner/research decision named in FR-004.
