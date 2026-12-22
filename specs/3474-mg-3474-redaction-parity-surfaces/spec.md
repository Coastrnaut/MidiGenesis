# Feature Specification: MG-3474 One redaction result on the desktop transcript, the CLI transcript and the consent preview

**Feature Branch**: `feat/r7-g008-privacy` (spec directory `3474-mg-3474-redaction-parity-surfaces`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-3474, the privacy clause of MG-1031. AC-1: for the same project context the desktop
transcript, the CLI transcript and the consent preview hide the same planted fake keys and details; a planted surface that
skips one fails and is named. AC-2: the time bound of the long-input check is stated and asserted in Debug too, or the spec
says why not. AC-3: the test writes nothing into the registered study templates. AC-4: shared error helpers are used by every
surface, not copied. The nearest test covers the desktop only (tests/qt/test_fault_consent_race.cpp:13). Fake keys only."

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended option, recorded as a reversible lead-agent default.

- Q: Which part of each surface is compared with the shared result? → A: The desktop transcript's stored request and answer, the
  CLI transcript's recorded answer text, and the consent preview's user turn decoded from its JSON body.
- Q: Which policy do the three surfaces use in the test? → A: The desktop default privacy policy with the computer name added
  as a personal term, the same policy object for all three.
- Q: How is "shared error helpers used, not copied" checked? → A: By behaviour (a refused transcript write and a refused
  preview approval show no planted value) and by a source check that each surface file calls the shared entry point and holds
  no regular-expression redaction.

## User Scenarios & Testing *(mandatory)*

The three surfaces are: the **desktop transcript** (the local transcript store that keeps a session's request and answer
when the person turns transcripts on), the **CLI transcript** (the transcript a session audit keeps, which the studio command
line records and replays), and the **consent preview** (what the person sees before approving a send).

### User Story 1 - The same secrets are hidden wherever the text appears (Priority: P1)

A person's project context holds a key-like token typed by mistake, an e-mail address, a home folder path and the
computer's name. Whether the text is kept in the desktop transcript, in the CLI transcript, or shown in the consent preview,
each of these values is hidden, and the free text on all three is the same redaction result.

**Why this priority**: a value hidden on one surface but kept on another is a leak.

**Independent Test**: one project context with fake values built at run time goes through the three real surfaces; every
planted value is absent from each, and the request text of each equals the one shared redaction of that context.

**Acceptance Scenarios**:

1. **Given** the project context with the planted values, **When** it is written to the desktop transcript, recorded in the
   CLI transcript and shown in the consent preview, **Then** none of the planted values appears on any surface, and each
   surface's free text equals the shared redaction result.
2. **Given** a planted surface that skips one of the values (for example it does not hide the computer name), **When** the
   parity check runs, **Then** it fails and names that surface and the kind of value it kept.

### User Story 2 - Long input stays in bound, and the bound is stated (Priority: P2)

A very long context (1 MiB) goes through the shared redaction. The time bound is stated and asserted where the test runs
with optimised code; the spec states why a Debug build has no runtime assertion.

**Independent Test**: the long input finishes within the bound in an optimised build and leaves no planted value.

**Acceptance Scenarios**:

1. **Given** a 1 MiB context holding the planted values, **When** it is redacted for the three surfaces, **Then** no planted
   value survives and, in an optimised build, the shared redaction finishes within 2 seconds.

### User Story 3 - The check leaves registered study material untouched and shares one helper (Priority: P2)

The check writes only into its own temporary folder, never into the registered study templates, and every surface uses the
same shared redaction and error helpers instead of its own copy.

**Independent Test**: the fingerprints of the registered study templates are the same before and after the test; each
surface's source calls the shared redaction entry point and none defines its own pattern-based redaction.

**Acceptance Scenarios**:

1. **Given** the registered study templates, **When** the test has run, **Then** each template file has the same SHA-256 as
   before, and every file the test wrote is inside its temporary folder.
2. **Given** the three surfaces' sources, **When** they are inspected, **Then** each calls the shared redaction entry point,
   and an error a surface reports passes the shared bounded redaction helper.

### Edge Cases

- The consent preview shows a JSON body; the shared result is compared with the decoded body text, not with escaped bytes.
- The desktop transcript is off by default; the test turns retention on (1 day) in its own folder.
- A value shorter than 8 characters is not a registered secret (existing rule) and is not planted.
- An error message from a surface that quotes the context is checked the same way.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: There MUST be one shared free-text redaction entry point; its result MUST be byte-identical to today's free-text
  redaction under the same policy, so stored transcripts and recorded hashes do not change.
- **FR-002**: The desktop transcript, the CLI transcript and the consent preview MUST redact free text through that entry point.
- **FR-003**: A parity check MUST take the planted values and each surface's text and report, per surface, which planted values
  survive (a value survives when it appears in the surface's text byte for byte), naming each leaking surface; it MUST also report whether each surface's free text equals the shared result.
- **FR-004**: The test MUST plant at least four kinds of values (a key-like token, an e-mail address, a home path and the
  computer name as a personal term), built at run time, never as source literals of a full key.
- **FR-005**: The long-input case MUST use a context of at least 1 MiB; the 2-second bound MUST be asserted in optimised
  builds, and the measured time MUST be printed in every build.
- **FR-006**: The test MUST record the SHA-256 of every registered study template before and after and fail on any change; it
  MUST write only into its own temporary folder.
- **FR-007**: Error messages the surfaces produce MUST go through the shared bounded redaction helper; the test MUST check that
  each surface's source uses the shared entry point and defines no regular-expression redaction of its own.
- **FR-008**: CTest `backlog.mg3474.ac01` MUST cover FR-002..FR-004 with a planted skipping surface caught and named;
  `backlog.mg3474.ac02` FR-005; `backlog.mg3474.ac03` FR-006 and FR-007.

### Key Entities

- **Surface text**: surface name, its stored or shown text, its free-text part.
- **Parity result**: per surface: leaked values (by kind), equals-shared flag; list of leaking surfaces.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 planted values survive on 3 of 3 surfaces; 3 of 3 free texts equal the shared result.
- **SC-002**: The planted skipping surface is named (1 of 1).
- **SC-003**: A 1 MiB context is redacted in under 2 seconds in an optimised build.
- **SC-004**: 0 registered study template files change.

## Assumptions

- "Registered study templates" are the checked-in experiment templates: `scripts/experiments/critique_templates.json` and
  `tests/cli/studio/lab/fixtures/mg286-report-template.json`.
- No gate or CI job runs tests in a Debug build (Debug is compile-only, MG-1031 amendment 001), so a Debug run has no
  runtime bound to assert; it still ends at the CTest timeout.
- The desktop transcript viewer in the studio window (src/gui) shows what the store holds; no window code changes here.
- Fake values only; no program is started and nothing is sent to a provider.
