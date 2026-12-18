# Specification analysis: MG-3632 (backfill, 2026-12-18)

`/speckit-analyze`, read-only, over spec.md, plan.md, tasks.md, amendment 001 and the backfilled research.md,
data-model.md, contracts/revision-store.md and quickstart.md. These were checked against the code on origin/proto/1217
08098016e: include/midigenesis/workspace/revision_store.h, src/workspace/revision_store.cpp,
include/midigenesis/workspace_qt/revision_index.h, tests/workspace/experiment/revision_store_check.cpp and
tests/workspace/CMakeLists.txt:380-400. spec.md, plan.md and tasks.md were part of batch gate 20261217T051341Z and are
not edited.

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| I1 | Inconsistency | LOW | spec.md FR-1; tasks.md T001 | FR-1 and T001 list "jobs" among the store's immutable records. The store holds no job record: a job's plan, run record and receipts live in the MG-3629 controller workspace, and a revision carries its receipt digests. | None; data-model.md lists the store's records as built. |
| I2 | Inconsistency | LOW | tasks.md T001 ("src/core"); plan.md | The core code is in src/workspace (mg_core, Qt-free), beside the MG-3629 controller, not in src/core. | None; research.md records it. |
| I3 | Inconsistency | LOW | plan.md Tests, tasks.md T006 | `cli.revision_lineage_osf` was renamed `core.revision_lineage_osf` (a library check until the F25 CLI parity work); the spec's Evidence section and the tasks note record it. | None. |
| U1 | Underspecification | LOW | spec.md FR-7 | "A client-provided path never chooses the trusted store" has no surface to test yet: there is no CLI or MCP command, and the root comes from the caller that builds the store. | Test it with the F25 commands. |

## Coverage

| Requirement | Task(s) | Test |
|---|---|---|
| FR-1, FR-2 | T001, T005 | core.revision_store_recovery, workspace_qt.revision_index_rebuild |
| FR-3, FR-9 | T002 | core.revision_store_recovery (crash at each boundary) |
| FR-4, FR-11 | T004 | core.revision_store_lease |
| FR-5, FR-10 | T003 | core.revision_store_recovery |
| FR-6 | T006 | core.revision_lineage_osf |
| FR-7 | T007 | installed reference hashed in every section (no client path yet, U1) |
| FR-8 | T005 | governance.qt_free_core; index in mg_workspace_qt |
| FR-12..FR-14 (amendment 001) | amendment 001 tasks | core.revision_store_recovery |
| SC-1..SC-6 | T002..T007, amendment 001 | see quickstart.md |

Constitution: no conflict. The store is Qt-free and offline. The index is in the Qt layer through Qt Sql with the bundled
SQLite, and nothing is downloaded. Provenance is kept in immutable JSON.

Metrics: 14 functional requirements (11 + amendment 001 FR-12..14), 6 success criteria, 7 tasks plus the amendment's;
coverage 100% by task; ambiguities 0; duplications 0; critical 0.

Next actions: none block recording.

## Convergence (2026-12-18)

`/speckit-converge` found the feature converged; tasks.md is unchanged. It checked FR-1..FR-14, SC-1..SC-6, the plan's
write path, recovery and index decisions, and the Qt-free and offline rules, against 08098016e:
- every refusal code in the contract is defined in src/workspace/revision_store.cpp;
- recovery has the kept, aborted, rolled_back, revalidated_restored and unavailable states;
- the index creates its revisions and failures tables in src/workspace_qt/revision_index.cpp;
- the store source includes no Qt.

The LOW items in the analysis (I1 jobs wording, I2 code location, I3 test rename, U1 FR-7 untestable until F25) are
wording or deferred-surface notes, not unbuilt work. No gap to report.
