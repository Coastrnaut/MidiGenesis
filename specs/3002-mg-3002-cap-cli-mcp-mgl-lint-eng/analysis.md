# Analysis: MG-3002

Run of `/speckit-analyze` on spec.md, plan.md and tasks.md (2026-12-22), against the code on the branch.

## Findings

| ID | Category | Severity | Location | Summary | Fix |
|----|----------|----------|----------|---------|-----|
| C1 | Coverage | MEDIUM | tasks.md, plan.md | resources/mgl/diagnostics.json keeps one message template per code from the census seed `VOICING WIDE` (src/mgl/diagnostic_census.cpp:79); quoting the word as written changes the `mgl.parse.bad_enum` template, so `governance.r6_mgl_diag_registry_fresh` would fail with no task to regenerate it | Added T006 (regenerate with `mg_core_tests r6_mgl_diag_registry_fresh ROOT --write`, record the digest); plan names the file; regex adds `core.r6_mgl_diag_registry` and `governance.r6_mgl_diag_registry_fresh` |
| F1 | Inconsistency | LOW | tasks.md | the new task was first numbered T006a | Renumbered T006-T008; dependencies and MVP line updated |

Checked and clean: the instrument template in diagnostics.json is `unknown instrument '{x}'` (unchanged) and stores no
hint text; no test or fixture pins the three-example hint (only src/mgl/arrangement.cpp:235 has it);
tests/fixtures/mgl/arrangement/cases.json:2 expects the near hint, which stays; the bad_enum fix reads the word without
case (src/mgl/fixits.cpp:576-580, :62-65, semantic.cpp:598-608).

## Coverage

| Requirement | Tasks |
|-------------|-------|
| FR-001 | T004, T002 (far and near cases) |
| FR-002 | T005, T006, T002 (six enum cases) |
| FR-003 | T002 (accepted values from the same lists) |
| FR-004 | T008 (existing tests rerun), T006 (template only) |
| FR-005 | T002, T007 (F1, F2 planted) |
| SC-001 | T002 |
| SC-002 | T007 |

Constitution: no conflict (Qt-free mg_core test, offline, no grammar, prompt or metric change).

Metrics: 5 FR, 2 SC, 8 tasks, coverage 100%, ambiguities 0, duplicates 0, critical 0.

Open after fixes: 0.
