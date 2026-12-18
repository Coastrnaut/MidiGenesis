# Quickstart: MG-3534 validation

1. Read the new section of docs/lab/engineering/backlog.md: 13 rows, P3 and P7 with a look-again condition.
2. Every test name in the section is registered: extract `governance.*` names from the section and look each up in
   `ctest --preset agent-ninja-release -N`.
3. Docs checks through the test token: `ctest -R "^docs\.jargon_check(_negative|_selftest)?$"` passes. The docs
   count's live CTest test is not registered in this tree, so FR-007 is shown by `git diff --stat`: no new tracked
   file outside the spec folder.
4. The "Unallocated and held items" table has the fuzz-recheck row.

## Result

Run 2026-12-18 on feat/mg-3532-3535:

- docs/lab/engineering/backlog.md: new section "Gate-time proposals P3 and P7 and their process asks (MG-3534)" with
  13 rows (P3 and P7 not adopted, each with reason and look-again condition; 11 asks: 3 done, 6 record only,
  1 not carried, 1 open), and the fuzz-recheck row in "Unallocated and held items".
- Test names in the section: governance.gate_core_step_dropped_list, governance.gate_core_step_dropped_list_selftest,
  governance.gate_waiver, governance.owner_scripts and governance.r8_no_python_selftest are registered;
  governance.coverage_index_counts and governance.no_round_wording are not, and the section names them only as
  retired by phase 2 D3.
- docs.jargon_check, _negative and _selftest: 3/3 passed (build/t3534.log).
- `git diff --stat`: docs/lab/engineering/backlog.md only (27 lines added); no new tracked file outside the spec folder.
