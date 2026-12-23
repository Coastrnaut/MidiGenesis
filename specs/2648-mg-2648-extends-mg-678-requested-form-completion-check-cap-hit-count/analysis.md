# Analysis: MG-2648

| ID | Category | Severity | Location | Summary | Fix |
|----|----------|----------|----------|---------|-----|
| I1 | Inconsistency | MEDIUM | spec FR-004 / User Story 1 §4 vs data-model, T004 | the late-cancel count is "reported" in the spec, but JSON carries it only when bounds are given | FR-004 states the count is in the result and in JSON only with bounds, keeping the MG-678 JSON unchanged (fixed) |
| U1 | Underspecification | LOW | T013 | honesty entry was conditional ("if required") although the program passes on PASS_REGULAR_EXPRESSION | T013 now requires the reviewed entry and the test-honesty check (fixed) |
| C1 | Coverage | LOW | SC-006 | regression of the three MG-678 tests rests on the unchanged six-argument function | T004 keeps the forwarding overload and T014 runs the three tests in the regex; no change |

Coverage: 10 FR, 6 SC, 14 tasks; every FR and SC has at least one task (100%). Constitution: clean (Qt-free core, no
send, retry rule unchanged, honest scope statement, labels and numbers only). Critical: 0. After the fixes: 0 open
findings.
