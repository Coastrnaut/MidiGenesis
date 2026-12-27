# Research: MG-2518 handoff launch and provenance

## R1 - Where the launching path lives

- **Decision**: a new Qt-free `launchAssignedTask` in orchestration that owns route, refusals, consent recheck and
  provenance stamping; the role's actual work is a caller function.
- **Rationale**: the only "start on assigned route" logic today is the MG-1289 test runner; the studio picks its
  provider from its own settings (composer_session.cpp:297-311), so nothing ties a result to the assignment.
- **Alternatives**: extend `ResumeRouter` (rejected: it is documented as never sending); put the logic in the GUI
  (rejected: untestable without Qt, and the CLI/tests would keep private runners).

## R2 - Approval storage

- **Decision**: one append-only session event `orch.handoff.applied` after the switches.
- **Rationale**: the assignment history (MG-360) already records each switch; the approval groups them as one person's
  decision with an exact scope. Events need no migration and old workspaces simply have none.
- **Alternatives**: a new table (rejected: migration for an append-only record); one event per task (rejected: loses
  the "one decision" scope).

## R3 - Scope fingerprint

- **Decision**: SHA-256 of canonical JSON (sorted keys, `Json::dump`) of the scope; approval id and time excluded.
- **Rationale**: two records with the same scope compare equal; the provenance carries a short, checkable reference.

## R4 - Excluding the stale route

- **Decision**: provenance profile comes only from the current assignment the launch used; the stamp holds approval
  id, version and hash, never the previous profile; the provider handed to the role work is only the resolved one.
- **Rationale**: the role work cannot reach the old provider, and the record cannot name it.
- **Alternatives**: record `from_profile` in provenance (rejected: AC-2 says exclude the stale route).

## R5 - Compatibility

- **Decision**: `provenance.handoff` written only when set (as `servedModel`, MG-3798); tasks without an approval
  launch on their assignment with no stamp.
- **Rationale**: candidate record hashes of existing records stay valid; MG-461-era sessions keep working.

## Plan redo (2026-12-22, slot 1)
- Decision: keep every earlier decision; correct the stale line references and make `HandoffStamp` the last member of
  `CandidateProvenance` (positional initialisers in five places would otherwise change meaning).
- Rationale: the code moved under the spec (MG-3798 `servedModel`, the MG-2529/MG-2725 budget rows) but nothing in it
  contradicts the design.
- Alternatives: a separate provenance side record (rejected: two places to read; MG-3798 already extends the record the
  same optional way).

