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

**Which engines** (lead ruling 2026-12-22, on research's advice, C:/GIT/MidiGenesis-tmp/rechecks/round2-read-research.md):
"each phrase engine" means the eight engines that have a rule for declared phrase ends; `call_response`,
`antecedent_consequent` and `question_answer` close by their own form, and the compiler closes the finished song.

### Session 2026-12-23

- Q: Which criterion numbers and which lengthening scenario hold, given the recorded result? → A: (reader acac, requirements.md #6) the second SC-004 (no product files change) is SC-006; US3 AS3 asks the lengthening only of the 2/4 plan, where phrase_elision ends on one beat of a two-beat bar. SC-001 (8 of 8 against six open-ended engines, #15) waits for the MG-4442 ruling and is not changed here.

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
   **Then** the check reports, for each engine, at least one of its 20 ends (4 ends x 5 seeds) not closed.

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

### User Story 3 - A phrase end whose target is not the tonic, and a last bar the cadence chord does not fill (Priority: P1)

A maintainer wants the check to see an engine that always ends on the tonic, and to see the rule that holds the last note
to the end.

**Acceptance Scenarios**:

1. **Given** the plan with `I | IV | I | V; CADENCE HALF` (targets G and D by the rule), **When** each of the 8 engines is
   run directly for 5 seeds, **Then** it closes at 4 of 4 ends.
2. **Given** a planted engine that always ends each phrase on the tonic (held to the end), **When** the direct check
   reads it on that plan, **Then** it reports 4 of 4 ends not closed, for each of 5 seeds.
3. **Given** a plan in 2/4 where `phrase_elision` ends its phrase on one beat of a two-beat bar, **When** it is run
   directly, **Then** at least one end is closed only because the rule holds the note to the end.
4. **Given** that lengthening deleted (planted: the closed note read with the duration the engine gave it),
   **When** read, **Then** at least one end is not closed.

### Edge Cases

- A declared end where the engine plays no note in the cadence chord counts as not closed and is named.
- A phrase end that the plan does not declare is not told (MG-2714) and not checked.
- The engine's notes are moved by octaves into the track's register when it runs; an octave keeps the pitch class, so a
  moved target still counts as a target.
- The engine's facts are those the compiler gives it, captured from a real compile, not built by hand.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A check MUST run each phrase engine directly with the facts the compiler gives it and read its own notes.
- **FR-002**: The check MUST name, per engine, seed and declared end, whether the end is closed: among the engine's
  notes that start inside the cadence chord, the latest one has the pitch class of one of the end's target notes and
  sounds until the end of the phrase.
- **FR-003**: The check MUST report an engine that is told the phrase ends and does not close at them.
- **FR-004**: The check MUST show, for each engine, that with the phrase ends removed at least one of its 20 ends (4
  ends x 5 seeds) is not closed (the rule switched off is caught).
- **FR-005**: One compiled case MUST stay beside the direct check and show that the compiled notes of the ignoring
  engine close at the ends.
- **FR-006**: No engine, compiler step or musical output changes; MG-2714's tests stay as they are.
- **FR-007**: The check MUST cover a half cadence (targets G and D) and report an engine that always ends on the tonic.
- **FR-008**: The check MUST cover a phrase whose cadence chord does not fill the last bar, with at least one end that
  closes only because the note is held to the end, so deleting that lengthening is caught.

### Key Entities

- **Engine facts**: everything the compiler hands an engine for one section, recorded as it is handed over: the
  section's first bar and length, its place in the form, the register, the chords and the declared phrase ends.
- **Phrase end**: a declared cadence, with its cadence chord (from the start of the cadence's last chord to the end of
  the phrase) and its target notes. Rule: an authentic cadence targets the root of its cadence chord (C in C major,
  chord I); a half cadence targets the root and the fifth of its cadence chord (G and D in C major, chord V). The
  targets the compiler hands over must be this set; the check takes the expected notes from this rule, not from the
  program's output.
- **Closed end**: a phrase end where the latest engine note starting in the cadence chord has a target pitch class and
  sounds until the end of the phrase.

## Success Criteria *(mandatory)*

- **SC-001**: 8 of 8 phrase engines close at 4 of 4 declared ends for 5 of 5 seeds when run directly.
- **SC-002**: for 8 of 8 phrase engines, the runs with the phrase ends removed have at least one of their 20 ends not
  closed.
- **SC-003**: 1 of 1 engine that ignores the phrase ends is reported by the direct check, while its compiled notes close
  at the ends.
- **SC-004**: half cadence: 8 of 8 engines close at 4 of 4 ends for 5 of 5 seeds; the planted tonic engine has 0 of 4
  ends closed for 5 of 5 seeds.
- **SC-005**: half-bar cadence chord: 8 of 8 engines close at 4 of 4 ends for 5 of 5 seeds; at least 1 of the 160 ends
  needs the lengthening (and is read as not closed without it).
  Result beside the aim (the test's own run on c8dd57bfd3, 2026-12-23): test built, AC-1 not met. Six engines leave these ends
  open, the same for 5 of 5 seeds, all because no note starts in the half-bar cadence chord: `phrase_sentence`,
  `phrase_compound_period` and `phrase_sequence_to_cadence` at bars 8 and 16, `phrase_contrasting_period` at bars 4, 8, 12 and
  16, `phrase_rounded` and `phrase_truncation` at bars 4 and 12. `phrase_antecedent_expansion` and `phrase_elision` close at
  4 of 4 ends by accident, because their own closing bar is not the declared end; that is no proof of the rule. 0 of the 160
  ends need the lengthening: every engine's last note already lasts to the end of the bar. So that its deletion is caught all
  the same, the test also reads a plan in 2/4, where `phrase_elision` ends its phrase on one beat of a two-beat bar.
  The test names the open ends exactly, so another engine, another end or a repaired engine turns it red. That these engines
  are reported also shows FR-003 on real engines, beside the planted one. Open question MG-4442: should an engine close on the
  chord, or is a target note held from the start of the bar a proper ending; and if it is, should an engine say that a declared
  end was not used? A new answer is a new measure with its own name on all eight engines, and these counts stay.
- **SC-006**: 0 product files change.

## Assumptions

- "Phrase engine" means the 8 engines of the phrase family, the ones whose rule reads the phrase ends:
  `phrase_sentence`, `phrase_contrasting_period`, `phrase_compound_period`, `phrase_rounded`,
  `phrase_sequence_to_cadence`, `phrase_antecedent_expansion`, `phrase_elision` and `phrase_truncation`.
- The person reaches these engines only through the compiler: no command, studio window or MCP tool hands phrase ends to
  an engine directly (search of the command, studio and MCP code on 2026-12-22: none of them sets the phrase ends). The
  check takes its input from the compiler itself, so a library-level check is the person's way here; no new
  capability is added (lead ruling 2026-12-22).
- Seeds 1 to 5 and the plan of MG-2714: two eight-bar sections in C major, one lead in G3..C6, harmony
  I | IV | V | I with an authentic cadence, repeated, so a phrase end falls every four bars: 4 ends in 16 bars.
- MG-2714's tests (`backlog.r8_441.ac02`, `.ac03`) and their plan stay as they are (FR-006); this check is added beside
  them.
