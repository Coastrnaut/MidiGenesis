# Analyze report: MG-1018

Run through /speckit-analyze after /speckit-tasks (2026-12-09). Artifacts: spec.md, plan.md, tasks.md, data-model.md,
contracts/resources-manifest.md, constitution 2.3.0.

| ID | Category | Severity | Location | Summary | Disposition |
|---|---|---|---|---|---|
| E1 | Coverage | MEDIUM | spec SC-002 vs FR-003 | FR-003 refuses bad id and unknown kind, but SC-002 and T010 planted only 9 cases | Fixed: SC-002, T010, plan and quickstart now name 11 refusals |
| F1 | Inconsistency | LOW | spec US1 scenario 3 vs Edge Cases | "no copy remains" while generated views (ia-catalogue.md, design-system.md) stay in docs | Accepted: the views are generated documents, not resource copies; Edge Cases states it |
| U1 | Underspecification | MEDIUM | tasks T018 | Moving files may break Markdown links checked by docs checks | Fixed: T018 repoints only a link a docs check reports, no other docs edit |
| U2 | Underspecification | LOW | plan Testing | the build-record CTest name is assumed | Accepted: T013 registers the new case beside r_docinput under the existing name |
| D1 | Constitution | none | plan Constitution Check | Qt-free core, Windows byte identity (CRLF-folded digest, embedded working-copy bytes), C++/CMake tooling, offline | No issue |

Coverage: FR-001 T002/T018; FR-002 T003; FR-003 T004/T010; FR-004 T005/T009; FR-005 T004; FR-006 T012/T013;
FR-007 T006/T007/T008; FR-008 T014/T015; FR-009 T016; FR-010 T018. SC-001 T009; SC-002 T010; SC-003 T018;
SC-004 T016; SC-005 T013. Every task maps to a requirement.

Metrics: 10 FR, 5 SC, 18 tasks, coverage 100%, ambiguities 0 open, duplications 0, critical 0.

Next: proceed to /speckit-implement.
