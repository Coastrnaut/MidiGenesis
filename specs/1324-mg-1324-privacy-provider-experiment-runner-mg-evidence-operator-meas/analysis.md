# Analysis: MG-1324 (speckit-analyze, 2026-12-22)

| ID | Category | Severity | Location | Summary | Fix applied |
|----|----------|----------|----------|---------|-------------|
| U1 | Underspecification | MEDIUM | tasks.md T009 | The stored-zip fixture source was left open ("bundle code or a checked-in fixture"); a committed fixture holding a key-like string could trip repository secret scanning | T009 fixes it: checked-in stored.zip holds only a request id and a path; key-like values are assembled at run time; the compressed zip is made at run time |
| I1 | Inconsistency | LOW | plan.md, tasks.md T011 | Documentation named docs/cli/README.md, which does not document mg_evidence | Plan and T011 now name the command's --help summary and usage (cli.h Command) |
| S1 | Style | LOW | spec.md FR-009/FR-010 | FR-010 came before FR-009 | Reordered |

Coverage: FR-001 T003/T006; FR-002 T002/T004; FR-003..FR-005 T004; FR-006 T005; FR-007 T005/T007; FR-008 T003 (read-only,
proven by T009 hashes); FR-009 T005; FR-010 T007/T008; SC-001..SC-004 T009; SC-005 T012. 10/10 requirements covered.

Constitution: no conflict (Qt-free, offline, C++ tooling, privacy-preserving report). No CRITICAL or HIGH findings.
Operator boundary checked: no task touches MidiGenesis-out. Shared files (commands.cpp, tools/evidence/CMakeLists.txt,
tests/evidence/CMakeLists.txt) are append-only; no sibling spec on disk (MG-1350 plan read) names `record-scan`,
`record_scan.cpp` or the cap_0038 test.
