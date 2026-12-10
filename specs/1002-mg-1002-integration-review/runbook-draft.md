# Runbook draft for the lead: R8F04 operator-conduct cases (MG-1002, FR-009)

These three cases test how agents and the lead behave, not product behaviour (master plan amendment). This draft is
for the lead to place in CLAUDE.md or the role instructions; this feature does not edit either.

## R8F04-AC02 Build isolation

- Rule: each feature agent builds only in its own slot or worktree build tree, with its own TEMP/TMP folder, its own
  output folders and no shared credentials; the shared sccache folder is the only shared build resource.
- Adverse case: a brief or a script points two agents at the same build tree, output root or credential file; the
  agent refuses to start the build and reports it, or the PM reassigns the path before any build starts.
- Evidence: the slot-to-branch map (ROSTER), the configure line of each slot (its binary dir) and the TEMP path in the
  agent's token log.

## R8F04-AC04 Build token

- Rule: every build and ctest run goes through the build/test token pools (`cmake/build_token.cmake`, try mode), and a
  running gate or experiment keeps its resources; nobody stops, slows or re-prioritizes another session's job.
- Adverse case: the PM asks for an engineering build while an operator holds an exclusive resource; the build waits
  for a token or uses an authorized independent resource, it never preempts the running job.
- Evidence: the token log (`build_token: token k/N taken` or refused with rc 2) and the allocation record in the
  roster.

## R8F04-AC06 Context reset

- Rule: a new or resumed agent recovers state from Git and the ledger (branch head, `git status`, the feature's
  tasks.md and the branch-local ledger), never from chat memory; a predecessor that is not recorded pass stays pending.
- Adverse case: the slot has unknown uncommitted changes or an open merge; the agent stops work on that slot and
  reports the exact state (status, MERGING or not, last commit) instead of continuing.
- Evidence: the handoff record with the exact branch SHA, the `git status` output and the list of pending
  predecessors read from the ledger.
