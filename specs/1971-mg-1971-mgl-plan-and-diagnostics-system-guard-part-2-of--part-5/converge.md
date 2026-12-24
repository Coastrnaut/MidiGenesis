# Outside converge: MG-1971

- Date: 2026-12-24
- Commit: fc642405e1 (read in the code copy at main f6810460c9; no src/ or tests/ change since)
- Batch: batch-01
- Outcome: gaps (1)

Entry chains: CLI `studio mgl validate/compile` -> src/cli/studio/studio_mgl.cpp:254 (and :282/:321) and
src/cli/mgl_cli.cpp:395 -> `mgl::checkPlan` -> src/mgl/arrangement.cpp:330-341 (param_range, param_integer,
param_truncated). MCP: generator tools src/mcp/tools/generator_tools.cpp:104/128 -> `gen::checkParamValue` ->
src/generators/engines/math_engines.cpp:55-60; CLI --param and MCP control: control_response.cpp:92-94 and
chart_writer.cpp:592 -> `checkStrategyParam` math_engines.cpp:64-70 (`params.integer`).
Tests: P = `mgl.integer_param_fraction` (paths case; tier_gate, Passed; tests/mgl/CMakeLists.txt:942),
A = `mgl.integer_param_fraction_audit` (tier_gate, Passed; :944), V = `core.r6_mgl_version_corpus`,
R = `core.r6_mgl_migration_registry` (both tier_gate, Passed).

| Item | (a) caller from entry point | (b) gate test | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 refused on track, section, JSON; `params.integer` on CLI/MCP generator | chains above; arrangement.cpp:336; math_engines.cpp:70 | P (track_param, override_param, json_param fixtures; checkStrategyParam case :101); test_mcp_generators also asserts params.integer | "must be a whole number"; P checks code and parameter name | no |
| FR-002 rounded-down warns, compiles | arrangement.cpp:339-341 | P (truncated_param.mgl :107-108) | "is played as N (the engine rounds it down ...)"; P checks the code | no |
| FR-003 audit of unmarked parameters | test-side audit over `GeneratorRegistry::builtin()` (no product caller: an audit by design) | A | — | no |
| FR-004 newly found marked rounded-down | catalog.cpp:193 (marked truncated) | A (0 suspects left) | — | no |
| FR-005 name, value, nearest whole numbers | arrangement.cpp:337 ("use lo or hi"), math_engines.cpp:58-59 | P (hint "use 2 or 3", :92) | hint text checked | no |
| FR-006 old files and corpus unchanged | — | V, R Passed | — | no |
| FR-007 audit within 300 s, sorted allow-list beside test | tests/mgl/integer_param_fraction_allow.txt (header only) | A (TIMEOUT 300) | — | no |
| SC-001 5 of 5 paths refuse 2.7 | as FR-001 | P | — | no |
| SC-002 0 unlisted suspects | — | A | — | no |
| SC-003 corpus outcomes and hashes kept | — | V, R | — | no |
| Plan: planted faults F1-F3 run once and recorded in research.md | — | the planted registry case runs inside A; F1-F3 (path faults) have no run on record; research.md has no record | — | **yes** |

Gaps:
1. Planted faults F1-F3 (T010) not run on record; research.md holds no result. Existing open task T010 covers it; no
   Convergence phase appended.

Record note: every task box T001-T011 is `[ ]` although the work is in and its tests passed in gate 2.
