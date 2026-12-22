# Feature Specification: Output headroom before a long request (MG-2380)

**Feature Branch**: `feat/r7-g003-privacy`
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-2380 (R8-107), extends the passed MG-220 context compression. Part 1: AC-1 (a headroom statement for the
request preview, core only) and AC-2 (assert the summary's schema name and version).

## Clarifications

### Session 2026-12-22

Autonomous run: documented reversible defaults under the owner's standing rule, not owner approvals.

- Q: What are the exact preview lines for a shortfall and for an unknown window? → A: Shortfall: "output headroom: L of W tokens left after an estimated input of K; the requested R do not fit (short by S)". Unknown: "output headroom: unknown (no context window stated); estimated input K tokens, requested R". No output limit: "...; no output limit stated".
- Q: What does the planted MG-220 behaviour look like in the check? → A: A statement that carries only the input estimate (headroom and fit unknown even with a stated window); the same assertions must refuse it.
- Q: Does the statement round or pad the estimate? → A: No; it uses the estimate as given, integer tokens, and clamps "left" at 0.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See how much room the answer has before sending (Priority: P1)

Before a long request, the person sees how many output tokens remain in the model's context window after the
estimated input, whether the requested output limit fits, and by how much it falls short when it does not. When the
window is not stated, the line says "unknown" and never shows a guessed number. Nothing is removed from the context to
make room: locks and references stay, and a summary that cannot fit is still refused, as before.

**Why this priority**: AC-1; a request whose answer cannot fit wastes the person's budget and returns a cut answer.

**Independent Test**: Compute the statement for stated and unstated windows, inputs that fit and inputs that do not.

**Acceptance Scenarios**:

1. **Given** a window of 8000 tokens, an estimated input of 3000 and a requested output of 4000, **When** the
   statement is made, **Then** it reports 5000 left, the output fits, shortfall 0, and the line "output headroom: 5000
   of 8000 tokens left after an estimated input of 3000; the requested 4000 fit".
2. **Given** the same window and input with a requested output of 6000, **Then** it reports that the output does not
   fit, shortfall 1000, and the line names the shortfall.
3. **Given** an input estimate at or above the window, **Then** 0 tokens are left and the whole requested output is
   the shortfall.
4. **Given** no stated window, **Then** the remaining tokens and the fit are unknown and the line says "unknown".
5. **Given** a compressed summary, **Then** its schema name is "midigenesis.context" and its version is 1 (AC-2).
6. **Given** the planted MG-220 behaviour (no headroom statement: the request preview shows only the input estimate),
   **When** the check runs, **Then** it fails.

### Edge Cases

- A requested output of 0 or less is reported as "no output limit stated" and fit is unknown.
- The input count is always labelled an estimate (bytes / 4, the MG-220 approximation).
- Negative or zero windows count as not stated.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST compute, from a stated window, an estimated input and a requested output limit, the
  output tokens left, whether the requested output fits and the shortfall.
- **FR-002**: When the window is not stated, remaining tokens and fit MUST be unknown and the line MUST say "unknown".
- **FR-003**: The preview line MUST label the input as an estimate.
- **FR-004**: The statement MUST NOT change the context: nothing is dropped to make room.
- **FR-005**: A test MUST assert the summary's schema name "midigenesis.context" and version 1.
- **FR-006**: Tests MUST make no network connection.

## Success Criteria *(mandatory)*

- **SC-001**: The 4 headroom scenarios above give the stated numbers and lines exactly.
- **SC-002**: The schema name and version are asserted on a compressed summary (1 test).
- **SC-003**: The planted MG-220 behaviour fails the check (1 of 1).

## Assumptions

- The window comes from the person or the provider profile; this part takes it as an input. Showing the line in the
  studio's request preview window is a proposed split part (a GUI change with its ia-catalogue entries).
