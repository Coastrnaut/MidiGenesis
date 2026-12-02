# Feature Specification: MG-588 Automatic provider parameters

**Feature Branch**: `588-mg-588-automatic-provider-parameters`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-588 Automatic provider parameters: Derive context window, output limit, effort, structured output and tool use from model metadata and provider capability; sensible budget defaults. No parameter needs manual entry for Claude or detected local models; every derived value visible and overridable in advanced settings."

**Divergence note**: the ledger binder does not know Round 4 IDs yet; this directory was created by the speckit-specify
skill with the plan's prompt (docs/round4/round4-plan.md, MG-588). Dependency MG-587 is implemented in the same branch.

## Clarifications

### Session 2026-12-01

Answered autonomously with the recommended documented default (owner rule "work autonomously"; reversible, no owner
approval implied).

- Q: Are overrides stored per model or per provider kind? → A: One override set per provider kind (Claude, local),
  re-validated against each newly selected model; invalid ones are dropped with a notice.
- Q: When are parameters derived, and does opening the studio contact a provider to refresh them? → A: At connect
  (MG-587), at local detection (MG-589) and when overrides are applied; the derived snapshot (values and sources) is
  saved with the settings so the Advanced section shows it later; nothing is fetched on start.
- Q: Where does the Advanced section live? → A: A reusable parameters panel, shown collapsed in the Connect Claude
  dialog after a connect and available to the local-model and status features (MG-589/590).
- Q: How does the session token budget reach the request pipeline? → A: Requests per session go into the existing
  provider limits; the token budget is saved with the derived snapshot and exposed as budget limits for the request
  chain's budget layer through the shared interface (wiring every chain builder is outside this feature).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Connected Claude works with no parameter typed (Priority: P1)

After the one-step connect (MG-587), the person starts AI work at once. The context window, the model's output
maximum, a modest output limit per request, the effort level, structured output and tool use are taken from what
the provider reports about the selected model. Where the provider says nothing, MidiGenesis uses a documented table
of model families, and failing that, a conservative default. A modest request and token budget per session is set.

**Why this priority**: The owner wants "just provide the api key and its connected". Manual parameters would break
that promise.

**Independent Test**: Derive parameters from a listed model with full metadata, then from one without it, and check
each value and its stated source. Connect with a scripted mock and check the saved provider settings carry the derived
values.

**Acceptance Scenarios**:

1. **Given** a model whose listing reports a 1,000,000-token context, a 128,000-token output maximum, effort levels and
   structured output, **When** parameters are derived, **Then** these values are used, each labelled "from the Claude
   model list", the output limit per request is the modest default (8,192 tokens), effort is "medium", and structured
   output and tool use are on.
2. **Given** a listing without limits or capabilities for a known family, **When** parameters are derived, **Then**
   the documented family table supplies them and names its source.
3. **Given** an unknown model with no metadata, **When** parameters are derived, **Then** conservative defaults apply
   (200,000-token context, 32,000-token maximum) and are labelled "MidiGenesis default".

---

### User Story 2 - See and override every derived value (Priority: P1)

An Advanced section lists every derived value with where it came from. The person can change any editable value
(context window, output limit per request, effort, structured output, tool use, timeout, requests per session, token
budget per session) and reset all values to automatic. Invalid entries are refused with a clear message, and the
previous values stay.

**Why this priority**: The acceptance criterion asks for every value to be visible and overridable.

**Independent Test**: Open the Advanced section after a connect, check one row per value with its source, change the
output limit and effort, apply, and check the saved settings and the source label ("your setting"). Then reset.

**Acceptance Scenarios**:

1. **Given** derived values, **When** the person opens Advanced, **Then** nine rows show the value and the source.
2. **Given** an override of the output limit above the model's maximum, **When** applied, **Then** it is refused with
   the maximum named, and nothing changes.
3. **Given** saved overrides, **When** the model changes, **Then** the overrides still apply where valid. When an
   override is invalid for the new model, it is dropped with a notice, and the automatic value is used.

---

### User Story 3 - Detected local models use the same derivation (Priority: P2)

A local model (LM Studio, detected by MG-589) has its context length reported by the server. The same derivation
sets its output limit, timeout, capability flags and an unlimited request budget, with no manual entry.

**Why this priority**: The owner asked for one shared interface. MG-589 is built in parallel and calls it.

**Independent Test**: Derive parameters for a local model with a 65,536-token context: the output limit per request is
4,096, no effort is sent, the timeout is 300 seconds, and there is no request limit.

**Acceptance Scenarios**:

1. **Given** a local model with a reported context of 65,536, **When** parameters are derived, **Then** the context is
   65,536 ("reported by the local server") and the output limit per request is 4,096 tokens.
2. **Given** a local model without a reported context, **When** parameters are derived, **Then** the context is
   "unknown" (no pre-send check) and the output limit is 4,096.

### Edge Cases

- The listing reports a model maximum below the modest default: the per-request limit is the model maximum.
- A small context: the per-request limit is at most a quarter of the context, so input still fits.
- Effort is unsupported by the model: no effort is sent, and the effort override offers only "model default".
- Effort is supported but "medium" is not offered: no effort is sent (the model's own default).
- Overrides stored for another model are re-validated, never applied blindly.
- Stored overrides that are malformed load as "no overrides".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST derive context window, model output maximum, output limit per request, effort,
  structured output, tool use, timeout, requests per session and token budget per session for any model, without
  manual entry.
- **FR-002**: Provider-reported metadata MUST take precedence (Claude model list fields; local server's context length
  and flags).
- **FR-003**: When metadata is missing, a documented per-family table MUST supply Claude values and cite its source.
  Otherwise, conservative defaults apply.
- **FR-004**: Every derived value MUST carry its source: provider list, local server, documented table, default or
  person's setting.
- **FR-005**: Budget defaults MUST be modest:
  - Claude: 8,192 output tokens per request, 120 s timeout, 50 requests and 2,000,000 tokens per session.
  - Local: 4,096 output tokens per request, 300 s timeout, no request or token limit.
- **FR-006**: The output limit per request MUST NOT exceed the model maximum, 64,000 or a quarter of a known context.
- **FR-007**: Effort MUST default to "medium" when the model supports it, and otherwise not be sent.
- **FR-008**: An Advanced section MUST show every derived value with its source and allow overriding each editable value
  and resetting to automatic.
- **FR-009**: Overrides MUST be validated with clear messages and persisted without any secret. Invalid overrides MUST
  NOT change the settings.
- **FR-010**: The derived values MUST be applied to the saved provider settings on connect (MG-587) and on applying
  overrides. These values are the output limit, timeout, requests per session, effort, and the local context and flags.
- **FR-011**: The Claude adapter configuration built from settings MUST carry the derived effort.
- **FR-012**: The derivation MUST be usable for local models through a shared interface (for MG-589).
- **FR-013**: Overrides MUST be stored per provider kind and re-validated for every newly selected model; the derived
  snapshot MUST be saved with the settings; no provider is contacted to refresh parameters on start.
- **FR-015**: The Advanced section MUST be operable by keyboard alone, and every value, source and editor MUST have an
  accessible name.
- **FR-014**: The session budget (requests and tokens) MUST be available as budget limits for the request pipeline.

### Non-functional Requirements

- **NFR-001**: The derivation is pure (no Qt, no network) and deterministic.
- **NFR-002**: No real provider request in any test.

### Non-goals

- Price estimation (MG-176 keeps cost unknown unless prices are configured).
- Detecting local servers (MG-589). Showing provider status (MG-590).

### Key Entities

- **Model metadata**: model id, provider kind, context, output maximum, capability flags, effort levels.
- **Derived value**: value, source, note.
- **Overrides**: optional values per parameter. Persisted per user. No secret.
- **Derived parameters**: the nine values plus the offered effort levels.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For Claude and for local models, 0 parameters need manual entry before the first AI request.
- **SC-002**: 9 of 9 derived values are visible with a source, and the 8 editable ones are overridable.
- **SC-003**: Every derivation path (metadata, table, default, local, override, invalid override) is covered by a test.
- **SC-004**: Default caps per Claude session are at most 50 requests and 2,000,000 tokens.

## Assumptions

- The Models API fields and family values are as documented on 2026-12-01 (S1030, S1032, S1033). The family table is
  a fallback only and is cited.
- All current Claude models support client tool use (S1032). The model list has no separate flag for it.
- The persisted effort lives with the provider settings (a new optional field). It is not a secret.
