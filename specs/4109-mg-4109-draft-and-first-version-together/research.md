# Research: MG-4109

## R1 Where to make it atomic
- Decision: a service operation that writes branch and first version in one transaction (`commitOnNewBranch`).
- Rationale: the store already guarantees all-or-nothing per transaction (store.h:5, :535); `writeCommit` already runs inside
  a caller's transaction (commitSequence); `branchAt` only needs its writes split from its commit.
- Alternatives: (a) mirror every commit check before the branch (the identity lock keys, section places): catches AC-1 but
  not AC-2 (store failure) or a failed id, and drifts when the commit's checks change; (b) delete the branch after a refusal:
  leaves a "branch created" and a removal in the history (AC-1 counts records) and can itself fail.

## R2 The planted old order
- Decision: the core and Qt checks run the old two-step order (createBranch, then commit) on the same refused or failing
  candidate and assert that it leaves one more branch and one more record (core) or that a second reader sees an empty
  branch between the two steps (Qt).

## R3 Second program
- Decision: a second `SqliteWorkspaceStore::open` of the same song file (its own connection), as the clarification says.
