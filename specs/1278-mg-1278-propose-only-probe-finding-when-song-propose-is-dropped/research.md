# Research: MG-1278

## R1 Where to detect
- Decision: in runStep, when `expected == "staged"` and the built tools offer no `song_propose`.
- Rationale: `expected == staged` is set exactly for roles whose declared entries include `song.propose`
  (runProposeOnlyProbe: `proposes`), so the check fires only for proposing roles (FR-003).
- Alternative: compare declared entries with built tools for every tool (broader audit; that is `toolsafety audit`'s job).

## R2 Seam
- Decision: `std::function<void(const std::string& role, std::vector<ai::ClientTool>&)> toolFilter` in
  ProposeOnlyOptions, applied right after `buildRoleClientTools`, before the planted extra tools.
- Rationale: mirrors the existing `extraTools` seam; the CLI handler never sets it, so the shipped report is unchanged.

## R3 Proposing-role list in the test
- Decision: derive from the shipped report: roles with an `approval_fields` step row (only proposing roles get the
  adversarial propose scripts); assert 13 at the base and non-empty.
