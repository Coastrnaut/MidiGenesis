# Research: MG-4704

## R1. Route promote through commitMerge or copy its checks?

- **Decision**: route through `commitMerge` with a promotion option.
- **Rationale**: one merge commit for every door (Studio 2.0 rule: no competing paths); the CLI and MCP promote already
  use `runMergeAction` → `commitMerge` (`src/workspace/merge_action.cpp:298`, `src/cli/studio/studio_branch.cpp:3`).
- **Alternatives**: copy the semantic hold and rememberMerge into `promoteDraft` — two copies drift (the reported fault).

## R2. Decision kind

- **Decision**: keep Promote. MG-2011's rejected-candidate refusal keys on decision Promote (`service.cpp:681-684`), and
  the decisions panel lists promotions by kind.

## R2a. Rejected draft on a partial promotion

- **Decision (lead decision 2026-12-25)**: the change request names the draft head (`promotedFrom`); the service runs the
  MG-2011 refusal on it in the same save. Alternative: a check in `promoteDraft` before the commit; rejected because a
  rejection stored between the check and the save would be missed (the reason MG-2011 reads in the same save).

## R3. Left-out parts

- **Decision**: partial merge (one parent) as `commitMerge` does for `staged.partial()`, and name every left-out part.
- **Alternatives**: refuse when anything is left out — would block every promotion over a lock; rejected.

## R4. Author storage

- **Decision**: labels in the workspace record (`SessionProposalRecord` is in the workspace layer and cannot use
  `orch::ProposalAuthor`), optional for compatibility (FR-007).
- **Open owner decision**: wording for old records ("author not recorded") instead of today's label.
