# Specification Analysis Report: MG-896 (2026-12-06)

| ID | Category | Severity | Location(s) | Summary | Remediation |
|----|----------|----------|-------------|---------|-------------|
| C1 | Coverage | MEDIUM | spec FR-012, FR-015; tasks | No task verified "never inside a song" and the Qt-free core rule | Applied: T017 names `governance.qt_free_core` and the path check |
| C2 | Coverage | MEDIUM | spec FR-013; tasks T010 | The three location rules had no check | Applied: T010 adds a `path` mode check |
| T1 | Terminology | LOW | tasks T005/T009 | Core codes `ws.consent.*` vs CLI codes `studio.consent.*` | Kept: T009 maps them explicitly (contract names the CLI codes) |

Coverage: FR-001..FR-017 17/17 with at least one task; SC-001..SC-005 5/5 with a named test. Tasks 17, all mapped.
Constitution: no conflict (Qt-free core, offline, privacy, test-first). Critical 0, high 0, medium 2 (applied), low 1.
Checklists: requirements 16/16, security 28/28.
