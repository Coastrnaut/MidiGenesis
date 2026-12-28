# Checklist: a tool turn whose answer's record fails (MG-4708 FR-007, SC-005)

**Purpose**: requirement quality for MG-4708's one part (kept-and-budget.md is about the part that moved to MG-4723).
Ticked only by an outside judge.

- [ ] CHK001 Does FR-007 say which read result allows a second write, and that a failed read writes nothing? [Clarity]
- [ ] CHK002 Is "never resent" stated for every outcome, including both writes failing? [Completeness]
- [ ] CHK003 Does the spec say what the person sees when the answer is lost, and that asking again costs again? [Completeness]
- [ ] CHK004 Is it stated where the lost answer's text is shown, with which actions (Copy, Save to file) and for how long? [Completeness]
- [ ] CHK005 Is the failure code named for each case (`toolloop.record`, `toolloop.interrupted` left to the crash seam)? [Clarity]
- [ ] CHK006 Is the counted usage of a lost answer stated? [Completeness]
- [ ] CHK007 Does SC-005 measure something a test checks (at most one answered record, no second send)? [Measurability]
- [ ] CHK008 Does each User Story 3 scenario have Given/When/Then and a named test case? [Testability]
- [ ] CHK009 Does each planted fault name the case it turns red and the plant file? [Traceability]
- [ ] CHK010 Is the title true for what is built? [Consistency]
