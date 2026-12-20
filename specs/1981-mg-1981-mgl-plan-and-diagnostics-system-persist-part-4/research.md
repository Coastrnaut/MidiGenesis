# Research: Plan instrument name follows a program change (MG-1981)

## R1 Where the rewrite happens

- Decision: in the `adjust_track` operation of the MGL transaction.
- Rationale: every proposal that changes a program (orchestrator candidates, MCP and CLI patches) goes through it; it is
  already all-or-nothing and undoable.
- Alternatives: in the orchestrator proposal only (rejected: other proposers would still leave stale names).

## R2 Which instrument

- Decision: `theory::instrumentForTrack(compiled role, program)` when its source is Program (catalogue plus the MG-3712
  GM guitar and bass entries); otherwise no INSTRUMENT.
- Rationale: it is the lookup the review (`resolveInstrument`) and the range gate already use, so the name written is the
  one the review would pick.
- Alternatives: the GM program name from export (rejected: not an MGL instrument catalogue name, would not validate).

## R3 Keeping the role when the name is removed

- Decision: when INSTRUMENT is removed and the track has no ROLE, write `roleName(role)` as ROLE.
- Rationale: the compiler derives the role from INSTRUMENT when ROLE is missing; removing it would change the role.
