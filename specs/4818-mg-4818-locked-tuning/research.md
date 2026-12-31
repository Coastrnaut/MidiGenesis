# Research: MG-4818

- **Where to compare.** Decision: `orch::lockViolations`. Rationale: `checkLocksBeforeSaving`, the song folder's rule, the merge
  (per setting and at the end), approvals and the agents all ask it. Alternative: a refusal in the compiler only; a merge and a
  whole-song commit (`change.commit`, R284) would stay open.
- **What to compare.** Decision: the twelve shifts, not the name; no record means twelve zeros; an unreadable record is compared
  as text. A key change in a tuned song changes the stored shifts (R284: up to 21 cents), so ruling 295 needs no second rule,
  only the words. Alternative: compare only the pitch classes that are locked; rejected in the clarification.
- **Kept tuning.** Decision: copy the base's text. It is stored per pitch class, not per degree, so another KEY in the plan
  leaves the locked notes where they were. Alternative: write a `TUNING` line into the plan; that changes the person's plan.
- **Reading the export.** `applyTuning` uses bends, and for notes without a free channel a MIDI Tuning Standard message
  (MG-3916). The test reads both. Channels may move between runs, so sounding pitch is compared and not bytes.
- **Region locks and `studio plan apply` (MG-4841).** In the build that R284 used, `mgl::compositionHasLocks` did not see region
  locks, so the plan was compiled without the song under it and lost them. MG-3933 (82d36e8375, 2026-12-22) corrected this
  before this branch's base. The test here keeps it so.
