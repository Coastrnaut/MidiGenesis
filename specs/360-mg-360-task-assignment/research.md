# Research: MG-360 Task assignment

## Versioned assignment events, mirrored on the task row

**Decision**: Every assignment change is stored as a versioned, append-only event. The task row keeps a copy of the current assignment.

**Rationale**: The event history makes each version attributable (who, when and why) without adding a table. The task row keeps the MG-319 columns (role, provider_profile, base_revision, seed) as the queryable current values. Both writes happen in one transaction, so they cannot disagree.

**Alternatives considered**:
- A new `task_assignments` table. Rejected for now, as in MG-359, because it would leave a gap in the migration numbering.

## Only the user or the system may reassign

**Decision**: Agents cannot reassign tasks.

**Rationale**: autocreator.md section 6 says the musician picks the provider for each role and each task, and that routing is resolved by the caller (MG-484). Letting an agent reassign itself would sidestep consent and budget.

## A provider profile is only an id, never a credential

**Decision**: The assignment stores the opaque `pp_` profile id and nothing else about the provider.

**Rationale**: MG-483 profiles are derived ids. Constitution VII and section 5 say to "store opaque provider profile IDs, never credentials". Checking the format refuses anything shaped like a key.

## Reassignment never touches the score

**Decision**: Reassigning a task writes no revision and never calls the workspace service's commit path.

**Rationale**: The acceptance criterion says "reassignable without changing approved score". Because reassignment never writes a revision, it cannot change music.

## Sources

None. This is an internal persistence contract.
