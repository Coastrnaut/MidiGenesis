# Research: MG-3493

## R1 Permission source
- Decision: `RoleProfile::proposesChanges` from the 20 builtin role contracts (MG-218), read through findRoleProfile.
- Rationale: single source; a role that proposes no changes must not change music by repair. Reversible lead default
  (conservative).
- Alternatives: a new per-role permission table (rejected: a second list to keep in step); the per-role MCP tool subset
  (rejected: repair is not an MCP tool today).

## R2 Order
- Decision: permission before every other check, so no copy is built and the code cannot hide behind locks.

## R3 Compatibility
- Decision: keep the two-argument function as the person's request; RepairRequester default = person.
