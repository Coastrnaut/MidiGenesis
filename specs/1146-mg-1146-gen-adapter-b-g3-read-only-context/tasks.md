# Tasks: GEN adapter b, G3 read-only context and G4 refusals (MG-1146)

**Input**: Design documents from `specs/1146-mg-1146-gen-adapter-b-g3-read-only-context/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/gen-readonly-context.md, quickstart.md

**Tests**: requested (constitution Principle V, test-first). Each story's tests are written first and must fail
before its implementation. All tests use planted inputs, the MG-1127 mock adapter and the transport counters as the
spy (0 sends); no key file, no provider, no quiet-window run, never the frozen bin-root.

**Predecessor**: MG-1145's GEN adapter and census must be on the group branch before Phase 3 (plan §Dependencies). The
MG-1133 interface is consumed as written in contracts §"Consumed from MG-1133"; tests use planted snapshots and facts.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Create planted fixtures in tests/qt/fixtures/gen1146/: `guard-families.json` (`{"version":1,"families":[...]}`, sorted, unique, every family an existing `MetricSpec::family`), `guard-families-bad-{unsorted,duplicate,unknown}.json`, `shared-facts.txt` (with a constraint section of `id: text` lines), and a README listing each planted case and its expected code
- [X] T002 Add the test executable `test_gen_readonly_context` (tests/qt/test_gen_readonly_context.cpp, empty skeleton) linked with `mg_real_validation`, and register CTest names `gen.readonly_context` and `gen.no_hidden_constraint` in tests/qt/CMakeLists.txt (fixtures read-only, a temp dir per test)

## Phase 2: Foundational (blocks all stories)

- [X] T003 Write failing unit cases for the guard scope in tests/qt/test_gen_readonly_context.cpp: scope opens/closes; nested scope refused (`gen.guard_nested`); violations cleared on a new scope; a violation recorded from a worker thread started inside the scope is seen by the scope
- [X] T004 Implement the Qt-free guard in include/midigenesis/core/call_guard.h and src/core/call_guard.cpp per data-model "CallGuard": process-wide atomic active pointer set by an RAII scope, `outerTool`, `deniedFamilies` ("sorted set<string>"), `violations` (`{code, entry, family}`), entry functions `guardWrite(entry)` and `guardMetricFamily(family)` that only record and return whether the call is refused; register the files in the mg_core sources
- [X] T005 Write failing guard-list loader cases (missing file, sha256 mismatch, malformed JSON, unsorted, duplicate, unknown family each give `gen.guard_list_invalid`; the good list loads) in tests/qt/test_gen_readonly_context.cpp
- [X] T006 Implement the guard-family list loader and the `GenContext`/`ValidationRecord` types in src/mcp/gen/gen_readonly.h and src/mcp/gen/gen_readonly.cpp (sha256 must be "64 lowercase hex"; families "sorted, unique, each equal to some `MetricSpec::family`"); place next to MG-1145's GEN adapter files (divergence note if its folder differs)
- [X] T007 Implement the guarded tool wrapper in src/mcp/gen/gen_readonly.cpp: opens the guard scope around each handler call, after return replaces the result by the refusal `<code>: <message>` when any violation was recorded (first recorded violation gives the code; no partial handler output), returns an error outcome that counts as one tool call (FR-008)

**Checkpoint**: guard, loader and wrapper exist; story work can start.

## Phase 3: User Story 1 - Tools read only the validated snapshot of their own cell (P1) MVP

**Goal**: every offered tool receives exactly the validated snapshot of its cell and window.
**Independent test**: `gen.readonly_context` snapshot cases: stale, other cell, hidden field each refused with their code; spy 0.

- [X] T008 [US1] Write failing cases in tests/qt/test_gen_readonly_context.cpp: other-cell snapshot -> `gen.context_other_cell`; stale revision -> `gen.context_stale`; planted hidden field (same revision, different facts hash) -> `gen.context_hidden_state`; a snapshot failing both cell and revision -> `gen.context_other_cell` (check order); valid snapshot passes and the tool sees cell, window and revision hash; spy 0; in a mock tool loop a refused call returns `<code>: <message>` as the tool result, counts once in `toolCallsExecuted`, the loop goes on to the next turn and nothing is sent beyond MG-1145's turn bound (FR-008); spy 0 (SC-001)
- [X] T009 [US1] Implement the pre-call snapshot check in src/mcp/gen/gen_readonly.cpp in the fixed order cell id, revision hash, `sha256(canonical(snapshot)) == record.factsHash` (data-model "GenContext")
- [X] T010 [US1] Bind each GEN tool's `GenContext` by closure when the window job's tool set is built in tests/tools/real_validation.cpp (`windowTools` and the MG-1145 GEN adapter path): harness readers read the validated snapshot, not `b.envelope.score`; no schema property added (FR-002); assert in a test that MG-1145's projected-schema digests are unchanged

## Phase 4: User Story 2 - Only read-only tools run, checked through every call (P1)

**Goal**: no write is reachable from a GEN tool call.
**Independent test**: planted mutating handler refused with `gen.not_read_only` naming both handlers; revision hash unchanged.

- [X] T011 [US2] Write failing cases in tests/qt/test_gen_readonly_context.cpp: tool declared other than `ReadOnly` -> not offerable in the census and refused when called; read-only tool whose handler calls a write handler via `mcp::ToolRegistry::call` -> `gen.not_read_only` naming outer and inner handler, song revision hash equal before and after (SC-002); handler that catches the inner refusal and returns normally is still refused (fail closed); a direct workspace commit and a file save from a handler are refused
- [X] T012 [P] [US2] Call `guardWrite` before every mutation in src/workspace/service.cpp (commit incl. draft-branch candidates), src/workspace/restore.cpp, src/workspace/branch_switch.cpp and src/workspace/checkpoint_scheduler.cpp; on refusal return the existing error path without writing
- [X] T013 [P] [US2] Call `guardWrite` before every file write reachable from a tool: the atomic save in src/midi/smf.cpp and the export writers under src/export/
- [X] T014 [P] [US2] In src/mcp/tool_registry.cpp make `ToolRegistry::call` record `gen.not_read_only` and refuse any tool whose side effect is not `ReadOnly` while the guard is active
- [X] T015 [US2] In the census (MG-1145 census writer in tests/tools/real_validation.cpp) mark any tool with side effect other than `ReadOnly` as not offerable with reason `not_read_only`

## Phase 5: User Story 3 - No metric reaches the model, directly or through another tool (P1)

**Goal**: guard-family metrics are never computed during a GEN call.
**Independent test**: planted transitive metric call refused with `gen.metric_leak` naming the family; no metric value in the result.

- [X] T016 [US3] Write failing cases in tests/qt/test_gen_readonly_context.cpp: for every family on the planted list a read tool calling that family through a helper -> `gen.metric_leak` naming the family and a result text with no metric value (SC-003); a family not on the list is allowed; `metrics_catalog` and every `evaluate_*` never offered (listed not offerable, reason `metric_leak`); the GEN route started without the guard-list options exits 2 (usage), and with a missing, mismatched or bad guard list exits 7 with `gen.guard_list_invalid`; the spy reads 0
- [X] T017 [P] [US3] Call `guardMetricFamily` at each family compute entry (for `computeMetrics`, once per baseline family it computes, so the refusal names the exact family): `computeMetrics` (baseline families) in src/analysis/analysis.cpp, each `detail::compute<Family>Metrics` in src/analysis/metric_*.cpp, and `computeAllMetrics`/`computeExtendedMetrics` in src/analysis/metric_registry.cpp; add a test case that enumerates every family in `metricRegistry()` and proves each has a guarded entry
- [X] T018 [US3] Add the strict options `--guard-families PATH` and `--guard-families-sha256 HEX` to the GEN route and `gen-census` in tests/tools/real_validation.cpp (refused outside them, exit 2); load the list before any provider is built; record path and hash in the run settings and the census header
- [X] T019 [US3] Exclude `metrics_catalog` and `evaluate_*` from the GEN tool set in tests/tools/real_validation.cpp (census lists them not offerable, reason `metric_leak`); `window_check_draft` stays refused by the guard when its family is listed

## Phase 6: User Story 4 - No rule is known only to the tools (P2)

**Goal**: every tool constraint is stated in the shared facts.
**Independent test**: `gen.no_hidden_constraint`: planted tool-only constraint fails; the real tool set passes.

- [X] T020 [US4] Write failing cases for `gen.no_hidden_constraint` in tests/qt/test_gen_readonly_context.cpp: planted tool with a constraint id missing from `shared-facts.txt` -> `gen.hidden_constraint` (tool, id); same id with different text -> fails; real GEN tool set against the planted facts -> passes (SC-004)
- [X] T021 [US4] Add per-tool declarations (`snapshotRead` "validated_snapshot or stateless", `metricFamilies` "must be empty for an offerable tool", `constraints` ids `[a-z0-9_.]+` "unique per tool") and the hidden-constraint check in src/mcp/gen/gen_readonly.cpp
- [X] T022 [US4] Add census columns `snapshot_read`, `metric_families`, `constraints` (`{id, text_sha256}`) and header `hidden_constraint_check` to the MG-1145 census in tests/tools/real_validation.cpp; a failing check makes `gen-census` exit 5 and a run stop before its first send (exit 7, MG-1023 table)

## Phase 7: Polish and cross-cutting

- [X] T023 Confirm runs without the GEN route are byte-identical (FR-010): an existing fullsong mock run's outputs hash-equal before and after, in tests/qt/test_gen_readonly_context.cpp
- [X] T024 [P] Run the regression set of quickstart.md (SC-005: tool-loop, role-tools, real_validation and fullsong tests; `^(governance|docs)\.`) through the test token, with `--timeout 900`
- [X] T025 [P] Record the residual limits (self-implemented metric formula, undeclared handler constraint; research D3, D7) in the census notes field written by tests/tools/real_validation.cpp and in the feature's evidence note
- [X] T026 Run the configure-time mg_core link check and `governance.qt_free_core` to confirm `call_guard` keeps mg_core Qt-free
  (run deferred to the final test run. No code is missing, checked by reading 2026-12-12: `call_guard.h` and
  `call_guard.cpp` include only the standard library and core headers, src/CMakeLists.txt calls
  `mg_assert_qt_free mg_core` at the end of every configure, and `governance.qt_free_core` is registered)

## Dependencies and execution order

- Phase 1 -> Phase 2 -> Phases 3-6 -> Phase 7. MG-1145's adapter and census must be merged before T010, T015, T018, T019, T022.
- US1 (T008-T010), US2 (T011-T015), US3 (T016-T019) depend only on Phase 2; US4 (T020-T022) depends on Phase 2 and the census columns of T015.
- Inside each story the test task comes first and must fail before the implementation tasks.

## Parallel examples

- US2: T012, T013 and T014 touch different files (workspace, midi/export, mcp registry) and run in parallel after T011.
- US3: T017 (analysis) runs in parallel with T018/T019 (real_validation) after T016.
- Polish: T024 and T025 in parallel.

## Implementation strategy

MVP is Phase 2 plus US1 (snapshot identity), then US2 and US3 (the two G4 halves, both P1), then US4. One build and the
feature tests after each story; the full suite only at the batch gate.
