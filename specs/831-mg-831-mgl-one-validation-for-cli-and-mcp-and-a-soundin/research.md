# Research: MG-831 (R6-255)

## R1 Which core entry gives CLI/MCP parity?
- Decision: `mgl::checkPlan(text)` (src/mgl/editor.cpp), used by the studio MGL editor; the CLI `mgl validate` moves to it too.
- Rationale: it is exactly `loadPlanSource` (the CLI's loading rules) + `previewCompile` (what the CLI ran) with one bound,
  so the three entry points share one function instead of three copies.
- Alternatives: call `previewCompile` in MCP only (keeps two load paths, CLI and MCP could drift on JSON plans); a new
  function (duplicates checkPlan).

## R2 How to make the pickup sound?
- Decision: documented alternative: PATCH on bar 0 is the one way; compile/preview warning `mgl.compile.pickup_empty`;
  rewrite the reference example.
- Rationale: allowed by the round plan ("or the reference states PATCH ... BAR 0 as the only way and the compiler warns");
  no change to the notes of any existing plan; the audit lists it as the short-term fix.
- Alternatives: start the first section's THEME at -PICKUP (changes compiled output of every PICKUP plan, interacts with lint
  bar counting L4-04, needs its own MG id).

## R3 Process-level parity without Python
- Decision: a C++ test program in the `mg_core_tests` runner spawns the real executables (`std::system` with redirected
  stdin/stdout/stderr files) and compares results.
- Rationale: owner direction (repo tooling in C++/CMake); covers both MCP hosts as shipped.
- Alternatives: in-process registry call (does not prove the hosts); CMake -P script (cannot carry binary corpus sources into
  JSON safely).

## R4 MCP quotas
- Finding: `QuotaPolicy` session burst 60 per session (src/mcp/quotas.h). Decision: at most 40 calls per server process.
