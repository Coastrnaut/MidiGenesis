# Analysis: MG-2376 (speckit-analyze, 2026-12-22)

| ID | Category | Severity | Location | Summary | Resolution |
|----|----------|----------|----------|---------|------------|
| C1 | Coverage | MEDIUM | spec FR-011, tasks T014 | "no registry row, no value change" had no task that checks it | T014 now runs `core.metric_baseline` (registry and generated catalog unchanged); T012 compares the values |
| U1 | Underspecification | LOW | tasks T013 | "form contract note of specs/214 readers" named no file | T013 names docs/cli/README.md "## Adherence" and the form_specialist.h header; the gated specs/214 folder is never edited |

Coverage: FR-001 T005; FR-002/003 T004, T006; FR-004 T006, T007; FR-005..008 T008-T010; FR-009 T011-T012; FR-010 T014;
FR-011 T012, T014; FR-012 T001 (inline fixtures, no provider); SC-001 T007; SC-002 T010; SC-003 T012; SC-004 T014;
SC-005 T007. Requirements 17 (12 FR + 5 SC), tasks 14, coverage 100%, ambiguities 0 open, duplicates 0, critical 0.
Constitution: no conflict (Qt-free core, offline, deterministic, planted faults per AC).
