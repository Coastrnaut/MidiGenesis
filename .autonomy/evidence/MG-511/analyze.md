# /speckit-analyze MG-511 (2026-12-01)

| ID | Category | Severity | Location | Summary | Recommendation |
|---|---|---|---|---|---|
| F1 | Inconsistency | MEDIUM | spec FR-001 lists MG-499/501 as merged; plan does not exercise them | Side-by-side roll and loop region are GUI/transport features | Clarifications state they are covered by their own tests; divergence doc lists it |
| C1 | Coverage | LOW | spec Edge Case "export after reopen" | Covered in T007 (export manifest identities after reopen) | none |
| D1 | Constitution | LOW | no Debug build in worktree | Owner speed rule | Documented |

Coverage: FR-001 -> T006; FR-002 -> T006 (main changes once); FR-003..FR-006 -> T005/T007; FR-007 -> T008; SC-001..SC-003 ->
T003/T006/T007. 9 tasks, coverage 100%, 0 critical, 0 high. Proceed.
