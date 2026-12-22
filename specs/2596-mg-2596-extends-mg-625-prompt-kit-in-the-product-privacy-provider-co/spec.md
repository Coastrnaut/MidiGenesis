# Feature Specification: MG-2596 Record whether the local runtime accepted the reasoning setting

**Feature Branch**: `feat/r7-g009-privacy` (spec folder `2596-mg-2596-extends-mg-625-prompt-kit-in-the-product-privacy-provider-co`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2596 (extends passed MG-625 prompt kit in the product). AC-1: record whether the local runtime accepted the reasoning setting @ provider-call-record. Test backlog.r8_323.ac01. AC-2..AC-4 r8_covered."

**Dependency**: MG-625 (local reasoning setting: off, low, medium, high), MG-2620 (the effort sent is recorded per call), MG-1293 (the reasoning breakdown is marked as reported or not), MG-180 (session audit).

## Clarifications

### Session 2026-12-22

- Q: Does the audit export table (studio audit export) also carry the verdict? → A: No; only the session audit record. The export keeps its columns (a later id may add it), so the command catalogue is unchanged.
- Q: Which "setting sent" counts, the request field or what the transport handed over? → A: What the transport handed over (the MG-2620 effort-sent value on a local-compatible call), so a request refused before sending gets no verdict.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See whether the local model followed the reasoning setting (Priority: P1)

A musician runs a local model (LM Studio) with thinking switched off. Some local servers ignore the setting and think anyway,
which costs time and tokens. The call record now says, for each call that carried a reasoning setting, whether the server's
own report shows the setting was honoured, ignored, or cannot be told.

**Why this priority**: today the record shows only what was sent; a researcher or musician cannot tell from it whether the
local runtime acted on it.

**Independent Test**: Record calls with a planted local provider that reports different reasoning breakdowns; each record
carries the expected verdict, and calls without a setting carry none.

**Acceptance Scenarios**:

1. **Given** thinking switched off and a reply whose report shows 0 reasoning tokens, **When** the call is recorded, **Then**
   the record says `honoured`.
2. **Given** thinking switched off and a reply that reports reasoning tokens above 0, **When** recorded, **Then** `ignored`.
3. **Given** any setting and a reply with no reasoning breakdown, **When** recorded, **Then** `unknown`.
4. **Given** a reasoning effort (low, medium or high) and a reply that reports reasoning tokens above 0, **When** recorded,
   **Then** `honoured`; with 0 reasoning tokens, `unknown` (a model may need no reasoning). An effort level is never
   marked `ignored`, because token counts cannot show which level the server applied.
5. **Given** a call with no reasoning setting, a Claude call or a mock call, **When** recorded, **Then** the record carries no
   verdict and is byte-identical to before.

### Edge Cases

- A call that failed after the request was handed over: `unknown`, unless the failure reply still reports a breakdown.
- A request refused before sending (invalid setting): nothing was handed over, so no verdict.
- Audits written before this feature read back with no verdict (the old route).
- No extra request is ever sent to learn the verdict.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The session audit record MUST carry an optional `effort_accepted` field (`honoured`, `ignored` or `unknown`)
  only on local-compatible calls whose reasoning setting was handed over to the transport (the recorded effort sent); the
  audit export table is unchanged.
- **FR-002**: The verdict MUST come only from what the reply already reports (the reasoning breakdown and its count), by the
  rules of US1; no extra request and no reading of reasoning text.
- **FR-003**: Records without a verdict MUST be written exactly as before; audits without the field MUST read back with no
  verdict.
- **FR-004**: The documented list of optional record fields MUST name `effort_accepted`.
- **FR-005**: CTest `backlog.r8_323.ac01` MUST prove US1 with a planted in-memory local provider (no network, no key), and
  reject a planted fault (the MG-625 behaviour reverted: the record carries no verdict for a call that sent `off`),
  printing `planted fault (...): caught`.

### Key Entities

- **Reasoning verdict**: honoured | ignored | unknown, per recorded call that carried a reasoning setting.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the 6 fixture calls of US1 (scenarios 1-4 plus a failure), 6 of 6 records carry the expected verdict.
- **SC-002**: For calls without a setting, Claude and mock calls, 0 records carry a verdict and their JSON is unchanged.
- **SC-003**: The planted fault is caught (1 of 1); 0 network connections.

## Assumptions

- AC-2 (Qwen facts-only vs Claude curated tools), AC-3 (acceptance only if a failing fact improves) and AC-4 (prompt-kit
  rejection and diagnostics) are covered by R-IDEA-31343, R-IDEA-6614 and R-IDEA-7797 and need no new work here.
- The local adapter already reports the breakdown (MG-1293) and the effort sent (MG-2620); it is not changed (MG-3906 owns
  its address handling).
- Showing the verdict in the studio window is a proposed split for the slot that owns the studio window.
