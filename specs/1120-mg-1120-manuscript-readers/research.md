# Research: MG-1120

## R1 Input before the rewrite
- Decision: appendix-free fixture copy of the base manuscript, then the real rewritten file.
- Rationale: lets the readers be proven before MG-1121 lands, without editing research text.
- Alternatives: wait for MG-1121 (rejected: D6 must land before the merge it unblocks).

## R2 Marker check home
- Decision: `mg_repo_check manuscript-markers`.
- Rationale: C++-first tooling; repo_check already hosts docs checks (docs-count).

## R3 Anchor
- Decision: keep `## 5. Results` as the drift anchor (DRF-026).
- Rationale: the main text keeps section 5; a renamed heading follows by wording note.
