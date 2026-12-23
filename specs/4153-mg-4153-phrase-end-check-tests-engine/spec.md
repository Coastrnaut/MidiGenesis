# Feature Specification: The phrase-end check tests the engine itself

**Feature Branch**: `fix/check-faults`
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-4153 (re-check of passed features, rows 65-71). Ledger: "AC-1: each phrase engine, asked directly, closes at
the declared ends [planted: its rule switched off] | AC-2: an engine that is told the ends and ignores them is reported".
Predecessor MG-2714 (`backlog.r8_441.ac02`, `.ac03`).

## The fault (confirmed by reading main ddf6e82066)

The phrase engines close a phrase at each declared phrase end (src/generators/phrase_architecture.cpp:532-548). The
compiler then applies the same closing to every lead part (src/mgl/compiler.cpp:894 calls the cadence step of
src/mgl/directives.cpp:566-590, for every declared CADENCE, without condition). MG-2714's checks read only the compiled
notes, so they stay green when an engine ignores the phrase ends it is told. Their planted fault removes the CADENCE from
the plan, which switches the compiler's closing off as well, so it never tests the engine. This is a fault of a test, not
of the product.

## Clarifications

### Session 2026-12-22

Autonomous run: recommended, reversible defaults.

- Q: What happens when a phrase engine does not close at a declared end when run directly? → A: The check fails and
  names the engine, seed and end; that is a fault of the engine, reported to the lead, and the check is not loosened.
- Q: How does the check get the compiler's facts without building them by hand? → A: The real engine is wrapped under a
  new test id that records the facts the compiler hands it and passes the run on; the plan names the wrapper.
- Q: When is the rule "switched off" in the planted run? → A: The recorded facts are reused with the phrase ends
  removed, so the engine runs exactly as without its rule.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Each phrase engine closes at the declared ends by itself (Priority: P1)

A maintainer wants proof that each phrase engine, given the phrase ends a plan declares, closes there in its own notes,
before the compiler touches them.

**Why this priority**: the phrase-end rule of the engines is otherwise untested; it could be removed and every check
would stay green.

**Independent Test**: give each phrase engine the facts the compiler gives it for a plan with a phrase end every four
bars, and read the engine's own notes.

**Acceptance Scenarios**:

1. **Given** each of the 8 phrase engines and the facts of two eight-bar sections with a declared phrase end every four
   bars, **When** the engine is run directly, **Then** at each of the 4 declared ends the last note starting in the
   cadence chord has a target note and lasts until the end, for each of 5 seeds.
2. **Given** the same facts with the phrase ends removed (the engine's rule switched off), **When** the engine is run,
   **Then** the check reports at least one end that is not closed, over the 5 seeds.

---

### User Story 2 - An engine that ignores the phrase ends is reported (Priority: P1)

A maintainer wants the check to report an engine that is told the phrase ends and plays as if it had not been.

**Why this priority**: this is the case the old check cannot see.

**Independent Test**: a test engine that receives the phrase ends and ignores them.

**Acceptance Scenarios**:

1. **Given** a test engine that is told the phrase ends and plays the same notes everywhere, **When** the direct check
   reads it, **Then** it reports the ends that are not closed.
2. **Given** the same engine compiled in a plan (the compiled case kept beside the direct check), **When** the compiled
   notes are read as MG-2714 reads them, **Then** they close at the ends: the compiler closes the phrase even when the
   engine ignores the ends.

### Edge Cases

- A declared end where the engine plays no note in the cadence chord counts as not closed and is named.
- A phrase end that the plan does not declare is not told (MG-2714) and not checked.
- The engine's facts are those the compiler gives it, captured from a real compile, not built by hand.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A check MUST run each phrase engine directly with the facts the compiler gives it and read its own notes.
- **FR-002**: The check MUST name, per engine, seed and declared end, whether the end is closed: the last note starting
  in the cadence chord has a target note and lasts until the end.
- **FR-003**: The check MUST report an engine that is told the phrase ends and does not close at them.
- **FR-004**: The check MUST show that, with the phrase ends removed, at least one end is not closed for each engine
  (the rule switched off is caught).
- **FR-005**: One compiled case MUST stay beside the direct check and show that the compiled notes of the ignoring
  engine close at the ends.
- **FR-006**: No engine, compiler step or musical output changes; MG-2714's tests stay as they are.

### Key Entities

- **Engine facts**: the section's first bar and length, its place, the declared phrase ends (start, end, target notes).
- **Closed end**: a declared end where the engine's last note in the cadence chord has a target note and lasts to the end.

## Success Criteria *(mandatory)*

- **SC-001**: 8 of 8 phrase engines close at 4 of 4 declared ends for 5 of 5 seeds when run directly.
- **SC-002**: for 8 of 8 phrase engines, the run with the phrase ends removed has at least one end not closed.
- **SC-003**: 1 of 1 engine that ignores the phrase ends is reported by the direct check, while its compiled notes close
  at the ends.
- **SC-004**: 0 product files change.

## Assumptions

- "Phrase engine" means the 8 engines of the phrase family (`phrase_*`), the ones whose rule reads the phrase ends.
- The person reaches these engines only through the compiler: no command, studio window or MCP tool hands phrase ends to
  an engine directly. The check takes its input from the compiler itself, so a library-level check is the person's way
  here; no new capability is added (lead ruling 2026-12-22).
- Seeds 1 to 5 and the plan of MG-2714 (two eight-bar sections in C major, I | IV | V | I with an authentic cadence).
