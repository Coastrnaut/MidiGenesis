# Feature Specification: Provider limits are authoritative or unknown, a too-small local context is warned, effort reaches the wire as set (MG-2577)

**Feature Branch**: `feat/r7-g002-privacy`

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger MG-2577 (R8-304), a rule-8 addition to the passed MG-588 (automatic provider parameters). AC-1: warn when
the local context is too small for the plan, on the studio screen (backlog.r8_304.ac01). AC-2: the chosen usable model shows
authoritative limits or an explicit unknown; model catalog presence is never substituted; one flow from the newest
selection (with a retired newest model) to the limits display. AC-3: the wire omits the unsupported default and carries the
person's explicit supported setting; the derived UI value alone is not proof.

## Clarifications

### Session 2026-12-21

Autonomous run: each answer is the recommended, reversible default under the owner's standing rule.

- Q: Does the too-small warning block sending? → A: No; it is a warning shown on the panel. MG-588's own refusal (an output
  limit that leaves no room for input) is unchanged.
- Q: What is the exact warning text? → A: "The loaded context (C tokens) is too small for one planned request: about I
  input tokens plus the output limit of O tokens. Load the model with a larger context or lower the output limit." (numbers
  with thousands separators).
- Q: Does the panel's existing value table change? → A: No; the table rows and their texts stay byte-identical. The warning
  goes into the panel's message line, and the limits view is a separate read model used by the flow test.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The musician is told before composing that the local model's context is too small (Priority: P1)

A musician uses a local model loaded with a small context. The provider parameters panel of the studio shows, beside the
derived values, a warning when one planned request (the plan's input estimate plus the output limit per request) does not
fit in the loaded context, with both numbers and what to do (load the model with a larger context or lower the output
limit). When it fits, or when the context is unknown, no "too small" warning is shown.

**Why this priority**: AC-1; without it the first request fails or is cut off and the reason is hidden.

**Independent Test**: Derive the parameters of a planted local model with a 4,096-token context and check the warning
against the plan estimate; then a 32,768-token context gives no warning; the panel shows the same message.

**Acceptance Scenarios**:

1. **Given** a local model whose loaded context is smaller than the plan's input estimate plus the output limit per
   request, **When** the parameters are shown, **Then** the panel shows a warning naming the context, the needed input
   and the output limit.
2. **Given** a local model whose context fits, **When** the parameters are shown, **Then** no too-small warning appears.
3. **Given** a local model whose context is unknown, **When** the parameters are shown, **Then** no too-small warning
   appears and the context is shown as unknown.

---

### User Story 2 - The model's limits are shown only when the provider said them (Priority: P2)

After the newest Opus is chosen (a retired newer model is skipped), the limits shown for the chosen model are either the
provider's own values (Claude model list, local server) or the person's own setting, or they say "unknown" and name the
working assumption separately (from the capability table or a conservative default). A model being in the catalog or in
the table is never displayed as its limit.

**Why this priority**: AC-2; a guessed limit shown as fact misleads the planning of long songs.

**Independent Test**: A planted model list with a retired newest Opus and an active older one, one with limits and one
without; the selection skips the retired model, and the limits display reads "from the Claude model list" for the one
with limits and "unknown" plus the separate assumption for the one without.

**Acceptance Scenarios**:

1. **Given** a list whose newest Opus is retired, **When** the newest usable Opus is chosen, **Then** the retired model is
   skipped and the chosen model's limits are displayed in the same flow.
2. **Given** a chosen model whose list entry has a context and output maximum, **When** its limits are displayed,
   **Then** both are shown as the provider's values.
3. **Given** a chosen model whose list entry gives no limits, **When** its limits are displayed, **Then** each limit
   reads "unknown" and the working assumption is named separately with where it comes from.
4. **Given** the person set the context themselves, **When** the limits are displayed, **Then** the value is shown as
   their setting.

---

### User Story 3 - The effort sent is the effort chosen (Priority: P2)

For a model that takes no effort setting, the request sent carries no effort at all. When the person chose a supported
effort level, the request sent carries exactly that level. The check reads the request body that would be sent, built from
the saved settings, not the value shown in the panel.

**Why this priority**: AC-3; a panel value that never reaches the request is a false control.

**Independent Test**: Save the parameters of a planted model without effort support, build the request body from the
saved settings and find no effort; save an explicit "high" for a model that supports it and find "high" in the body.

**Acceptance Scenarios**:

1. **Given** a model that takes no effort, **When** the request body is built from the saved settings, **Then** it has no
   effort field.
2. **Given** the person's explicit supported effort "high", **When** the body is built, **Then** its effort is "high".
3. **Given** an explicit effort the model does not support, **When** it is applied, **Then** it is refused and nothing
   changes (MG-588 behaviour kept).

### Edge Cases

- A context exactly equal to the plan's need fits (no warning).
- A Claude model: the fit check applies the same way, but current Claude contexts are far larger than the plan.
- An unsupported default effort ("model default") is never sent as a value.
- No provider is contacted; every model list is a planted mock answer.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The parameters MUST include a context-fit result: fits, too small or unknown, with the context, the plan's
  input estimate and the output limit per request.
- **FR-002**: The studio's provider parameters panel MUST show a too-small warning in its message line, with those three
  numbers and what to do (text in Clarifications), whenever the result is "too small", and no such warning otherwise. The
  warning does not block sending; the panel's value rows stay unchanged.
- **FR-003**: The plan's input estimate MUST default to the full-song workflow's planned input per request (2,000 tokens)
  and MAY be set by the panel's owner.
- **FR-004**: A limits display MUST show each of the context window and the model output maximum as the provider's value,
  the person's setting, or "unknown" with the working assumption and its source named separately.
- **FR-005**: The limits display MUST NOT show a capability-table or default value as the model's limit.
- **FR-006**: A request body built from the saved settings MUST omit effort when the model takes none and MUST carry the
  person's explicit supported level.
- **FR-007**: Existing derived values, the derived snapshot saved with the settings, the provider settings layout, the
  panel's value rows and their texts, and every existing golden MUST stay byte-identical.
- **FR-008**: No provider is contacted; all tests use planted model lists and mock ports.

### Key Entities

- **Context fit**: state (fits, too_small, unknown), context tokens, planned input tokens, output limit tokens, message.
- **Limit view**: key, displayed value, authority (provider, your setting, unknown), working assumption and its source.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A 4,096-token local context with the default plan gives 1 too-small warning; a 32,768-token context gives 0.
- **SC-002**: Removing the warning (the planted MG-588 behaviour) fails backlog.r8_304.ac01.
- **SC-003**: For a model without listed limits, 2 of 2 limits read "unknown" and 0 table or default values are shown as
  limits.
- **SC-004**: The body built from saved settings carries effort 0 times for a no-effort model and exactly "high" once for
  the explicit setting.

## Assumptions

- "The plan" is the full-song workflow's planned request: its input estimate (2,000 tokens) plus the derived output limit
  per request.
- "Studio screen" is the provider parameters panel the studio shows for Claude and local models.
- The newest-usable selection is the existing newest-Opus rule (retired excluded).
