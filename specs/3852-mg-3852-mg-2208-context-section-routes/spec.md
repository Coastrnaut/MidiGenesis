# Feature Specification: Choose the context section from the studio, the command line and an agent

**Feature Branch**: `feat/g-splits-3`

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-3852 (MG-2208 part 2): "Routes for the chosen context section: a studio control, a command-line flag and an
agent tool argument, each refused the way the library refuses (regen.context_section, regen.context_required)."
Acceptance AC-1: each route passes the chosen section and gets the library's result; each refusal is shown with its code;
the studio control has a keyboard route and an accessible name.

## Clarifications

### Session 2026-12-21 (documented defaults, no question to the owner)

- Q: How is the section named on each route? → A: By its 1-based position in the song's section list, as the library
  takes it; names are not accepted (one rule on every route).
- Q: Which bars does the studio panel regenerate? → A: The task's bars, as before; the controls only add the context arm
  and the section to its offline engine. A provider engine ignores them and the controls are disabled for it.
- Q: Is the studio choice stored with the variant job? → A: No: job records keep their schema (older records stay
  byte-identical). The engine line of the panel names the choice ("offline engine, context section 1"), and Continue uses
  the controls as they are set.
- Q: What does `generator.apply` do with `context: false` and no section? → A: Exactly what it did before (the plan
  transaction); only `context: true` or a `context_section` switch it to the library's selective regeneration.
- Q: Where do the reports name the section? → A: Command line: each version gets `context_section` and
  `context_window` {begin, end} in ticks, only when a section is chosen. Agent tool: the result's provenance gets the same
  two members, only then. Studio: the engine line and the status line name the chosen section; each stored variant's rationale (its role
  result text) names the section and the window in ticks.

## User Scenarios & Testing *(mandatory)*

MG-2208 taught region regeneration to read a whole chosen section of the song as context (with the context arm of
MG-1061). Today no route reaches it: a musician, a script or an agent cannot turn on the context arm or pick the section.
This feature adds one route of each kind.

### User Story 1 - Pick the context section from the command line (Priority: P1)

A musician scripts several versions of chosen bars of a part (`studio part alternatives`) and asks them to read the
first verse as context.

**Why this priority**: the command line is the route every test and script uses; the other routes follow its rules.

**Independent Test**: a song whose bar before the chosen bars is empty and whose first section has notes; versions made
with `--context --context-section 1` report section 1 and its window, and differ from versions made without it.

**Acceptance Scenarios**:

1. **Given** a song with three sections, **When** versions are made with the context arm and section 1 chosen, **Then**
   each version's report names section 1 and the window read (its first and last tick), and the notes equal those the
   library makes for the same request.
2. **Given** a section number past the end of the list, or one overlapping the chosen bars, **When** versions are asked
   for, **Then** the command is refused with `regen.context_section`, the message names the section, and nothing is
   written.
3. **Given** a chosen section without `--context`, **When** versions are asked for, **Then** it is refused with
   `regen.context_required`.
4. **Given** neither option, **When** versions are asked for, **Then** the output is byte-identical to the output before
   this feature.

---

### User Story 2 - Pick the context section from an agent tool (Priority: P1)

An agent regenerates a track region as a candidate (`generator.apply`) and asks it to read a chosen section.

**Why this priority**: agents are a first-class route (MCP); they must get the same result and the same refusals.

**Independent Test**: the same song opened in an agent session; `generator.apply` with `context` and `context_section`
stores a candidate whose notes equal the library's result, and refusals return the library code.

**Acceptance Scenarios**:

1. **Given** an open project, **When** `generator.apply` is called with `context: true` and `context_section: 1`,
   **Then** a candidate is stored whose notes equal the library's regeneration with the context arm and section 1, and the
   result names the section and the window.
2. **Given** a bad section, **When** the tool is called, **Then** it fails with `regen.context_section`; **given**
   `context_section` with `context: false`, **then** it fails with `regen.context_required`; no candidate is stored.
3. **Given** neither argument, **When** the tool is called, **Then** its result is byte-identical to the result before
   this feature.

---

### User Story 3 - Pick the context section in the studio (Priority: P2)

In the variant generation panel (offline engine) the musician ticks "Read context", picks a context section, and
generates variants.

**Why this priority**: the studio is the musician's main surface, but it builds on the same rule as the other routes.

**Independent Test**: offscreen, the panel with "Read context" ticked and section 1 generates variants whose candidates
equal the library's result; a bad section shows the refused variant with `regen.context_section`; keyboard only.

**Acceptance Scenarios**:

1. **Given** the panel with a task, **When** the musician reaches "Read context" and "Context section" with their
   keys (Alt+X, Alt+T) and the keyboard, sets them and presses Generate, **Then** the variants are made with the context arm and
   that section.
2. **Given** a section outside the list, **When** variants are generated, **Then** each variant row shows the refusal with
   the code `regen.context_section`; **given** a section without "Read context", **then** `regen.context_required`.
3. **Given** both controls at their defaults (off, none), **When** variants are generated, **Then** the result is the same
   as before this feature.
4. Each control has an accessible name and description, a key named in its label (a panel shortcut, as the panel's other
   keys) that no other key of the panel uses (Alt+D, Alt+V and Alt+U are taken elsewhere), and a place in the tab order.

### Edge Cases

- Section 0: on the command line and the agent tool it is passed to the library and refused there as outside the list
  (`regen.context_section`); in the studio the spin box shows 0 as "none" (no section). A value that is not a whole
  number (command line) is a usage refusal (`studio.validation.part`); a negative or non-integer value (agent tool) fails
  the tool's input schema.
- A chosen section with no notes: the library's declared fallback (`empty_window`) is reported, not a refusal.
- The context arm without a section: one bar each side, as the library does.
- A read-only project in the studio: generation is disabled as before; the controls do not enable it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio part alternatives` MUST accept `--context` (the context arm) and `--context-section N` (1-based
  position in the song's section list) and pass them to the library's region regeneration of every version.
- **FR-002**: Each version's report MUST name the chosen section and the window read when one is chosen.
- **FR-003**: `generator.apply` MUST accept `context` (boolean) and `context_section` (a whole number; positions start at 1); with either, the
  region MUST be regenerated by the library's selective regeneration with those options and stored as a candidate; the
  result MUST name the section and window when one is chosen.
- **FR-004**: The variant generation panel MUST offer a "Read context" check box and a "Context section" spin box
  (0 = none) and pass them to its offline engine.
- **FR-005**: Every route MUST refuse exactly where the library refuses, showing the library's code
  (`regen.context_section`, `regen.context_required`) with its message; a refused route writes nothing.
- **FR-006**: Without the new options every route MUST behave byte for byte as before (existing goldens unchanged).
- **FR-007**: The studio controls MUST have an accessible name and description, a key named in the label (a panel
  shortcut: Alt+X ticks Read context, Alt+T moves to the section) that clashes with no other key of the panel, and a
  tab-order place.
- **FR-009**: The studio controls MUST be disabled while a provider engine is set or a job runs, and the engine line MUST
  name the context choice.
- **FR-010**: Locks MUST be kept by the library on every route: a locked track is refused (`regen.locked`; the command
  line keeps its existing `ws.service.locked` mapping) and locked sections and notes stay.
- **FR-008**: The interface index, studio action audit, parity map and command reference MUST list the new flag and
  argument.

### Key Entities

- **Context choice**: context arm on or off; chosen section (1-based, or none); the report's section and window.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For one fixture song and request, the three routes produce the same notes as the library call (3 of 3).
- **SC-002**: Each of the two refusal codes is shown by each of the three routes (6 of 6 cases).
- **SC-003**: Every existing test and golden of the three routes keeps its result without the new options.
- **SC-004**: The studio controls are reached and set with the keyboard alone, and each has a non-empty accessible name.
- **SC-005**: A planted fault (a route that drops the chosen section) fails the route test.

## Assumptions

- The library behaviour (MG-2208) is fixed; this feature adds routes only.
- `generator.apply` with the new arguments uses the library's selective regeneration rather than the plan transaction;
  without them it keeps the transaction. Locks are kept by the library (locked tracks refused, locked sections kept).
- Offline and deterministic; no provider is called on any route; nothing is resent; there is no silent switch of engine
  (the studio controls apply to the offline engine only and are disabled for a provider engine); the core stays Qt-free.
