# Feature Specification: Long plans by outline, then detail per section (MG-1974)

**Feature Branch**: `feat/g012-mgl`

**Created**: 2026-12-19

**Status**: Draft

**Input**: User description: "AC-2: A long brief yields a complete plan by writing an outline first and the detail per section. Test ai.long_plan_outline [fail: A long brief yields a truncated plan.]" Source CAP-0412 (part 2), actor system, artifact MGL plan and diagnostics.

## Clarifications

### Session 2026-12-19

- Q: What token allowance does each request get? → A: Caller-set: outline 4096 and detail 1024 tokens by default; the brief's own token rule is not applied, since the point is that each piece fits.
- Q: How is a detail reply read? → A: The first line (inside or outside a code fence) that starts with `HARMONY <asked name>` and contains `{` ... `}`; anything else in the reply is ignored, and a reply without it stops with `detail_missing`.
- Q: What is a "long brief" in the test? → A: A planted brief of 12 sections, each with its own harmony, whose whole plan is longer than the planted model's one-shot allowance.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A long song is planned in pieces that each fit (Priority: P1)

A person asks the AI for a long song with many sections. Asked for the whole plan at once, the model runs out of reply room and the plan is cut off. In outline mode the product first asks for the outline (header, parts and every section, each section naming the harmony it uses), then asks for each named harmony on its own, and assembles the pieces into one plan that is checked exactly like a one-shot plan.

**Why this priority**: It is the whole capability.

**Independent Test**: `ai.long_plan_outline` uses a planted model that stops when a reply is longer than its token allowance: the one-shot plan is truncated, the outline-mode plan is complete and passes the plan check.

**Acceptance Scenarios**:

1. **Given** a long brief and a model whose reply room is smaller than the whole plan, **When** the plan is asked in one shot, **Then** the reply stops at the token limit and the plan is incomplete (the fail case the test guards).
2. **Given** the same brief and model, **When** outline mode is used, **Then** one outline request and one request per named harmony are sent, the assembled plan holds every section and every harmony, and it passes the plan check.
3. **Given** any request in outline mode, **When** it is about to be sent, **Then** it is recorded first (write-ahead); a refused record stops the run before that send.
4. **Given** the outline or a detail reply stops at the token limit, fails, or a detail reply lacks the asked harmony, **Then** the run stops with a named reason and no plan; nothing is re-sent automatically.

### Edge Cases

- A section that names no harmony, or names one the outline already defines: no detail request for it.
- Two sections share one harmony name: one detail request, naming both sections.
- More named harmonies than the bound (32): the run stops with a reason before any detail request.
- An outline that does not load as MGL after assembly: the plan check refuses it with its normal reasons.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Outline mode MUST be opt-in (a separate planning call); the existing one-shot planner and its requests stay unchanged.
- **FR-002**: The outline request MUST ask for the complete plan except the harmony statements, each section naming its harmony; the instruction is a new pinned prompt text `plan.outline` v1.
- **FR-003**: For each harmony name that sections use and the outline does not define, one detail request MUST ask for that one harmony statement, giving the outline and the sections that use it; the instruction is a new pinned prompt text `plan.detail` v1.
- **FR-004**: The assembled plan MUST put the harmony statements before the first section and then be checked by the normal plan check (lint errors refuse).
- **FR-005**: Every request MUST be recorded before it is sent (write-ahead); a failed record stops the run before the send.
- **FR-006**: A reply that stops at the token limit, a failed send, a detail reply without the asked statement, or more than 32 harmonies MUST stop the run with a reason (`outline_truncated`, `detail_truncated`, `send_failed`, `detail_missing`, `too_many_harmonies`); no automatic resend, no fallback, no switch of provider.
- **FR-007**: The result MUST list each step (outline or detail, harmony name, request digest, stop reason).

### Key Entities

- **Outline plan result**: ok, assembled MGL, plan check, steps, stop reason.
- **Step**: kind (outline | detail), harmony name, sections, request digest, stop reason.

## Success Criteria *(mandatory)*

- **SC-001**: On the planted long brief, the one-shot reply is truncated and the outline-mode plan is complete and passes the check.
- **SC-002**: Requests sent = 1 + number of distinct harmonies to fill, each recorded first.
- **SC-003**: Every failure path stops with its named reason and sends nothing more.

## Assumptions

- Detail is asked per harmony (the per-section musical content in a plan), the unit a section's detail is made of in MGL plans; tracks and section lengths come from the outline.
- Wiring outline mode into the studio, CLI or the durable session planner is later work; this id delivers the planning call and its test with planted (mock) models only. Mocks never count as real models.
- Consent, budget and privacy gates of real providers stay with the caller, as for the one-shot planner.
