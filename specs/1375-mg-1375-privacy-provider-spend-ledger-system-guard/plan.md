# Implementation Plan: Spend guards on tool-loop input growth, unchanged material and estimate overruns (MG-1375)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

AC-1: `runToolLoop` (src/ai/provider/toolloop.cpp:36) already sums reported usage per turn (`addUsage`, toolloop.cpp:106)
and has a pre-send hook for the MG-1954 output budget (`budgeted`, toolloop.cpp:117). A new `ToolLoopOptions::
maxInputMultiple` (0 = off) adds a second pre-send check beside it: cumulative input sent (reported input plus cache
tokens, or the turn's `estimateInputTokensUpperBound` when not reported) plus the next request's estimate against
`multiple x firstTurnInput`; over the limit stops with `tool.input_growth_exceeded` before the journal and the provider.
The role path passes it through: `RoleTaskBudget::maxLoopInputMultiple` (role_configuration.h:39, JSON written only when
non-zero) → `ProviderBudget::maxLoopInputMultiple` (role.h:45, via `roleProviderBudget`, role_configuration.cpp:196) →
`opts.maxInputMultiple` in `askProvider`'s tool path (role.cpp:458-465).

AC-2: no product change. The rule is `outOfScopeNoteIds` (src/workspace/scope_check.cpp:76), called by
`WorkspaceService::commit` for a declared scope (src/workspace/service.cpp:670-672, MG-655). The existing program
tests/core_standalone/r6_declared_scope_check.cpp (registered as `core.r6_declared_scope`, tests/workspace/CMakeLists.txt:99)
already has the pitch-moved case (line 87). It gains a `planted-count` argument that runs a count-only comparator over
the same cases and passes only when that comparator misses the pitch case; the ledger-named row runs it.

AC-3: a new read-only report over the MG-485 ledger rows: `estimateOverruns(attempts)` in a new
include/midigenesis/workspace/estimate_overrun.h (+ src/workspace/estimate_overrun.cpp), using the attempt's
`reservedInputTokens/reservedOutputTokens` against reported `inputTokens/outputTokens` (the same comparison as the
`overrun` flag set in `settle`, provider_budget.cpp:283), with sizes sorted, max, median and p95 by nearest rank. A new
studio read row `budget overruns` (src/cli/studio/studio_provider.cpp, beside `budget show` at :905) prints it.

Built 2026-12-31 on top of main: AC-2, AC-3 and the CLI row are the commits of the first build (5d4517a81e, 671bea8142,
6d0ce8b5dd, 684aa66c30, 8b83686471). The loop's check and the role's way to it are written new: the estimate of FR-002, the saved
configuration through `RoleToolPolicy::inputMultiples` to the coordinator (window and resume) and through `RoleConfigService` to
`studio role run`, and the words of FR-010. The window that shows and sets the multiple, and shows the report, is MG-4017.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev builds)
**Primary Dependencies**: mg_core `ai/toolloop.h`, `ai/budget.h` (estimate), `orchestration/role.h`,
`orchestration/role_configuration.h`, `workspace/provider_budget.h`, `workspace/store.h` (ProviderAttemptRecord),
`workspace/scope_check.h`; studio CLI `src/cli/studio/studio_provider.cpp`
**Storage**: none new (reads existing ledger rows; role configuration JSON gains one optional key)
**Testing**: new Qt-free program `spend_guards_check` (tests/core_standalone/spend_guards_check.cpp) for ac01 and ac03;
ac02 reuses `r6_declared_scope_check` with the new `planted-count` argument. Rows in tests/privacy_provider.cmake:
`backlog.cap_0089.ac01_cap_cumulative_input_growth_tool_loo`, `backlog.cap_0089.ac02_check_material_outside_request_prese`,
`backlog.cap_0089.ac03_check_preflight_token_estimate_again`; CLI test `cli.cap_0089_budget_overruns`
(tests/cli/studio/budget_overruns/); existing `core.r6_declared_scope`, `ai.toolloop_truncated_code`,
`core.provider_budget_standalone` unchanged and passing
**Target Platform**: Windows x64 of record; Linux/macOS dev builds
**Project Type**: desktop app with a Qt-free core, CLI and MCP
**Performance Goals**: the growth check is O(1) per turn; the report is one pass plus a sort per session
**Constraints**: mg_core Qt-free and network-free; mock providers and planted ledgers only; reservation before send, no
automatic resend, no silent provider or key switch (unchanged paths)
**Scale/Scope**: about 150 lines of product code, one new test program, one test argument, one CLI row

## Constitution Check

- I/II Qt-free, offline core: toolloop, role, workspace report are mg_core; the CLI row is in mg_studio_cli. PASS
- III Safe optional integrations: the new stop happens before sending; nothing is retried, resent or switched. PASS
- V Proportionate verification: planted faults for each AC; existing tests as regression. PASS
- VII Privacy: the report holds counts and token numbers only. PASS
- Studio 2.0: the multiple is a person-only setting in the role configuration (MG-483 path, `orch.roleconfig.invalid`). PASS

Post-design re-check: PASS (no migration, no golden rewritten; one new CLI name → interface index regenerated).

## Project Structure

### Documentation (this feature)

```text
specs/1375-mg-1375-privacy-provider-spend-ledger-system-guard/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/spend-guards.md
└── checklists/requirements.md, checklists/spend-guards.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/toolloop.h                  # ToolLoopOptions::maxInputMultiple; kInputGrowthCode
src/ai/provider/toolloop.cpp                       # pre-send growth check beside budgeted()
include/midigenesis/orchestration/role_configuration.h, src/orchestration/roles/role_configuration.cpp   # RoleTaskBudget::maxLoopInputMultiple (0, 1..64), JSON
include/midigenesis/orchestration/role.h, src/orchestration/roles/role.cpp   # ProviderBudget::maxLoopInputMultiple → opts
include/midigenesis/workspace/estimate_overrun.h, src/workspace/estimate_overrun.cpp   # OverrunStats, OverrunReport, estimateOverruns()
src/cli/studio/studio_provider.cpp                 # read row `budget overruns`
tests/core_standalone/spend_guards_check.cpp       # ac01 (growth) and ac03 (report) with planted faults
tests/core_standalone/r6_declared_scope_check.cpp  # `planted-count` argument (ac02)
tests/cli/studio/budget_overruns/                  # cli.cap_0089_budget_overruns (planted workspace)
tests/privacy_provider.cmake, tests/cli/CMakeLists.txt, tests/governance/gate_core_step/core-step-dropped-tests.tsv
tests/resources/generated/reference/interfaces/interface-index.json   # regenerated for `budget overruns`
```

**Structure Decision**: mg_core sources are globbed per module (src/CMakeLists.txt:16-38), so the new file needs no
CMake edit, only a re-run of `cmake --preset`. A new small workspace file for the report (not cost_token_view.cpp, which MG-1314 changes) and
existing files for the loop and role settings.

**Shared with**: tests/privacy_provider.cmake (every spend-ledger sibling); src/cli/studio/studio_provider.cpp (MG-1314
`budget show` fields, MG-2529 `budget uncertainty`, `budget set`, `budget breaker-reset`; this plan adds only
`budget overruns`); include/midigenesis/orchestration/role.h and src/orchestration/roles/role.cpp (MG-1374 adds
`outputLimitConfigured`, `stepOutputLimit`, `Provenance::outputLimits`; this plan adds only `maxLoopInputMultiple`);
role_configuration.cpp (MG-1374 sets `outputLimitConfigured` in `roleProviderBudget`; this plan copies the multiple in
the same function). No sibling plans a toolloop option, an overrun report or a `cap_0089` test.

## Splits

- GUI split: the overrun report and the multiple's setting in the studio budget and role panels (src/gui/cost_token_panel.cpp,
  src/gui/role_config_panel.cpp): MG-4017. The panel keeps a saved multiple until then.
- The ledger's own overrun mark counts the retained context as reserved: a new id, not allocated yet (NEW-E in ledger-group-1.tsv).
- Operator-run (never done by an agent): reading overruns of real paid sessions.

## Complexity Tracking

None.
