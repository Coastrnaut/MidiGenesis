# Convergence: MG-2940

Checked FR-001..FR-010, SC-001..SC-004, the three user stories, the plan's touch-points
(tools/evidence/reproduce_label.cpp/.h, record-schemas.json, free-text-fields.tsv, the planted case table and driver)
and the constitution (offline, Qt-free core untouched, no CHART/metric/song change).

| ID | Gap Type | Severity | Source | Evidence | Remaining Work |
|----|----------|----------|--------|----------|----------------|
| F1 | partial | LOW | FR-004 | the model_version refusal exists in reproduce_label.cpp but no planted case covers it (v2-no-engine and v2-no-seed do) | T019: add v2-no-model |

Outcome: tasks_appended (1 task, Phase 7). T019 done (40 cases, 2 runs each, all ok); a second pass finds no gap: converged.

Open point (outside this feature): AC-2, the three-track reproduction audit run on real WSL and macOS legs of the
candidate, needs those machines; proposed as a split.
