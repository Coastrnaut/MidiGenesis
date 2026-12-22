# Feature Specification: MG-2523 Provider profile name on role task cards (extends MG-468)

**Feature Branch**: `feat/spec-ahead-3` (spec directory `2523-mg-2523-extends-mg-468-role-task-cards-privacy-provider-consent-or-s`)

**Created**: 2026-12-22

**Status**: Implemented on `feat/r7-g012-privacy`; corrected against the code of 2026-12-22 before it was built

**Input**: User description: "MG-2523 Extends MG-468 Role task cards (privacy, provider, consent or spend), rule-8 addition
(R8-250, RR05-0045). AC-1: show the provider profile name on the task card (task-card screen). Test backlog.r8_250.ac01
[fail: planted: MG-468 behaviour reverted to its passed state, so this ask fails]."

**Extends**: MG-468 (pass). Today a task card names its provider only by the opaque profile id ("provider profile
pp_..."), which a musician cannot read. This feature adds the profile's readable name to the card; every other card field
and its source stay as MG-468 defined them.

## Clarifications

### Session 2026-12-22

Autonomous spec-ahead run: documented reversible defaults under the owner's standing authorization (decisions 311 and 323), not owner approvals.

- Q: Which profile does the card name: the task's assigned profile or the one recorded on the last result? → A: The
  assigned profile (the MG-468 card's provider field); the last result keeps its own MG-468 provenance text.
- Q: Which labels count as secret-like? → A: Any label the existing secret-redaction rules would alter ("sk-",
  "sk-ant-" prefixes, e-mail addresses, paths, runs longer than 256 characters); "pp_" ids are not secret. No second rule
  list is kept. A configured profile can not hold such a label at all (MG-483 refuses it), so this is a second guard.
- Q: Are the profiles read once or each time? → A: At every refresh of the cards. A list read once would call a profile
  "not configured" after the person has just set it up.
- Q: What else on the card changes? → A: Only the provider line text and two new optional card fields (profile name,
  profile configured yes/no); every other field and line keeps its MG-468 value.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The task card names the provider profile I chose (Priority: P1)

The musician opens the role task cards of a session. The bass card shows "Provider: Local Qwen
(OpenAI-compatible server, model qwen/qwen3.8-27b), profile pp_3f..." instead of only "provider profile pp_3f...". The
opaque id is still shown, so support and logs can be matched.

**Why this priority**: The card is where the person checks which provider a role will use before spending anything.

**Independent Test**: Build cards for a planted session whose task names a configured profile with a label: the card's
provider line contains the label, the kind and the model, and still contains the id.

**Acceptance Scenarios**:

1. **Given** a task assigned to a configured profile with a label, **When** the cards are built with the configured
   profiles, **Then** the provider line shows the label, the kind, the model and the id.
2. **Given** a configured profile without a label, **When** the cards are built, **Then** the line shows the kind and the
   model as the name.
3. **Given** a task whose profile is not configured on this computer, **When** the cards are built, **Then** the line
   says the profile is not configured here, shows the id, and never guesses a name.
4. **Given** an offline task, **When** the cards are built, **Then** the line stays "offline (native algorithms)".

---

### User Story 2 - Older projects and callers are unchanged (Priority: P1)

A project written before this feature, or a caller that does not pass the configured profiles, gets exactly the MG-468
card text.

**Why this priority**: Stored projects must replay unchanged.

**Independent Test**: Build the cards of a stored project without passing profiles: every line equals the MG-468 output.

**Acceptance Scenarios**:

1. **Given** no configured profiles are passed, **When** cards are built, **Then** the provider line equals the MG-468
   text byte for byte.

### Edge Cases

- A label that contains a key-like string (for example starting with "sk-"): the name is replaced by kind and model and
  the label is not shown.
- A very long label: shown cut to 60 characters with an ellipsis.
- A profile whose recorded model differs from the configured profile's model: both are shown (configured model and the
  recorded model of the last result, as MG-468 already shows the latter).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The task card MUST show the readable name of its provider profile, taken from the configured profile's
  label, with the profile kind and model, and still show the profile id.
- **FR-002**: When the label is empty, the name MUST be "<kind>, model <model>".
- **FR-003**: When the profile is not configured on this computer, the card MUST say so ("profile <id> is not configured
  on this computer") and MUST NOT invent a name.
- **FR-004**: Offline tasks MUST keep the MG-468 offline text.
- **FR-005**: A label that the existing secret-redaction rules would alter (they cover the "sk-" and "sk-ant-" key
  prefixes, e-mail addresses, paths and runs longer than 256 characters) MUST NOT be shown; the FR-002 name is used instead.
- **FR-006**: Labels longer than 60 characters MUST be cut to their first 60 characters followed by "...".
- **FR-007**: Callers that do not supply configured profiles MUST get the MG-468 card text unchanged; nothing is written
  to the project by building cards.
- **FR-008**: The acceptance test `backlog.r8_250.ac01` MUST fail when the card falls back to the MG-468 id-only text with
  profiles supplied (planted reversion).
- **FR-010**: The card MUST name the task's assigned profile; the last-result provenance keeps its MG-468 text. Two
  optional card fields are added (profile name, profile configured yes/no); existing fields keep their values.
- **FR-011**: The task-card screen MUST show the named cards, from the profiles configured at the time it is refreshed.
- **FR-009**: Tests MUST use planted profiles and mock exchanges only; no provider call.

### Key Entities

- **Task card provider line**: profile name (label or kind and model), kind, model, profile id, or the "not configured"
  explanation.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In all planted sessions with configured, labelled profiles, 100% of non-offline cards show the label.
- **SC-002**: Zero cards show a secret-like label in the planted cases.
- **SC-003**: Without supplied profiles, 100% of card lines equal the MG-468 output.

## Assumptions

- The configured profiles are the ones the person set up in the Provider studio (labels are person-chosen text, not keys).
- The task-card screen passes the configured profiles itself (the Roles dock gives it the live list); without that the
  acceptance ("@ task-card-screen") would not be met.
- No metric registry or CHART change.

## Notes

- No split: the screen is part of this feature.
