# Feature Specification: Up-front rules arm without the repair turn

**Feature Branch**: `feat/mg-1273-1281-evidence-arms` (group branch; ledger MG-1273)

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "E29-style runs add an arm giving the same lint/constraint rules up front without the repair turn. Source group PG-50 (research method; G-13; CX008-0123). Nearest: MG-682, MG-625."

## Background

In the language-model song planner, the lint rules and the plan-kit constraint rules reach the model only through the
repair turn: the first request asks for a plan, and only a failed plan gets a second turn listing what went wrong. A
fair test of "is the repair turn worth it" needs a second arm that gives the model the same rules in the first request
and never repairs. If the two arms state the rules differently, the comparison measures the wording, not the turn.

## Clarifications

### Session 2026-12-12

- Q: Does today's repair turn already carry the full rule list? → A: No: it carries the failed checks, their hints and a lint report of the failing plan, not the whole rule set. So the repair arm's repair request adds the full rule block after that content; its first request stays today's request byte for byte (FR-002).
- Q: Which judgement decides that a first reply failed, so the repair arm repairs? → A: The planner's own plan check (the same check today's planner uses); the arm only decides whether a second turn is allowed.
- Q: Where does the upfront arm put the rule block? → A: At the end of the first user turn, after the planner's own text, under the same marker line, so the read-back compares like with like (FR-003).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Plan both arms with identical rule text (Priority: P1)

A researcher plans an E29-style comparison and gets a run plan naming two arms: `repair` (today's planner: the rules
in the one repair turn) and `upfront` (the same rules in the first request, zero repair turns), with one shared rule
text and its fingerprint.

**Independent Test**: CTest `core.plan_rule_arms`.

**Acceptance Scenarios**:

1. **Given** a plan draft, **When** the rule-arm plan is made, **Then** it names both arms, gives repair turns 1 and 0,
   states where each arm carries the rules (repair turn / first request) and one rule-text fingerprint, and the rule
   text read back from the upfront arm's first request equals the one read back from the repair arm's repair request.
2. **Given** a planted upfront request whose rule text has one line changed, **When** the texts are compared, **Then**
   they are reported as different (the identity check is not true by construction).
3. **Given** the plan, **Then** the repair arm's first request is byte-identical to today's planner request (the
   baseline arm is unchanged) and the upfront arm's first request differs from it only by the rule block.

---

### User Story 2 - Offline only (Priority: P1)

**Independent Test**: CTest `core.plan_rule_arms`.

**Acceptance Scenarios**:

1. **Given** the plan, **Then** it states `provider_calls: 0` and contacts nothing.
2. **Given** a scripted mock provider whose first reply fails the plan checks, **When** each arm is exercised, **Then**
   the repair arm sends 2 requests (first + 1 repair) and the upfront arm sends 1 and stops with the failure recorded.
3. **Given** a provider that is not a mock (planted), **When** an arm is exercised, **Then** it is refused with
   `orch.rule_arms.not_mock` and 0 requests are sent.

### Edge Cases

- A first reply that passes: both arms send 1 request.
- The rule text is ordered (lint rules in their catalogue order, then kit rules) so the fingerprint is stable.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The rule text MUST list every MGL lint rule and every plan-kit rule, one per line, in a fixed order, under
  a fixed marker line.
- **FR-002**: The `repair` arm MUST send today's planner first request unchanged and at most one repair turn, whose
  request carries the rule text after the existing repair content.
- **FR-003**: The `upfront` arm MUST carry the same rule text in its first request and send no repair turn.
- **FR-004**: The run plan MUST name both arms with their repair-turn limit, rule placement, request digests, the
  rule-text fingerprint (SHA-256), whether the read-back texts are identical, and `provider_calls: 0` (schema
  `mg.plan.rule_arms/1`).
- **FR-005**: Exercising an arm MUST refuse a provider that is not a mock before any request (`orch.rule_arms.not_mock`).
- **FR-006**: Nothing in this feature contacts a provider; no paid run is made or planned.

### Key Entities

- **Rule text**: the marker line plus the rule lines.
- **Rule-arm plan**: the two arms and the shared fingerprint.
- **Arm outcome**: requests sent, repair turns used, accepted or not.

## Success Criteria *(mandatory)*

- **SC-001**: The plan names 2 arms with identical read-back rule text; a planted one-line change is caught.
- **SC-002**: Offline exercise: repair arm 2 sends, upfront arm 1 send on a failing first reply; 0 sends for a non-mock.

## Assumptions

- The arms are a planner-level building block for E29-style runs; wiring them into a `studio` command and the E29
  entry's step list is a later step (it changes the frozen E29 plan, which needs an amendment).
- Mock providers are the in-process scripted ones; no fixture holds a real model reply.
