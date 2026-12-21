# Feature Specification: single-agent arm on the same partition and budget (MG-1275)

**Feature Branch**: `feat/g-album-runs`

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger MG-1275 (PG-52, research method; nearest MG-286). AC-1: the matched-budget comparison can plan a single-agent arm on the
same partition and budget as the multi-agent arm (pass: an offline plan where both arms show the same partition and budget; fail: a
single-agent arm with another partition or budget). AC-2: planned and checked offline on synthetic fixtures; no paid run without owner
approval (fail: an arm that contacts a provider). Research ask RP-331 A folded in: one agent with the same role partition, tools and budget
limits as the role agents; the check shows identical tool lists and limits and one agent.

Terms:

- **Multi-agent arm**: an AI session in which each listed role is its own agent with its own tool list.
- **Partition**: the ordered list of roles the work is split into.
- **Single-agent arm**: one agent that works the same partition part by part, each part with that role's tool list.
- **Budget limits**: steps, provider calls per session, provider calls per role (per part), output tokens per session and tool turns per
  role (per part).

## Clarifications

### Session 2026-12-21

Autonomous run: each answer is the recommended, reversible default.

- Q: Which tool list does each part get? → A: The role's own in-app tool list (the per-role table the role sessions use), in table order;
  the single agent switches to the part's list when it works that part.
- Q: Are the limits compared as totals or per part? → A: Both as given: the session totals (steps, calls, output tokens) and the per-part
  limits (calls per role, tool turns per role) must each be equal.
- Q: Which ranges are valid limits? → A: The session ranges: steps 1-32, calls per session 0-32, calls per role 0-4, output tokens 0-65536,
  tool turns 2-8.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Plan both arms under one budget (Priority: P1)

A researcher plans a roles-versus-single-agent comparison. The plan lists both arms with the same partition, the same tool list per part
and the same limits; the multi-agent arm has one agent per role and the single-agent arm exactly one agent.

**Independent Test**: plan the two arms for a synthetic role list and budget; compare.

**Acceptance Scenarios**:

1. **Given** a role list and budget, **When** the comparison is planned, **Then** both arms show the same partition, the same tool list for
   each part and the same five limits; the multi-agent arm has as many agents as parts and the single-agent arm 1.
2. **Given** the plan, **Then** it says it is offline: 0 provider calls made, no provider named.
3. **Given** an unknown role or an empty role list, **Then** planning is refused with a reason.

---

### User Story 2 - A mismatched arm is refused (Priority: P1)

The check of a plan refuses any single-agent arm whose partition, tool lists or limits differ from the multi-agent arm, and any arm that
names a provider or a call made.

**Acceptance Scenarios**:

1. **Given** a planted plan with a reordered partition, **Then** the check refuses it (`partition_differs`).
2. **Given** a planted plan with another limit, **Then** it is refused (`budget_differs`).
3. **Given** a planted plan with another tool list for a part, **Then** it is refused (`tools_differ`).
4. **Given** a planted single-agent arm with two agents, **Then** it is refused (`agents`).
5. **Given** a planted arm that names a provider or a provider call, **Then** it is refused (`not_offline`).

### Edge Cases

- A partition of one role: both arms have one agent; the plan is still valid and says so.
- A role without tools: its part has an empty tool list in both arms.
- The same role listed twice: refused (a partition lists each role once).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Planning MUST take an ordered role list and the five limits and give the multi-agent arm and the single-agent arm.
- **FR-002**: Both arms MUST carry the same partition, per part the role's tool list, and the same five limits.
- **FR-003**: The multi-agent arm MUST have one agent per part; the single-agent arm MUST have exactly one agent.
- **FR-004**: The plan MUST be offline: no provider named, 0 provider calls; planning never contacts a provider.
- **FR-005**: The check MUST refuse a plan whose arms differ in partition, tool lists or limits, a single-agent arm with more than one
  agent, and any arm that is not offline, each with its own code.
- **FR-006**: Unknown roles, an empty list, a repeated role and limits outside the session limits MUST be refused when planning.

## Success Criteria *(mandatory)*

- **SC-001**: For the synthetic fixtures, both arms match in partition, tools and all 5 limits in 100% of plans.
- **SC-002**: Each of the 5 planted mismatches is refused with its own code.
- **SC-003**: 0 provider calls in the whole check.

## Assumptions

- The limits are the existing session limits of the AI role session; the comparison plans with them and does not run.
- A run of either arm needs owner approval and a separate id; this feature only plans and checks.
