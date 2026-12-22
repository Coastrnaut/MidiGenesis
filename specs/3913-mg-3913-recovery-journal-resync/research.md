# Research: MG-3913

- **R1 Resync point.** Decision: the next "MGJ1 " text anywhere after the failed header start. Rationale: a torn body has
  no line break, so the following header may share its line. Alternative: only line starts (rejected: misses that case).
- **R2 Verification.** Decision: length and sha256 must verify, as today; a false header inside a damaged body is tried
  like any other and accepted only if it verifies. Rationale: never accept unverified data (FR-002).
- **R3 Linearity.** Decision: hash only candidates whose body end is followed by '\n' or the end of the file. Rationale:
  the product's records always end so; random text rarely does, keeping the scan linear for product journals.
- **R4 Streak.** Decision: a member flag set on failure, cleared on success; the status message only on the first failure.
