# Research: MG-4643

**1. What shows that a row was there?**
- Decision: the build record (`provider.audit.build`), written with the row in one transaction since MG-2609.
- Rationale: it exists in every song of today, and both ways of removing rows on purpose (the person's deletion, and
  copies without the exchange records) remove these records too, so an honest song leaves none behind.
- Alternatives: a stored row count or a last number needs a schema change; demanding the numbers 1 to N fails after a
  deletion, because the next row is N+1 on purpose; the highest number present is lowered by the removal itself.

**2. Old rows without a chain value.**
- Decision: without a build record they are no problem, and the status is `unchecked` when no row has a chain value.
- Rationale: rows written before migration 0011 have none (MG-1718, user story 3). "Intact" claims a check that wasn't made.
- Alternatives: "a chain with empty values is broken" accuses every song from before the migration.

**3. Two build records for one number.**
- Decision: `row_missing` at that number instead of `audit_build_damaged`.
- Rationale: after the last row is removed, the next exchange gets its number again; the row then present is valid, and the
  one before it is gone.

**4. A key.**
- Decision: none; the limit is stated in the contract.
- Rationale: a key next to the data protects nothing, and research asked for the limit in words.

Source of the finding: research's reading of 2026-12-25 (JPEND, W.md, MG-4643).
