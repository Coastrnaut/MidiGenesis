# Feature Specification: Per-role output budget with planned and granted allowances

**Feature Branch**: `feat/r7-g135-roles` (group R7-G135, slot 3)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-2980 (capability budget-cost, per-role-output-budget; full review bundle CX012-0039). AC-1: "each role
shows planned and granted allowance; skipped roles give reason; oracle: pass when 'each role shows planned and granted
allowance; skipped roles give reason' holds; planted run where it does not (test must reject)".

Terms used here:
- **Session output limit**: the most output a session's role calls may produce together, in output tokens.
- **Planned allowance**: the output a role asks for (its plan); **minimum**: the least output with which the role is
  still worth running.
- **Granted allowance**: the output the plan gives the role; a request of that role may not ask for more.
- **Rest**: the session output limit less the allowances already granted to earlier roles in plan order.

## Clarifications

### Session 2026-12-22

Autonomous run (owner's standing rule: routine reversible choices take the recommended default; recorded here).

- Q: Does a reply that failed, was cancelled or used less than asked give its reservation back? → A: No: the reserved
  allowance stays spent (the conservative rule), so the remaining grant never grows.
- Q: What codes do refused sends carry? → A: `budget.role_output_over_grant` (asks more than the role's grant),
  `budget.role_output_exhausted` (within the grant but over what remains), `budget.role_output_skipped`,
  `budget.role_output_unknown_role` (unknown or empty label) and `budget.role_output_bad_request` (asks for 0 or less).
- Q: What exactly does a card line say? → A: "<role>: planned <p>, granted <g> (<status>)" for a full grant and
  "<role>: planned <p>, granted <g> (<status>: <reason>)" otherwise.
- Q: May several role workers share one guard at once? → A: Yes: the guard is safe to share between threads; each
  reservation is checked and recorded as one step.
- Q: Is the plan recomputed when a role finishes early? → A: No: the plan is made once before any send; unused grant
  is not moved to other roles in this feature.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Each role shows planned and granted allowance (Priority: P1)

Before an AI session runs, the musician sees, for every role, what it planned to use and what it was granted, so a
shortened or missing part is never a surprise.

**Why this priority**: The acceptance asks for exactly this view; without it a limited session silently cuts roles.

**Independent Test**: A planted plan of four roles under a limit is granted; every role shows planned and granted
values and a status.

**Acceptance Scenarios**:

1. **Given** a limit of 1000 and roles planning 400, 300 and 200, **When** the plan is made, **Then** each is granted
   its planned allowance with status granted, and the rest is 100.
2. **Given** a limit of 600 and roles planning 400 then 300 (minimum 150), **When** planned, **Then** the second role is
   granted 200 with status reduced and reason `reduced_to_rest`.
3. **Given** each role's line on the card, **When** shown, **Then** it reads "<role>: planned <p>, granted <g>
   (<status>)", with ": <reason>" after the status for a reduced or skipped role.

---

### User Story 2 - Skipped roles give a reason (Priority: P1)

When a role gets nothing, the plan says why.

**Independent Test**: Planted plans with a disabled role and a role whose minimum exceeds the rest.

**Acceptance Scenarios**:

1. **Given** a role turned off, **When** planned, **Then** it is skipped, granted 0, reason `disabled`, and grants no
   output from the rest.
2. **Given** a rest of 100 and a role with minimum 150, **When** planned, **Then** it is skipped, granted 0, reason
   `budget_exhausted`; a later role that fits the rest is still granted.
3. **Given** a planned allowance of 0 or less, or a limit of 0 or less, **When** planned, **Then** the plan is refused
   with a named error (never a silent skip).

---

### User Story 3 - No send above a role's grant (Priority: P1)

A role's request is checked and reserved before it is sent; a request over the grant, from a skipped or unknown role,
or beyond the role's remaining grant is refused and nothing is sent.

**Independent Test**: A counting mock provider behind the guard; refused requests leave its count unchanged.

**Acceptance Scenarios**:

1. **Given** a role granted 200, **When** it sends a request asking for 150, **Then** the request is reserved and sent;
   the role's remaining grant is 50.
2. **Given** that role, **When** it then asks for 100, **Then** it is refused (`budget.role_output_exhausted`) and not
   sent.
3. **Given** a request asking for more than the grant, from a skipped role, or with an unknown or empty role label,
   **When** sent, **Then** it is refused with a named code (`budget.role_output_over_grant`, `budget.role_output_skipped`,
   `budget.role_output_unknown_role`) and the provider is not called.
4. **Given** a request asking for 0 or less, **When** sent, **Then** it is refused (`budget.role_output_bad_request`).

---

### User Story 4 - Planted faults are rejected (Priority: P1)

The guard of this feature rejects a planted plan that shows a skipped role without a reason, a planted plan that shows
a reduced role as granted its planned allowance, and a planted guard that passes an over-allowance request on.

**Acceptance Scenarios**:

1. **Given** each planted fault, **When** the oracle runs, **Then** it is rejected and printed as caught.

### Edge Cases

- A stored role entry without a minimum takes the old route: the minimum equals the planned allowance (never reduced).
- A minimum above the planned allowance is refused with a named error.
- Two roles with the same name are refused (a request names its role by label).
- A reserved allowance stays spent whether the reply succeeded, failed, was cancelled or used less, so the remaining
  grant never grows; unused grant is not moved to other roles.
- Several role workers may share one guard at once; each reservation is one checked step.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The plan MUST grant roles in plan order: planned when the rest covers it; else the rest when the rest is at
  least the minimum (status reduced, reason `reduced_to_rest`); else 0 (status skipped, reason `budget_exhausted`).
- **FR-002**: A disabled role MUST be skipped with reason `disabled` and take nothing from the rest.
- **FR-003**: Every role MUST show planned, granted, status and, unless granted in full, a reason; the plan MUST show
  the limit, the total granted and the rest.
- **FR-004**: A limit or planned allowance of 0 or less, a minimum above the planned allowance or below 1, or a duplicate
  role MUST refuse the plan with a named error.
- **FR-005**: A role entry without a minimum MUST be read with minimum = planned allowance.
- **FR-006**: A guarded send MUST reserve the request's output allowance against its role's remaining grant before the
  provider is called, and MUST refuse, without calling the provider, a request over the remaining grant, from a skipped
  role, or with an unknown or empty role.
- **FR-007**: The plan MUST be JSON with schema literal `mg.role_output_budget/1`, and a card line per role.
- **FR-008**: No provider call, network connection or spend in tests: a counting mock provider only, never counted as a
  real model.
- **FR-009**: The test `orchestration.role_output_budget` MUST check FR-001..FR-007 and reject the three planted faults
  of User Story 4, printing each as caught.

### Key Entities

- **Role output request**: role, planned allowance, minimum (optional), enabled.
- **Role grant**: role, planned, granted, status, reason.
- **Output budget plan**: limit, grants, total granted, rest.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of roles in the planted plans show planned and granted values; 100% of skipped or reduced roles show
  a reason.
- **SC-002**: 0 provider calls for refused requests (the mock's count is unchanged).
- **SC-003**: Each of the 3 planted faults is rejected (3 of 3).
- **SC-004**: The sum of granted allowances never exceeds the limit in any planted plan.

## Assumptions

- The allowance counts output tokens (a request's maximum output); input is outside this feature.
- The plan is made once per session before any send; wiring it into the studio window is a GUI split (slot 8) and is
  not part of this feature.
- No CLI command or MCP tool is added; the schema literal is new and listed in the interface index.
