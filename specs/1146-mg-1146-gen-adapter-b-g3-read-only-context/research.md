# Research: MG-1146 GEN adapter b (G3 read-only context, G4 refusals)

No NEEDS CLARIFICATION remained after the spec's clarification session; the decisions below fix the design choices.
Sources: spec.md; MG-1145 spec (census, caps); b85-r6-research-input.md §6.3 conditions 2-4 (research/paper,
`docs/lab/research-review-audit/agents-1210b/b85-r6-research-input.md:787-806`); code read at the worktree base:
`include/midigenesis/mcp/tool_registry.h:21` (SideEffect), `include/midigenesis/mcp/role_tools.h` (admission classes),
`src/ai/provider/toolloop.cpp:179` (handler call), `tests/tools/real_validation.cpp:2006-2130` (`windowTools`: harness
score readers bound to a harness-chosen base, `metrics_catalog` offered, `window_check_draft` computes metric families).

## D1 Run-time guard instead of declaration-only checks

- **Decision**: a guard scope (`mg::core::CallGuard`) is active for the whole duration of each GEN tool call; write and
  metric entry points consult it and record violations; the GEN wrapper turns any violation into a refusal after the
  handler returns and drops the handler's result.
- **Rationale**: the spec's first clarification: declarations feed the census only; the guard decides. Recording plus
  post-call replacement fails closed even when a handler catches the inner error and returns a value built from it.
- **Alternatives**: static call-graph analysis of handlers (not feasible for `std::function` handlers, brittle);
  declaration-only (rejected by the clarification); a separate process per tool call (heavy, changes timing and
  determinism for no gain).

## D2 Guard scope is process-wide while a GEN call runs

- **Decision**: the guard state is a process-wide atomic pointer set by an RAII scope; GEN tool calls are serialized by
  the tool loop (one handler at a time), so any thread a handler starts is also covered. Nesting a second scope is a
  programming error and refused (`gen.guard_nested`, test-only code, never reached by the route).
- **Rationale**: a thread-local flag would miss work a handler hands to a worker thread (some analysis code may use
  jobs); one process runs one GEN route.
- **Alternatives**: thread-local only (misses worker threads); passing the guard through `ToolContext` (would not reach
  `mg_core` analysis functions called without a context).

## D3 Where the guard is consulted

- **Decision**: (a) every song workspace mutation (commit, including draft-branch candidates; restore; branch create
  and switch; checkpoint), (b) every file write reachable from a tool (atomic save helpers, export writers),
  (c) `mcp::ToolRegistry::call` for any tool whose side effect is not `ReadOnly`, (d) each metric family's compute entry
  (baseline `computeMetrics`, each `detail::compute<Family>Metrics`, and `computeAllMetrics`/`computeExtendedMetrics`,
  which reach the families). (a)-(c) record `gen.not_read_only` with the inner handler or entry name; (d) records
  `gen.metric_leak` with the family when the family is on the guard list.
- **Rationale**: these are the narrow points through which all writes and metric values flow; the registry check covers
  "a read-only tool whose handler calls a write handler" at the tool level, (a)/(b) cover direct core calls.
- **Residual risk (documented, not hidden)**: a handler that re-implements a metric formula with its own code is not
  seen by (d). It is covered by the census column "metric families" (declared per tool), the MG-1145 handler digest
  (any handler change changes the digest and re-opens research review) and b85 condition 4's per-tool handler read.

## D4 Snapshot check order and identity

- **Decision**: before each call the wrapper checks, in order: cell id (else `gen.context_other_cell`), revision hash
  (else `gen.context_stale`), canonical facts hash of the snapshot content (else `gen.context_hidden_state`). The facts
  hash is the sha256 of MG-1133's canonical serialization of the snapshot; any field not in the validated facts
  changes it.
- **Rationale**: one code per case and a deterministic order, so a snapshot that is both stale and from another cell
  reports the cell first (the more serious case).
- **Alternatives**: comparing object identity (would not catch a planted copy with extra state).

## D5 Context passed by closure, never by schema

- **Decision**: the wrapper binds the `GenContext` when the tool set for a window job is built; schemas are untouched
  (FR-002), so MG-1145's projected-schema digests are unchanged by this feature.

## D6 Guard-family list file

- **Decision**: JSON `{"version":1,"families":[...]}` with sorted unique family names, each an existing
  `MetricSpec::family` value; options `--guard-families PATH` and `--guard-families-sha256 HEX` (64 lowercase hex), both
  required whenever the GEN route is selected. Missing option: usage, exit 2. Missing or unreadable file, hash
  mismatch, bad JSON, unsorted or duplicate or unknown family: exit 7 (MG-1023 table, lead decision 2026-12-10), code
  `gen.guard_list_invalid`, nothing sent, no provider built. The path and
  hash are recorded in the run settings and the census header.
- **Rationale**: spec clarification 3; strict validation so a typo cannot silently empty the deny set.
- **Alternatives**: compiled-in list (research owns the list, so it lives in the protocol package).

## D7 Hidden-constraint check

- **Decision**: each GEN tool declares `constraints`: a list of ids (`[a-z0-9_.]+`) with one text each. MG-1133's
  shared facts carry a constraint section (id plus text). The check fails with `gen.hidden_constraint` (tool, id) for
  any declared id missing from the shared facts or whose text differs byte for byte. It runs in the census
  (`real_validation gen-census`) and in the test `gen.no_hidden_constraint`.
- **Rationale**: "no hidden tool-only constraint" must be checkable; byte equality avoids paraphrase drift.
- **Residual risk**: an undeclared constraint inside a handler is not detected by the check; mitigated as in D3 by the
  handler digest and research's per-tool read. Recorded as a known limit in the census notes.

## D8 Refusal inside the loop

- **Decision**: a refused call returns the refusal text (`<code>: <message>`) as the tool result, counts as one tool
  call (`toolCallsExecuted`), and the loop continues within MG-1145's turn bound (FR-008); the outcome is an error
  outcome so the transcript marks it.

## D9 Tests

- **Decision**: one test executable under tests/qt (the spy is the Qt transport counters) registered as `gen.readonly_context` (US1-US3: 3 snapshot cases, planted
  mutating handler with revision hash before/after, planted transitive metric call per guard family, census never
  offers `metrics_catalog`/`evaluate_*`) and `gen.no_hidden_constraint` (US4: planted tool-only constraint fails, real
  tool set passes against planted shared facts). Mock adapter and transport spy from MG-1127; spy must read 0.
- **Rationale**: SC-001..SC-004; SC-005 by running the existing tool-loop, role-tools and fullsong tests unchanged.

## D10 Harness readers and existing harness tools

- **Observation**: today's `windowTools` binds readers to `b.envelope.score` chosen by the harness and offers
  `metrics_catalog` and `window_check_draft` (computes metric families). Under this feature, harness readers are bound
  to the validated snapshot (D5); `metrics_catalog` and `evaluate_*` are never offered (FR-005) and
  `window_check_draft` is refused by the guard when its family is on the list. Choosing the fixed per-arm subset stays
  with MG-1133 (MG-1144 assumption); this feature enforces, it does not choose.
