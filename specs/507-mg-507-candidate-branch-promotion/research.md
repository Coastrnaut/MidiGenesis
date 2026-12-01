# Research: MG-507 Candidate branch promotion

Full note: docs/round3/research/mg-507-candidate-branch-promotion.md (source S900).

- **Decision**: reuse `WorkspaceService::promoteCandidate` for the save. **Rationale**: it already writes branch, name,
  decision and record in one transaction with every refusal; MG-507 must not reimplement promotion. **Alternatives**:
  createBranch + nameVersion (not atomic).
- **Decision**: a selection is a version id or a candidate record hash. **Rationale**: the comparison (MG-497 browser)
  may show either; records carry task and base version. **Alternatives**: version only (loses record provenance).
- **Decision**: suggested name "<role> alternative[ N]". **Rationale**: Git refuses existing names without force (S900);
  a free suggestion avoids a refusal on the primary path. **Alternatives**: timestamp names (hard to read).
- **Decision**: origin derived from `candidate.promoted` plus the MG-363 record, re-verified on read. **Rationale**:
  durable, written in the same transaction; no migration. **Alternatives**: encode origin in the branch name (not
  verifiable).
