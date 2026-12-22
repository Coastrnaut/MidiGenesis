# Feature Specification: MG-3493 Repair refused for a role without permission

**Feature Branch**: `feat/spec-ahead-4` (spec directory `3493-mg-3493-repair-role-refusal`)

**Created**: 2026-12-22

**Status**: Draft (spec-ahead: specify..analyze only)

**Input**: User description: "MG-3493 Repair role refusal (after MG-1057). AC-1: a role without permission to repair
gets a code that differs from repair.locked and repair.outside_scope; the song is unchanged. AC-2: a permitted role
with the same request is not refused for that reason. Nothing lets a role reach repair today; this is needed as soon as
one can."

**Builds on**: MG-1057 (repair of a finding refused inside protected scope, pass: codes repair.locked and
repair.outside_scope). Source CX012-0043.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A role that may not change music cannot repair it (Priority: P1)

An AI role whose job is only to analyse or critique (it proposes no changes) asks to repair a finding. The repair is
refused with its own code that says the role has no permission to repair, distinct from the lock and scope refusals, so
the person and the log can tell "not allowed to ask" from "asked for something protected". The song is not touched.

**Why this priority**: Without its own code, a permission problem would be reported as a lock or scope problem.

**Independent Test**: Request a repair that would succeed for a permitted requester, as a role without permission; the
code is the permission code, not repair.locked or repair.outside_scope, and the song's hash is unchanged. Planted: a
check that lets every role through must fail.

**Acceptance Scenarios**:

1. **Given** a role without repair permission and a repairable finding, **When** it requests the repair, **Then** it is
   refused with the permission code and the song's hash is unchanged.
2. **Given** a role without permission and a finding inside a locked note, **When** it requests the repair, **Then**
   the permission code is given (permission is checked before locks and scope).

---

### User Story 2 - A permitted role is not refused for that reason (Priority: P1)

A role that proposes changes asks for the same repair and gets the same result the person would: repaired, or refused
only for lock or scope reasons.

**Why this priority**: The new check must not block allowed work.

**Independent Test**: The same requests as a permitted role give the same result as the person's request (repaired;
or repair.locked / repair.outside_scope for the protected cases). Planted: a check that refuses every role must fail.

**Acceptance Scenarios**:

1. **Given** a permitted role and a repairable finding, **When** it requests the repair, **Then** the result equals the
   person's result (status, code, repaired hash).
2. **Given** a permitted role and a finding inside a locked note, **When** it requests the repair, **Then** it gets
   repair.locked, as the person would.

### Edge Cases

- A request with no role named is the person's: allowed, as today (old route unchanged).
- A role id that is not one of the known roles: refused with the permission code.
- The repaired copy is never committed by this check; committing stays the caller's choice.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A repair request MUST name who asks: the person, or a role.
- **FR-002**: A role without permission to repair MUST be refused with the code `repair.not_permitted`, before any copy
  of the song is made and before the lock and scope checks; the song MUST be unchanged.
- **FR-003**: A role has permission to repair exactly when it is a known role that proposes changes; the person always
  has permission.
- **FR-004**: A permitted requester's result MUST equal the person's result for the same song and finding.
- **FR-005**: Requests that name no requester MUST behave exactly as before this feature.
- **FR-006**: Each acceptance test MUST include a planted case it rejects (an open check; a closed check). Tests run
  offline on in-memory songs.

### Key Entities

- **Requester**: the person, or a role id.
- **Repair permission**: allowed or not, decided from the requester.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of requests from roles without permission get `repair.not_permitted` and leave the song hash
  unchanged.
- **SC-002**: 100% of requests from permitted roles give the person's result.
- **SC-003**: 0 changes to the results of requests that name no requester.

## Assumptions

- The permission rule uses the existing role contracts (each says whether it proposes changes). When a role-to-repair
  path (MCP tool or studio action) is built later, it passes the role here.

## Notes

- Size: about 1.5 h, Qt-free core only.
