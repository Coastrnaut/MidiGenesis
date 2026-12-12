# Preflight (MG-1186)

- `mg_ledger registration-paths` (25 paths): none of the 22 old paths is listed. No allow-list row and no tracked
  `*frozen.json` names any of them. Live readers (`git grep -F`, specs/, .autonomy/ and dated records excluded):
  tests/CMakeLists.txt (21 includes), tests/governance/CMakeLists.txt (1 include), comments in
  tests/repo_check/batches/r6-273.cmake and r6-282.cmake. Research-owned docs/lab notes that name the old paths
  (eng-support, round6 records, cleanup-2026-12 inventories) are records and stay; the path map resolves them.
- MG-1033 follow-up: tests/ux_design_checks.cmake and tests/reconciliation_notes.cmake hold only comments (their
  checks moved to tests/repo_check/batches); they can be folded into their batch files.
- Note for the lead: tests/CMakeLists.txt and tests/governance/CMakeLists.txt are also edited by slot-3 (MG-1199/1200);
  this change is include paths and the comments next to them (lines 155-228 and 416), nothing else.
