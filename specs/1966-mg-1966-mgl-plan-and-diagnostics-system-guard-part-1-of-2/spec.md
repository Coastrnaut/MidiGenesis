# Feature Specification: MGL plan guards — silent spans, precondition parity, brief pre-check and phrase-end report (MG-1966)

**Feature Branch**: `feat/spec-ahead-8` (ledger id MG-1966, group R7-G051 MGL)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-1966: MGL plan and diagnostics, system guard (part 1 of 2). AC-1 the check reports as
issue text any aligned 8-bar span with no onset (test mgl.silent_span). AC-3 a plan that passes lint and validation never
fails compile on an engine precondition (test mgl.precondition_parity). AC-4 brief constraints are checked against the plan
before any notes exist (test ai.plan_brief_precheck). AC-5 per planned phrase end, report two flags: a long note and a V-I
or tonic arrival on the boundary; a report, not a pass rule or quality score; the definition cites its corpus sources."

## Background

Four gaps remain between what an author (a person, Claude or Qwen) is told about a plan and what the compiled song does:

1. A song can hold eight bars or more in which nothing starts on any track. MG-1982's `song.empty_section` names a whole
   declared section with no sounding note, but a long silence that crosses a section line, or sits inside a long section,
   is not named anywhere.
2. Validation with lint (`midigenesis mgl validate --lint`, MCP `mgl.lint`) is meant to find every engine refusal before
   compile (MG-1258 strict compile, MG-3793 `lint.engine.precondition`), but nothing proves that a plan that passes it
   never then fails compile on an engine precondition.
3. A plan from the AI planner is compared with the brief's genre only (MG-1959 `mgl validate --brief`). A plan in another
   key, tempo or metre than the brief states is realised without a word.
4. Authors ask whether each planned phrase ends with a held note and a harmonic arrival. Nothing reports it.

## Clarifications

### Session 2026-12-22

Autonomous defaults (reversible decisions under the owner's standing rule; nobody was asked).

- Q: What is an "aligned 8-bar span"? → A: Bars 1-8, 9-16, 17-24 and so on, counted from the song's first bar (bar 1 of
  the song's bar map, so a pickup bar is not bar 1), over the song's full bars. A final group shorter than 8 bars is not a
  span. A span is silent when no note of any track (drums included) has its start inside it.
- Q: Does a silent span count the song apart from successes? → A: No. It is issue text (a hint flag) like
  `song.pitched_drum_on_bass`: it is shown in every place song flags are shown, it changes no count and refuses nothing.
- Q: Which seeds does precondition parity cover? → A: The plan's own compile (seed 1, the seed lint compiles with) and
  seeds 2, 3 and 4. An engine refusal that appears only on another seed is a defect of this feature, fixed in lint.
- Q: Which brief values are pre-checked? → A: The values a brief states and a plan also states: key (tonic and mode),
  tempo (within 0.5 BPM, the MG-3602 tolerance) and metre (the first metre). Genre and style stay as MG-1959 defines them.
  A value the brief does not state is not compared and gives a note.
- Q: Where does the pre-check run? → A: In two places, each following the rule already in force there. (1)
  `midigenesis mgl validate --brief` (beside MG-1959's genre check): a contradiction is an error and exits 5. (2) The AI
  song flow's plan review, before generate: a plan key that differs from the key the person stated becomes a third
  divergence beside tempo and metre (research mismatch item 11b, MG-674). It is announced at review, the brief's key is
  kept in the draft that generates, and the plan's key is used only when the person accepts it (`--accept-plan-value key`
  or the review's choice). So a contradicting key never reaches realisation unchosen. Nothing is resent automatically.
- Q: What is a "planned phrase end"? → A: The end of each PHRASE statement's placement in a section, and, for sections
  with no PHRASE, the end of each section. For each, two flags: `long_note` (on the track carrying the phrase, the last note
  starting before the boundary lasts at least 1.25 beats and the note after it, if any, is shorter) and `arrival` (the chord
  sounding at the boundary is the tonic, or the chord before it is the dominant and the one at it the tonic, V-I).
- Q: Is the phrase-end report a metric? → A: No. It is a report only (no pass rule, no score, no metric registry row,
  decision 325) and the CHART reads nothing from it.
- Q: Which sources does the phrase-end definition cite? → A: Phrase-final lengthening (Lerdahl and Jackendoff 1983, GTTM
  grouping rules GPR 2b and 3d) and the cadential arrival (Caplin 1998, *Classical Form*), as recorded in the research
  source register. The corpus source research names for the 1.25-beat threshold is cited in the contract; until research
  names one, the contract says the threshold is the ledger's stated value and claims no corpus fit.

### Session 2026-12-22 (clarify)

- Q: Where can an author read the phrase-end report? → A: In `midigenesis mgl phrase-ends PLAN [--json]` (a new
  read-only CLI command; text lines and JSON schema `mg.phrase_ends/1`). It exits 0 whenever the plan compiles, whatever
  the flags say; a plan that does not compile exits as `mgl compile` does. No MCP tool or studio view in this feature.
- Q: Which plans make up the parity corpus? → A: The served guide examples, every `.mgl` under the MGL test fixtures, and
  planted plans that hit each engine's published limits (short section, narrow register, odd metre) from the engine-limits
  reference. The list is a fixed manifest in the test, so the result is reproducible.
- Q: Does the brief pre-check send anything or store anything new? → A: No. It reads the stored brief and the stored plan,
  sends nothing, and writes only the review result the flow already records (its diagnostics). No consent change.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A long silence is named (Priority: P1)

An author compiles a plan whose song has eight bars in a row in which nothing starts. The song flags say so, with the bars.

**Why this priority**: A silent stretch is the most audible fault a valid plan can still give.

**Independent Test**: `mgl.silent_span` — compile a planted plan with all tracks resting in bars 9-16 and read its flags.

**Acceptance Scenarios**:

1. **Given** a song where no note starts in bars 9-16, **When** its flags are read, **Then** one `song.silent_span` flag
   names bars 9-16 and it does not count the song apart from successes.
2. **Given** a song where one note starts in bar 12 and nothing else in bars 9-16, **When** its flags are read, **Then**
   no `song.silent_span` flag is given.
3. **Given** a song of 12 bars with nothing starting in bars 9-12, **When** its flags are read, **Then** no flag is given
   (the last group is shorter than 8 bars).

---

### User Story 2 - Lint and compile agree on engine preconditions (Priority: P1)

An author validates a plan with lint and it passes. The plan then compiles without an engine precondition error.

**Why this priority**: A repair loop that trusts a passed validation must not fail at compile.

**Independent Test**: `mgl.precondition_parity` — run validate with lint and then compile on a fixed corpus of plans (guide examples, fixtures, and
planted plans that hit engine limits) and compare.

**Acceptance Scenarios**:

1. **Given** a plan that passes `mgl validate --lint`, **When** it is compiled with seeds 1 to 4, **Then** no compile
   reports an engine precondition error.
2. **Given** a planted plan with a section shorter than its engine needs, **When** it is validated with lint, **Then**
   validation fails with an engine precondition finding naming the track and section.

---

### User Story 3 - The plan is checked against the brief before any notes exist (Priority: P2)

A brief says "D minor, 90 BPM, 3/4". The AI planner returns a plan in C major. Before any note is made, the review step
names the contradiction and does not go on to generate.

**Why this priority**: A song in the wrong key wastes the whole generation.

**Independent Test**: `ai.plan_brief_precheck` and `cli.mgl_validate_brief_values` — run the headless AI song flow with a planted planner reply (loopback mock, no provider) whose key
contradicts the brief.

**Acceptance Scenarios**:

1. **Given** a brief that states D minor and a planted planner reply with KEY C major, **When** the flow reaches review,
   **Then** a key divergence names both keys, the draft keeps D minor, and the song generated with the default decision is
   in D minor; it is in C major only after the person accepts the plan's key.
2. **Given** a brief that states no key, **When** the plan is checked, **Then** the note `mgl.sem.brief_no_key` is given
   and the flow may continue.
3. **Given** `midigenesis mgl validate PLAN --brief BRIEF` with a tempo 30 BPM away from the brief's, **When** it runs,
   **Then** it reports `mgl.sem.brief_tempo_mismatch` and exits 5, like the genre mismatch.

---

### User Story 4 - Each phrase end is described (Priority: P3)

An author asks how each planned phrase ends. The report lists, per phrase end, whether a long note and a harmonic arrival
fall on it.

**Why this priority**: Useful information for revision, but it judges nothing.

**Independent Test**: `mgl.phrase_end_report` and `cli.mgl_phrase_ends` — compile a planted plan with two phrases, one ending on a held tonic and one on a short note over V,
and read the report.

**Acceptance Scenarios**:

1. **Given** a phrase that ends on a 2-beat note followed by a quarter note over a V-I arrival, **When** the report is
   read, **Then** both `long_note` and `arrival` are true for that end.
2. **Given** a phrase that ends on an eighth note over V, **When** the report is read, **Then** both flags are false and
   nothing fails.

### Edge Cases

- A song shorter than 8 full bars has no span and no silent-span flag.
- A held note that sounds through a span but started before it does not stop the span from being silent (only onsets count).
- A song with no notes at all gets MG-1982's `song.no_notes` and no silent-span flags.
- A plan that fails validation is not compiled for parity; it is outside the parity claim.
- A brief key in a mode the plan spells differently (A aeolian against A minor) is the same key and matches.
- A plan with KEY changes is compared with the brief by its first key only; later key changes are not contradictions.
- A phrase end at the very end of the song has no note after it: `long_note` needs only the 1.25 beats then.
- A phrase end on a track with no notes there gives `long_note` false with the reason "no note".
- Old `.mgl` files load and compile byte-identically; stored song flags without the new code read unchanged, and stored
  plan results without a `key` divergence read and adopt exactly as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The song flags MUST include `song.silent_span` (name "silent span") for every aligned 8-bar span with no
  note onset, naming the first and last bar; it MUST NOT count the song apart from successes.
- **FR-002**: At most 32 silent-span flags are given per song (the MG-1982 per-code bound).
- **FR-003**: For every plan in the parity corpus that passes `mgl validate --lint`, compile with seeds 1 to 4 MUST give
  no engine precondition error (`mgl.compile.engine_failed` or an engine refusal code).
- **FR-004**: Any parity gap found MUST be closed in lint (a finding before compile), never by weakening compile.
- **FR-005**: The plan-against-brief check MUST compare key, tempo and first metre when both the brief and the plan state
  them, with the stable errors `mgl.sem.brief_key_mismatch`, `mgl.sem.brief_tempo_mismatch` and
  `mgl.sem.brief_metre_mismatch`, and notes `mgl.sem.brief_no_key`, `mgl.sem.brief_no_tempo` and
  `mgl.sem.brief_no_metre` when the plan states that value and the brief does not.
- **FR-006**: The AI song flow MUST treat a plan key that differs from the person's stated key as a divergence (field
  `key`) at review, before generate: announced, the brief's key kept, the plan's key adopted only on the person's explicit
  choice, and the decision recorded with the adoption like tempo and metre. Nothing is sent again by itself. A key that
  nobody stated stays the plan's to decide (MG-1280 amendment 001).
- **FR-007**: The phrase-end report MUST list, per planned phrase end, the section, bar and beat, the track, and the two
  flags `long_note` and `arrival` with a short reason each, through `midigenesis mgl phrase-ends PLAN [--json]`
  (schema `mg.phrase_ends/1`), exiting 0 whenever the plan compiles.
- **FR-008**: The phrase-end report MUST NOT be a pass rule, a score or a metric registry row, and MUST cite its sources
  in its contract.
- **FR-009**: Every new diagnostic code MUST be registered in the diagnostic code registry with a stable code and name.
- **FR-010**: Old `.mgl` files MUST load and compile byte-identically; no grammar change is made.
- **FR-012**: The parity corpus MUST be a fixed manifest (guide examples, MGL fixtures, planted engine-limit plans).
- **FR-011**: Tests MUST make no provider call and no spend; the planner reply is a planted mock.

### Key Entities

- **Silent span**: first bar, last bar (8 bars), song-level, hint flag.
- **Brief comparison row**: field (key, tempo, metre), brief value, plan value, status.
- **Phrase end**: section, bar, beat, track, `long_note` (bool, reason), `arrival` (bool, reason).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A planted silent 8-bar span is flagged in 100% of runs; a span with one onset is never flagged.
- **SC-002**: 0 plans of the parity corpus pass validation with lint and then fail compile on an engine precondition.
- **SC-003**: In 0 of the planted cases does a plan key that contradicts the stated key reach the generated song without
  the person's choice; `mgl validate --brief` exits 5 on every planted key, tempo or metre contradiction.
- **SC-004**: The phrase-end report gives the expected two flags on every planted phrase end and never changes an exit
  code or a count.
- **SC-005**: All existing MGL, CLI and MCP song outputs for songs without a silent span stay byte-identical; the only
  changed golden text is the song-flags output schema (its description and item bound), regenerated in the same change.

## Assumptions

- The song's bar map (meter changes included) comes from the compiled composition.
- The AI flow's brief (composer brief) states key and metre through its prompt and fields as the brief read-back
  (MG-3329) reads them; the pre-check uses that read-back's stated values only.
- Research owns the source register entry for the phrase-end definition.

## Notes

- Proposed split (estimate over 3 hours): MG-1966 keeps AC-1 and AC-3; AC-4 (brief pre-check) and AC-5 (phrase-end
  report) are proposed as separate ids. Until the lead splits, all four stay here.
- No metric registry row and no CHART change: decision 325 is respected.
