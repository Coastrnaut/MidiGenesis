# Tasks: The metric catalogue names the melody it measures (MG-2067)

**Input**: [spec.md](spec.md), [plan.md](plan.md). Boxes are open for the independent reader; the log is that of the first
gate that holds this commit.

## User Story 1

- [ ] T001 [US1] Check with planted old source in every entry that names the new one (FR-001 to FR-003): `metricScope` in `tests/docs/reference_statements/reference_statements_check.cpp`. Test `docs.metric_scope_text`.
- [ ] T002 [US1] The seven texts: `src/analysis/metric_development.cpp`, `metric_expressive.cpp`, `metric_form.cpp`.
- [ ] T003 [US1] Exported file, catalogue and seven cards (FR-004): `docs/metrics/metric-registry.json`, `tests/resources/generated/`. Existing drift tests.

## Dependencies

T003 after T002.
