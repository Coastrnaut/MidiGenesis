# Analysis: MG-1299

| ID | Category | Severity | Location | Summary | Fix |
|----|----------|----------|----------|---------|-----|
| C1 | Coverage | MEDIUM | FR-009 | budget and audit per retry are done by the host; no task showed how the core keeps the host on the same path | T008 asserts the retry's `RevisionDispatch` matches the first send's fields; plan verification note names the GUI split as the host-side proof |
| C2 | Coverage | LOW | spec Edge Cases (length stop with text) | no task covered the "some answer text" edge case | added to T006 |
| N1 | Note | LOW | plan R5 / T009 | the core cannot tell a click from code, so the plant is caught by the independent counter, not refused by the core | stated in research R1/R5; consistent with "zero sends until click" counted independently |

Coverage: 9 FR, 5 SC, 12 tasks; every FR and SC has at least one task (100%). Constitution: clean (Qt-free core, no
automatic resend, consent per retry, record before send, redacted reason, old records unchanged). Critical: 0. After
the fixes: 0 open findings.
