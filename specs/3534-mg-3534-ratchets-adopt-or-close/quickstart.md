# Quickstart: MG-3534 validation

1. Read the new section of docs/lab/engineering/backlog.md: 13 rows, P3 and P7 with a look-again condition.
2. Every test name in the section is registered: extract `governance.*` names from the section and look each up in
   `ctest --preset agent-ninja-release -N`.
3. Docs checks through the test token: `ctest -R "^docs\.jargon_check(_negative|_selftest)?$"` passes. The docs
   count's live CTest test is not registered in this tree, so FR-007 is shown by `git diff --stat`: no new tracked
   file outside the spec folder.
4. The "Unallocated and held items" table has the fuzz-recheck row.

## Result

(filled in after implement)
