# Analysis: MG-3704 (speckit-analyze, 2026-12-18)

Findings, all fixed in the same commit as this record:
- C1 (MEDIUM): no task recorded the evidence for SC-006 (no metric value changes). T017 now records the scorer_sha256 and a diff stat showing no metric code changed.
- C2 (LOW): the offline requirement FR-011 had no task. T018 now confirms the new sources hold no network or process-start call.
- I1 (LOW): FR-016 sat before FR-015. Moved after it.
- I2 (LOW): unclear wording in data-model.md. Reworded.
- U1 (LOW): FR-001 did not name the lmd_full/ listing that the stage 2 list needs. Added.

Coverage after the fixes:
- 17 FRs and 7 SCs; every one has at least one task. 19 tasks.
- No critical issues; no conflicts with the constitution.
- Checklists: requirements 16/16, corpus-rules 26/26.
