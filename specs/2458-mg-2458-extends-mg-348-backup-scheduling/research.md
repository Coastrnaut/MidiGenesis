# Research: MG-2458

- **R1 Rotation guard input**. Decision: express "only the oldest backup still holds the version" through the planner's
  input: the version is removed from the live versions and from the newer backups' version lists, because every later
  backup also holds the earlier versions. Rationale: discarding a branch is out of scope and the planner is pure.
  Alternatives: delete the branch through cleanup; rejected because cleanup only removes rejected candidates.
- **R2 Keep count during ticks**. Decision: ticks use the default keep count (7); the guard check plans with keep count
  2. Rationale: with keep count 2 during ticks, the third tick would rotate the oldest backup out before the guard could
  be observed. Alternatives: keep count 2 during ticks; rejected for that reason.
- **R3 Restore inside the live song**. Decision: restore the version through a DocumentBridge (MG-386), then undo
  (MG-379). Rationale: this is the person's restore path in the studio. Alternatives: write a revision directly;
  rejected because it bypasses the undo path the spec requires.
- **R4 Branch kind**. Decision: a draft branch for "idea". Rationale: the edit branch a person works on before
  promotion. Alternatives: a candidate branch; rejected because candidates are AI proposals, not the person's edits.
- **R5 Registration**. Decision: the shared `mg_qt_tests` runner with a PASS_REGULAR_EXPRESSION on the OK line, like
  MG-2457. Alternatives: a standalone executable; rejected to keep one runner.
