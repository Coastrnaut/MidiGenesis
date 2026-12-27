# Feature Specification: every plan repair turn keeps its codes and rejected text (MG-1980)

**Feature Branch**: `feat/spec-ahead-8`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-1980, AC-3: "Each repair turn records its diagnostic codes and the rejected attempt text. Test
ai.repair_turn_record [fail: Only the final attempt is recorded.]"

## Context

When an AI-written MGL plan fails its checks, the plan flow sends the reasons back once (a repair turn) and asks again.
Today the stored record of an attempt keeps the request digests of every turn, but the rejected plan text and its
diagnostic codes are kept only for the final answer: when the repair turn succeeds, the first rejected text survives only
as a statement-by-statement change list; when the repair also fails, only the second rejected text and its reasons are
kept. A person or a researcher looking back at an attempt cannot see what was rejected first and why.

## Clarifications

### Session 2026-12-22

- Q: Which text is "the rejected attempt text" of a repair turn? → A: The plan as the model wrote it, the same text the
  repair request quotes back to the model; for the final refused turn, the text stored today is used unchanged.
- Q: Which codes are recorded? → A: The codes of the refusal reasons (the checks that sent the reply back), in report
  order; advisories that did not cause the refusal are not part of the list.
- Q: Do the person's own local repairs of a refused plan count as repair turns? → A: No; they are already stored as their
  own events (MG-624) and are unchanged.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A repaired attempt shows what was rejected first (Priority: P1)

**Why this priority**: it is the acceptance criterion's failure case.

**Independent Test**: `ai.repair_turn_record` (repaired case, scripted mock replies).

**Acceptance Scenarios**:

1. **Given** a first reply whose plan fails with two diagnostic codes and a second reply that passes, **When** the attempt
   is stored and read back, **Then** the attempt lists one rejected turn with turn number 1, both codes in the order
   reported, and the exact rejected plan text.
2. **Given** the same attempt after closing and reopening the project, **When** it is read back, **Then** the rejected
   turn is unchanged.

### User Story 2 - A refused attempt shows every rejected turn (Priority: P1)

**Independent Test**: `ai.repair_turn_record` (refused case).

**Acceptance Scenarios**:

1. **Given** two replies that both fail, **When** the attempt is stored, **Then** it lists two rejected turns (1 and 2),
   each with its own codes and its own text; today's refused text and reasons are unchanged.

### User Story 3 - The rejected text stays local (Priority: P2)

**Independent Test**: `ai.repair_turn_record` (archive case).

**Acceptance Scenarios**:

1. **Given** an attempt with rejected turns, **When** the project is exported to a portable archive with default
   options, **Then** the rejected texts are left out exactly like today's refused text, the codes stay, and the turn is
   marked "text not in this copy".

### Edge Cases

- A project saved before this feature: its attempts show no earlier rejected turns and no error (old route).
- A reply that held no plan text at all (prose only): the rejected turn has codes and an empty text marked "no plan in
  the reply".
- More codes than the reason limit: the same limit as today's reasons applies, with the count of dropped codes.
- After a person repairs a refused plan locally (MG-624), the final model turn still shows the model's text and codes.
- An offline fallback attempt has no repair turns and records none.
- A provider failure on the repair request: the first rejected turn is still recorded (it was stored before the send).
- The CLI studio song JSON lists rejected turns with codes and a text hash; it never prints the rejected text itself.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before a repair request is sent, the system MUST store, with the record of that request, the rejected turn's
  number, the codes of its refusal reasons in report order and its rejected plan text (as the
  model wrote it, the text the repair request quotes back).
- **FR-002**: The final refused turn MUST appear in the same rejected-turn list, built from today's stored refused text
  and reasons (no second copy).
- **FR-003**: Reading an attempt MUST return every rejected turn in turn order, with codes, text (or "text not in this
  copy" / "no plan in the reply") and a text hash.
- **FR-004**: Rejected texts MUST be stored as local-only drafts, left out of portable archives by default like the
  refused text today.
- **FR-005**: Attempts stored before this feature MUST read back as today; no repair prompt or provider-bound text changes.
- **FR-006**: The CLI studio song JSON MUST list each rejected turn's number, codes and text hash under an optional key,
  present only when there are rejected turns.

### Key Entities

- **Rejected turn**: turn number, diagnostic codes, rejected text (local-only), text hash, availability (present, not in
  this copy, no plan in the reply).

## Success Criteria *(mandatory)*

- **SC-001**: In the repaired case the stored attempt has 1 rejected turn; in the refused case 2; each with the exact
  codes and byte-equal text, before and after reopening.
- **SC-002**: A portable archive with default options holds no rejected text bytes; codes and hashes survive.
- **SC-003**: No test sends a provider request (scripted mock replies only); repair prompts are byte-equal to today's.

## Assumptions

- One repair turn per attempt is allowed today; the design records any number so that a later change of that limit needs
  no new storage.
- Rejected text is plan output from a model, not a secret; it follows the existing local-only draft rule.

## Notes

- Estimated about 2.5 h; no split needed. Showing rejected turns in the studio window is not asked for; if wanted later it
  belongs to the studio window slot as a split.
- No metric registry row and no CHART change.
