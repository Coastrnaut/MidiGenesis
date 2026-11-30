# Feature Specification: MG-204 Music theorist role

**Feature Branch**: `worktree-agent-a57c2f0b3686466cf` (spec directory `204-mg-204-music-theorist-role`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-204 Music theorist role: Review harmonic grammar, tonal targets and exceptions. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Explained review linked to bars and chords. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blocker (read-only analysis of a snapshot; offline; provider optional and exercised only with the scripted mock).

- Q: Which chord set counts as diatonic? → A: The scale of the key in force. Minor keys also admit the raised leading tone, so V and vii° of harmonic minor are diatonic. Modal mixture uses the parallel major or natural minor collection.
- Q: When is a chromatic chord a secondary dominant, and when does it count as resolving? → A: When it is a major triad or dominant seventh (not a major seventh) whose root lies a fifth above a non-tonic scale degree. It resolves when the next chord's root is that degree. The roman numeral is written V/x or V7/x, with x lowercase when the target's diatonic triad is minor.
- Q: How are the section-end cadence and the plan's cadence goal compared? → A: The last two chords that start inside the section, both diatonic and in the same key, are classified as authentic (V or vii° to I), plagal (IV to I), deceptive (V to vi), half (anything to V) or none. The goal is the section harmony's cadence goal at the progression's last bar. A mismatch is a warning, and its explanation states the section length, the progression length and where the section ends in the progression.
- Q: What do suggestions and proposals contain? → A: The suggestion for a non-diatonic chord is the diatonic triad on the nearest scale degree (ties resolve downward). The suggestion for a retrogression or a missed tonal target is the tonic triad. The proposal replaces the matching item of the harmony bar (one revise_chord operation per harmony bar) and so changes every repetition of that bar, which the rationale states.
- Q: How is an open ending requested? → A: Through an intent constraint of kind harmony or narrative whose value contains "open ending". The tonal-target finding then becomes an explained exception citing the constraint id.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Explained harmony review (Priority: P1)

A producer, or the lead composer, asks the music theorist to review the harmony of the current song. The review
analyses every chord in the key in force at that point (including modulations): its roman numeral and harmonic
function (tonic, predominant, dominant, chromatic). It reports findings that each name the bar, the chord, its
section and the key, with a one-sentence explanation a musician can act on. It never changes the song.

**Why this priority**: A critique that cannot be located cannot be acted on. Linking every remark to a bar and
a chord is the feature's acceptance.

**Independent Test**: on an original fixture with planted events, every finding's bar and chord match the score's
chord event, the explanation names both, and the snapshot is unchanged.

**Acceptance Scenarios**:

1. **Given** a snapshot, **When** reviewed, **Then** every chord has an analysis (bar, chord, roman numeral, function, section, key) and every finding carries the bar, chord index, chord symbol, roman numeral, function, section, key and an explanation naming the bar and chord.
2. **Given** a chord after a modulation, **Then** it is analysed in the new key.
3. **Given** the same snapshot twice, **Then** the reviews are identical.

---

### User Story 2 - Grammar, tonal targets and explained exceptions (Priority: P1)

The review distinguishes genuine problems from deliberate colour:

- **Explained exceptions (not problems)**: a chromatic secondary dominant that resolves to its target, and a chord
  borrowed from the parallel mode (modal mixture).
- **Warnings**: chromatic chords that are neither of those, dominant-to-predominant retrogressions, secondary
  dominants that do not resolve, section endings that miss the plan's cadence goal, and a piece that does not end on
  the tonic (the tonal target).
- **Information**: the cadence at each section end and long static harmony.

An explicit intent constraint asking for an open ending turns the tonal-target warning into an explained exception.

**Acceptance Scenarios**:

1. **Given** B7 -> Em in G major, **Then** B7 is reported as V7/vi, an explained exception, not a warning.
2. **Given** Cm in G major, **Then** it is reported as a borrowed iv (modal mixture), an explained exception.
3. **Given** D -> C in G major, **Then** C is flagged as a retrogression, with the tonic suggested.
4. **Given** Ab in G major, **Then** it is flagged as non-diatonic (bII), with the nearest diatonic chord suggested.
5. **Given** a 6-bar section over a 4-bar progression with an authentic cadence goal, **Then** the section end is flagged as missing the goal, and the explanation names the progression length.
6. **Given** a piece ending on IV, **Then** the tonal target is flagged with the tonic suggested, unless an open-ending constraint exists.

---

### User Story 3 - Lock-respecting proposals (Priority: P2)

The theorist turns its suggestions into a single MGL chord-revision proposal for the MG-202 state. Locked chords
(and harmony bars with any locked occurrence) are never proposed, the user must approve, and explained exceptions
are kept. After approval, a new review shows fewer warnings.

**Acceptance Scenarios**:

1. **Given** a locked chord with a suggestion, **Then** the finding states the chord is locked and the proposal leaves that harmony bar untouched.
2. **Given** an approved proposal, **Then** the retrogression, the non-diatonic chord and the tonal-target warnings are gone, and the exceptions remain.
3. **Given** a clean progression, **Then** no proposal is produced.

---

### User Story 4 - Optional commentary (Priority: P3)

With an enabled provider, the theorist may add a short commentary (at most 600 characters) written from the
symbolic findings only. The findings themselves are always computed offline and are identical with or without a
provider. Invalid commentary falls back to none, and the reason is recorded. Provenance labels mock providers as
not real models.

### Edge Cases

- A song without chords: an empty review with a summary saying 0 chords.
- Chord symbols the theory library cannot parse: analysed from the stored root and pitch classes.
- Non-heptatonic modes: degrees computed within the mode; chords outside it are reported as chromatic.
- More findings than the cap (500): truncated and marked.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The review MUST analyse every chord event with the key in force (the MGL harmony realization when available, otherwise the score key and key changes): roman numeral, function and diatonic membership.
- **FR-002**: Every finding MUST include code, severity (info/warning/error), score bar (1-based), chord index, chord symbol, roman numeral, function, section label, key and an explanation that names the bar and chord.
- **FR-003**: Explained exceptions MUST be marked with a reason: a resolving secondary dominant, modal mixture, or an open ending requested by an intent constraint.
- **FR-004**: Warnings MUST cover non-diatonic chords, unresolved secondary dominants, dominant-to-predominant retrogressions, missed cadence goals at section ends and a missed tonal target. Information MUST cover section-end cadences, static harmony (more than 8 bars, configurable) and a met tonal target.
- **FR-005**: Suggestions MUST be chord symbols (the nearest diatonic chord, or the tonic). Locked chords get none, and their explanation says so.
- **FR-006**: The proposal MUST be an MG-202 transaction of MGL revise_chord operations authored by `music_theorist`. It must skip harmony bars with any locked occurrence, state in its rationale that every repetition of a revised bar changes, and be absent when nothing is suggested.
- **FR-007**: The review MUST be deterministic, never modify the snapshot, and serialize to JSON.
- **FR-008**: Optional provider commentary MUST follow the MG-203 provider policy (minimized symbolic payload, one bounded call, validation, fallback, provenance).

### Key Entities

- **Chord analysis**: index, bar, chord, roman numeral, function, section, key, diatonic flag.
- **Theory finding**: see FR-002, plus the exception flag and reason, the suggestion and the locked flag.
- **Theory review**: chord analyses, findings, counts, summary, optional commentary, provenance, truncated flag.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of findings on the fixture match the score's chord bar and symbol, and every explanation contains both.
- **SC-002**: All six planted events are reported with the expected code and severity, and both exceptions are marked as exceptions.
- **SC-003**: Applying the approved proposal reduces warnings, and 0 locked chords change.
- **SC-004**: Existing Debug, Release and core-only suites keep passing.

## Assumptions

- Common-practice functional grammar is the reference. The explanations say when a departure is idiomatic in other styles (for example retrogressions in rock), rather than calling it an error.
- The theorist reviews harmony only; melodic counterpoint is MG-210 and progression planning is MG-206.
- Sources from the register: S016 (key and harmony inference), S006 and S018 (style-relative expectation), S001 (resolution practice). The rules are original summaries of textbook practice.
