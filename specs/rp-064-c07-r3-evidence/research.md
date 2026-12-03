# Research: Evidence C07-R3

- **Decision**: Rewrite the `note` as: original rationale kept ("literature concerns concurrency locks; MidiGenesis
  locks are authorization-style policy locks") plus a dated revision-3 clause: Gray et al. 1976, Ellis and Gibbs, and
  Greenberg and Marwood are indirect (analogy); MOODS and SeraEdit are direct (unit protection in score editors, per
  role or per patch, not persistent user-set locks).
  **Rationale**: removes the contradiction with the 2 direct labels while keeping history.
  **Alternatives**: delete the old sentence (rejected: loses the record); leave it (rejected: contradiction).
- **Decision**: The current argument note (lead pass after round 2) already names MOODS p. 232 as cost and the 34/110
  as the whole pipeline's cost; verify each of its sentences against counted links and keep it if compliant.
  **Rationale**: avoid churn on reviewed text. **Alternatives**: rewrite (rejected: no defect found at planning).
- **Decision**: Optional persistent-lock search is skipped unless budget remains after RP-062/RP-063; the three
  2026-12-03 collaborative-notation queries already in the log cover the question.
  **Rationale**: P3 story; 5 counted links. **Alternatives**: mandatory search (rejected: no gap in the count).
- **Decision**: Report the `cs542-20Spr`/`cs542-20spr` work-key case mismatch to the lead; do not rename.
  **Rationale**: the matrix is the lead's file (`tools/integrate.py`). **Alternatives**: rename the JSON key (rejected).
