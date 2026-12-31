# Feature Specification: The Compose box names the AI that is asked

**Feature Branch**: `feat/mg-1318-compose-box-name` (spec folder `specs/1318-mg-1318-privacy-provider-studio-window-musician-present-part-2-of-2`)

**Created**: 2026-12-26

**Status**: Draft

**Input**: MG-1318, AC-2: "option and consent dialog name the same provider". Generate > Compose has a box "Plan with local LLM". It
has the same words when Claude is the chosen provider. A person who ticks it then sends the song idea to Claude, over
the internet and for money, although the box says that a model on this computer is asked. Only the tooltip names Claude.
With a consent given earlier, no later question names Claude either.

## Clarifications

### Session 2026-12-26

- Q: Does the box also name the model and say "paid"? → A: No. Only the false name goes; the box makes no new promise (lead, 2026-12-25). Model and price stay where they are shown today.
- Q: What does the box say while Claude is chosen but can't be used (no key, Offline mode)? → A: It names Claude and stays switched off with today's reason. The name follows the choice, not whether the choice works.
- Q: What is left of the entry's other points? → A: See "Not in this feature".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The box names Claude when Claude is asked (Priority: P1)

A musician chose Claude as the provider and opens Generate > Compose. The box under the form says that Claude makes the
plan. Whoever ticks it knows that the idea leaves the computer.

**Why this priority**: today's name is false exactly when the song idea leaves the computer and costs money.

**Independent Test**: choose Claude, open Compose, read the box as shown and as a screen reader speaks it, tick it, press
OK: the request goes to Claude (a stand-in in the test), and the question before it names the same provider.

**Acceptance Scenarios**:

1. **Given** Claude is the chosen provider and can be used, **When** Generate > Compose opens, **Then** the box says "Plan with Claude", for the eye and for a screen reader, and nowhere "local".
2. **Given** that box is ticked, **When** the person presses OK, **Then** the question about sending names Claude too, and the request goes to Claude.
3. **Given** Claude is chosen but has no key, **When** Compose opens, **Then** the box says "Plan with Claude", is switched off and its tooltip gives the same reason as today.

---

### User Story 2 - The local name stays where it is true (Priority: P2)

A musician who uses a model on this computer, or no AI, sees today's box unchanged.

**Why this priority**: the repair must not make the true name false.

**Independent Test**: with a local model chosen, and with no provider chosen, the box says "Plan with local LLM"; ticked
with a local model, only the local model is asked.

**Acceptance Scenarios**:

1. **Given** a model on this computer is chosen, **When** Compose opens, **Then** the box says "Plan with local LLM", and ticking it asks only that model.
2. **Given** no provider is chosen, **When** Compose opens, **Then** the box says "Plan with local LLM" and is switched on or off as today.

### Edge Cases

- The provider is changed between two openings of the window: each opening reads the choice again.
- The provider can't be changed by hand while the window is open, because the window blocks the rest of the studio. A second copy of the program with the same settings file isn't covered; see "Not in this feature".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: While Claude is the chosen provider, the box in Generate > Compose MUST say "Plan with Claude", whether or not Claude can be used at that moment.
- **FR-002**: In every other case the box MUST keep the words "Plan with local LLM".
- **FR-003**: The name that a screen reader speaks MUST be the text that is shown.
- **FR-004**: The box and the consent question of the request it leads to MUST name the same provider.
- **FR-005**: Whether the box can be ticked, its tooltip, the consent question, the request, the limits and the fallback MUST stay as they are. The box MUST NOT say anything about consent, cost or model.

### Not in this feature

- AC-1 of the entry (feedback about a refused model reply): covered by MG-624; keeping the shown plan after a failed new attempt is MG-4902.
- AC-3 (choice among local models): covered by MG-828 and MG-4057.
- AC-4 (retry after an overloaded answer, 529): needs MG-1316 first; to be allocated as an id of its own.
- Naming the model and "paid" in the box, and refusing the press after a change of provider by a second program: proposed by research, left out by the lead (2026-12-25).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In all four states (Claude usable, Claude without a key, local model, no provider) the box names the AI that would be asked; today it is wrong in two of four.
- **SC-002**: Shown text and spoken name are equal in all four states.
- **SC-003**: The number and the receiver of requests after ticking the box are the same as before this feature.

## Assumptions

- "Plan with Claude" is a reversible wording and is listed for the owner. It contains no consent, privacy or cost statement.
- "Local LLM" for a model on this computer stays, because it is true and known to users.
