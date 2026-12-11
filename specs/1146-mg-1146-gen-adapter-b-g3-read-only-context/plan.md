# Implementation Plan: GEN adapter b, G3 read-only context and G4 refusals

**Branch**: `round8/specs` (planning; implementation on the S1 group branch) | **Date**: 2026-12-10 |
**Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1146-mg-1146-gen-adapter-b-g3-read-only-context/spec.md`

## Summary

Every tool the GEN (tool-assisted, T) arm is offered must (G3) read only the read-only snapshot that MG-1133 validated
for the current cell and window, and (G4) never write, never reach a non-read-only handler and never compute a metric
of the study's guard families, directly or through anything it calls; and no tool may enforce a rule the shared facts
do not state. The approach:

1. **Context binding (G3)**: the GEN adapter (MG-1145's files) binds each offered tool to one `GenContext`
   (cell id, window index, revision hash, facts hash, the snapshot) by closure; no schema property is added. Before
   each handler runs, the wrapper compares the snapshot it is about to hand over with MG-1133's validation record and
   refuses with `gen.context_other_cell`, `gen.context_stale` or `gen.context_hidden_state`.
2. **Run-time read-only guard (G4)**: a small Qt-free guard scope in `mg_core` is active for the whole duration of every
   GEN tool call. Write entry points (song workspace commit/restore/branch/checkpoint, candidate store writes, export
   writes, and `mcp::ToolRegistry::call` of any tool whose side effect is not `ReadOnly`) and the metric compute entry
   points (per family) consult it. A write records a `gen.not_read_only` violation (outer tool plus inner handler); a
   guard-family metric records a `gen.metric_leak` violation (family). After the handler returns, any recorded
   violation replaces the handler's result with the refusal text, so a handler that swallows an inner error still
   fails closed and no metric value reaches the model.
3. **Guard-family list**: read once at route start from the frozen protocol package file named by
   `--guard-families PATH` and pinned by `--guard-families-sha256 HEX`; missing, unreadable, hash mismatch or an unknown
   family stops the GEN route with exit 7 and `gen.guard_list_invalid` before any send (a missing option is
   usage, exit 2; MG-1023 table).
4. **Census and hidden-constraint check (FR-006, FR-007)**: each GEN tool declares its snapshot read, its metric
   families and the ids of the constraints it enforces; MG-1145's census gains those three columns; a check compares
   each declared constraint with the constraint list in MG-1133's shared facts and fails with `gen.hidden_constraint`
   naming the tool and constraint.

All tests run on planted handlers, planted snapshots, a planted guard list, the mock adapter and the transport spy
(0 sends). Runs without the GEN route are unchanged.

## Technical Context

**Language/Version**: C++20 (MSVC on Windows x64 of record; GCC/Clang on Linux, Apple Clang on macOS through the existing presets)

**Primary Dependencies**: `mg_core` (guard scope, analysis metric registry, workspace service), `mg_mcp` (tool
registry, role tools, the MG-1145 GEN adapter), `mg_real_validation` (fullsong GEN route, Qt, test tool). No new
third-party dependency.

**Storage**: none new; the guard-family list is a read-only JSON file in the frozen protocol package.

**Testing**: CTest; one new test `gen.readonly_context` (test executable under tests/qt linked with `mg_real_validation`:
the mock adapter from MG-1127 and the transport counters `src/qt/transport_counters.cpp` as the spy) and the census check `gen.no_hidden_constraint`; regression: existing tool-loop,
role-tools and fullsong tests (SC-005).

**Target Platform**: Windows x64 (runs of record); Linux and macOS build and pass CI.

**Project Type**: native desktop/CLI product with a Qt-free core and a Qt test tool (`real_validation`).

**Performance Goals**: guard check is a thread-local/atomic read per write or metric entry; no measurable change to
tool-call latency (no performance claim is made).

**Constraints**: `mg_core` stays Qt-free; no network, provider or key access in any test; no schema property added
for context (FR-002); quiet windows and the frozen bin-root are never touched by census or mock runs (inherited from
MG-1145); runs without GEN options byte-identical.

**Scale/Scope**: at most 16 tools per role (MG-1145 caps); about 11 metric families in the registry; 4 user stories,
9 FRs, 5 SCs.

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Check | Status |
|---|---|---|
| I Native toolchains | C++20/CMake only; no new platform `#ifdef`; guard is portable standard C++ | PASS |
| II Offline deterministic core | Guard lives in `mg_core` with no Qt, no network; refusals are deterministic; no change to MIDI output | PASS |
| III Modular, safe integrations | No provider call; mock adapter only; no silent fallback (a refused call returns refusal text, never a substitute tool) | PASS |
| IV MIDI correctness | No MIDI path changed; song revision hash asserted unchanged after a planted write (SC-002) | PASS |
| V Test-first evidence | `gen.readonly_context` written first and fails without the guard; planted cases per SC | PASS |
| VI Honest quality | Mocks are labelled mock; no claim that GEN is qualified (research decides from the census) | PASS |
| VII Provenance/privacy | No key file read; logs carry codes and names, no secrets | PASS |
| Studio 2.0 (locks, one write path) | Guard sits on the one workspace write path; it only refuses, never adds a second mutable store | PASS |

No violations; Complexity Tracking stays empty. Re-check after Phase 1: unchanged (PASS).

## Project Structure

### Documentation (this feature)

```text
specs/1146-mg-1146-gen-adapter-b-g3-read-only-context/
├── plan.md              # this file
├── research.md          # Phase 0 decisions
├── data-model.md        # GenContext, validation record, guard scope, violation, guard list, tool declaration
├── quickstart.md        # how to run the planted cases
├── contracts/
│   └── gen-readonly-context.md   # codes, options, census columns, guard behaviour
├── checklists/
└── tasks.md             # /speckit-tasks
```

### Source Code (repository root)

```text
include/midigenesis/core/call_guard.h      # new: Qt-free guard scope (read-only + metric family deny set), violations
src/core/call_guard.cpp                     # new
src/analysis/analysis.cpp, metric_*.cpp      # guard check at each family compute entry (computeMetrics for the baseline
                                            #      families, detail::compute<Family>Metrics, computeAllMetrics/computeExtendedMetrics)
src/workspace/service.cpp, restore.cpp,     # guard check before every mutation (commit incl. draft-branch candidates,
  branch_switch.cpp, checkpoint_scheduler.cpp #    restore, branch create/switch, checkpoint)
src/midi/smf.cpp (atomic save), export      # guard check before every file write reachable from a tool
src/mcp/tool_registry.cpp                   # ToolRegistry::call refuses non-ReadOnly tools while the guard is active
src/mcp/gen/gen_readonly.{h,cpp}            # new: GenContext, snapshot check, guarded tool wrapper, guard-list loader,
                                            #      hidden-constraint check (next to MG-1145's GEN adapter files)
tests/tools/real_validation.cpp             # GEN route: --guard-families/--guard-families-sha256, wrap offered tools,
                                            #      census columns (MG-1145 census) and the hidden-constraint check
tests/qt/test_gen_readonly_context.cpp      # new: gen.readonly_context and gen.no_hidden_constraint (links mg_real_validation
                                            #      for the mock adapter and the transport counters used as the spy)
tests/qt/fixtures/gen1146/                  # planted guard list, planted snapshots, planted shared facts
tests/qt/CMakeLists.txt                     # register the two tests (RUN_SERIAL not needed: fixtures read-only, temp dirs per test)
```

**Structure Decision**: the guard is a core facility because the write and metric entry points it must observe live in
`mg_core` (workspace, analysis, export); the GEN-specific logic (context, wrapper, list loader, constraint check) sits
in `mg_mcp` beside MG-1145's adapter so the Qt test tool only wires options. If MG-1145 places its adapter elsewhere,
`gen_readonly.*` moves next to it (divergence note, no FR change).

## Dependencies and divergence notes

- **MG-1145** (G1 census, G2 caps) is the predecessor: the census document, its schema and the GEN adapter files are
  extended, not replaced. Until it is implemented the census columns are planned against its spec (FR-001 lists
  "snapshot read" already).
- **MG-1133** (FS-B; amendment row: identical canonical facts, read-only snapshot, hidden-state/stale/literal-leak
  negatives) supplies the validated snapshot, its validation record and the shared facts text. It has no spec folder
  yet; this plan consumes the interface stated in [contracts/gen-readonly-context.md](contracts/gen-readonly-context.md)
  §"Consumed from MG-1133". If MG-1133 lands with different names, the adapter maps them (divergence note in the
  ledger, no FR change). Tests use planted snapshots and facts, so they do not wait on MG-1133.
- **MG-1101** final turn: no tools, so no G3/G4 check.
- **MG-1134** outcome when snapshot validation fails at window start (spec Edge Cases); this feature only refuses calls.
- **MG-1147** (replay, mock F16, receipts) follows and reuses the wrapper.

## Complexity Tracking

No constitution violations.

## Analyze findings (2026-12-10)

- HIGH E1 (resolved): FR-008 (refusal counted, loop continues, turn bound) had no test; added to T008.
- MEDIUM M1 (open): MG-1133 has no spec folder yet; the consumed interface is stated in the contract and tests use
  planted snapshots and facts; a name mismatch is a divergence note.
- MEDIUM M2 (resolved in T017): `computeMetrics` covers several baseline families at once; the guard is consulted once
  per family so the refusal names the exact family.
- MEDIUM M3 (open, documented): a handler that re-implements a metric formula or an undeclared constraint is not seen
  at run time (research D3, D7); covered by the census declarations, the MG-1145 handler digest and research's
  per-tool read; recorded in the census notes (T025).
- LOW L1 (open): the process-wide guard assumes one GEN route per process (research D2); nesting is refused
  (`gen.guard_nested`).
- LOW L2 (open): the options are refused outside the GEN route and `gen-census` (contract), a rule stated in the
  contract rather than the spec.

## Divergence note (implement, 2026-12-10)

- MG-1133 is not on the group branch. Its validated snapshot is stood in by `ai::ValidatedSnapshot` built at window-job
  start in tests/tools/real_validation.cpp (`genWindowContext`): cell id `fullsong.gen-t.<window key>`, the job's base
  revision hash (`envelopeHash`; the census uses the canonical event hash of the base song), the window score and the
  shared facts. `factsHash` = sha256 of the canonical JSON of cell, window, revision, the score's canonical event hash
  and the shared facts. The shared facts stand-in is the constraint section `kGenSharedFacts`, whose texts the window
  system text states word for word; tests replace it with tests/fixtures/gen1146/shared-facts.txt.
- Files: the Qt-free GEN pieces are in include/midigenesis/ai/gen_readonly.h and src/ai/provider/gen_readonly.cpp, next
  to MG-1145's gen_census (not src/mcp/gen). Fixtures are in tests/fixtures/gen1146 (the tree's fixture folder, read
  through MG_FIXTURE_DIR), the test program is tests/qt/gen/gen_readonly_context.cpp (beside MG-1145's gen tests),
  registered as gen.readonly_context and gen.no_hidden_constraint (the hiddenConstraintCheck slot).
- T012: the workspace guard sits at the single write choke point every service mutation (commit, draft-branch
  candidates, restore, branch switch, checkpoints) passes through, the store's write transaction:
  `MemoryWorkspaceStore::write()` and `SqliteWorkspaceStore::write()`. T013: `midi::writeFileAtomic` (SMF saves and every
  src/export writer) and `writeTextAtomic` in src/core/project.cpp. T014: `ToolRegistry::call` refuses a non-read-only
  tool before argument validation.
- T017: each `detail::compute<Family>Metrics` and `computeMetrics` (once per baseline family) are guarded;
  `computeAllMetrics`/`computeExtendedMetrics` only call these, so they need no own entry (the enumeration test proves
  every registered family is reached).
- GEN tool set: the T arm offers the harness window tools only (no MG-374 evaluation tools, no metrics_catalog), all with
  snapshot read `validated_snapshot`; `FullSongOptions::windowToolSet` lets the route supply the whole set. The GEN run
  uses one worker, since the guard scope is process-wide.
- MG-1145's census test (k) now expects a `workspace_session` reader to be listed not offerable (FR-001).
- Follow-up after the merge of main: metric_pitch.cpp, metric_interval.cpp and metric_seam.cpp are under the seam-contract
  freeze (governance.r6_seam_contract_frozen), so those three families are guarded at their callers in
  src/analysis/metric_registry.cpp (computeExtendedMetrics and detail::computeFamilyMetrics) and their sources stay
  byte-identical. The list of known families (every MetricSpec::family) is built by the caller (real_validation), so
  mg_ai gains no edge to analysis (governance.r8_module_edges).
