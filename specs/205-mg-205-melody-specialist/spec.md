# Feature Specification: MG-205 Melody specialist

**Feature Branch**: `worktree-agent-a57c2f0b3686466cf` (spec directory `205-mg-205-melody-specialist`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-205 Melody specialist: Generate hooks, phrase arcs, contrasting themes and exact-note candidates. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Motif preservation and constrained revision. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blocker (symbolic, offline, deterministic; provider optional and exercised only with the scripted mock).

- Q: Which scale degree is the reference for generation? → A: Degree 0 is the tonic pitch nearest to the lower third of the requested range. Degrees are mapped through the key's scale, so every generated pitch is in the scale. For arcs, the final tonic is degree 0, or degree 7 when degree 0 lies below the range.
- Q: How are rhythms built? → A: Beat by beat from a small original cell vocabulary (whole beat, two halves, dotted, short-short-long), weighted by a density bias. Hooks and arcs end on a whole beat, and a trailing value shorter than half a beat is merged into the previous note. Contrasts use whole or double beats against a dense theme (more than one note per beat) and half or quarter beats otherwise, and always total the theme's length.
- Q: How is a candidate scored? → A: score = 0.5 x mean MG-225 expectancy of notes 2..n + 0.3 x leap-recovery rate (leaps over 4 semitones followed by a step of at most 2 semitones in the opposite direction) + 0.2 x stable ending (tonic, third or fifth degree), rounded to 4 decimals. Ties keep generation order.
- Q: What does "head preserved" mean for the helper and for revision? → A: The helper accepts the first k notes when lengths and rest positions are equal and successive intervals are equal (so transposition is allowed). Revision keeps the head notes exactly.
- Q: How does a proposal reach the score, and what if the theme's track is locked? → A: As one MG-159 replace_motif operation (pitch names, with "r" for rests, and durations) on the named theme, authored by `melody_specialist`. MGL re-tiles the theme tracks and keeps locked notes. A locked track makes MGL refuse, which the state reports as `orch.state.mgl` with nothing changed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Exact-note melodic candidates (Priority: P1)

A producer asks the melody specialist for ideas in a key, meter and range. The specialist returns several distinct
candidates of each kind as exact notes (pitch names and note values) that can drop straight into an MGL theme:

- **Hooks**: one or two bars, mostly stepwise with recovered leaps, ending on a stable degree.
- **Phrase arcs**: two to four bars with a single highest note between 50% and 80% of the way through, ending on the
  tonic.
- **Contrasting themes**: against a given theme, opposite contour direction, at least 1.5 times different note
  density, and a register centre at least 3 semitones away.

Every candidate carries a motif identity, an expectancy score, a leap-recovery rate, its apex and range, a ranking
score and a rationale. The same request and seed give the same candidates.

**Why this priority**: Exact, explained candidates are what the lead composer and the user choose from; they
replace the lead composer's placeholder hook.

**Independent Test**: G major, 4/4, range C4..C6. Every hook fills exactly one bar, stays in key and range and ends
on G, B or D. Every arc has one apex in the 50-80% window and ends on G. Contrasts against a rising eighth-note
theme have non-positive contour correlation, at least 1.5x lower density and a centre at least 3 semitones away.

**Acceptance Scenarios**:

1. **Given** a request, **Then** the candidates are distinct, ranked by score, in range and in the scale (contrasts: in range), and their lengths equal the requested bars.
2. **Given** the same seed, **Then** the candidates are identical; a different seed changes them.

---

### User Story 2 - Constrained revision with motif preservation (Priority: P1)

The user asks the specialist to revise an existing theme under constraints:

- certain note positions are locked and must stay exactly as they are;
- the opening k notes (the head motif) must be preserved as intervals and rhythm;
- every note must stay within the range and in the scale;
- no leap may exceed a limit;
- the theme may be asked to end on the tonic;
- the highest note may be asked to rise by a number of scale steps.

Each candidate is verified against every constraint before it is returned, and none is identical to the original.
If the constraints cannot all be met (for example a locked last note that is not the tonic when a tonic ending is
required), the specialist explains which constraint blocks the revision instead of returning something that breaks
it.

**Why this priority**: This is the feature's acceptance: "motif preservation and constrained revision".

**Independent Test**: revising G4 B4 D5 C5 B4 A4 G4 F#4 with positions 3 and 5 locked, a 3-note head, a tonic
ending, leaps of at most 7 semitones and the apex raised one step. In every candidate positions 3 and 5 and the head
are identical, all lengths are unchanged, the last note is G, the apex exceeds D5, every note is in G major and every
leap is at most 7.

**Acceptance Scenarios**:

1. **Given** feasible constraints, **Then** every candidate satisfies all of them.
2. **Given** a locked non-tonic last note with a tonic ending required, **Then** the revision is refused with an explanation naming the tonic.
3. **Given** locked or preserved neighbours that already leap beyond the limit, **Then** the revision is refused with an explanation naming the leap.
4. **Given** every note locked or preserved and a raised apex requested, **Then** the revision is refused.

---

### User Story 3 - Proposals through the composition state (Priority: P2)

A chosen candidate becomes an MGL motif replacement proposal for a named theme, authored by `melody_specialist`,
staged and applied only after user approval. Phrases built on the theme follow the new motif. Locked notes in tracks
that play the theme survive, and a locked track refuses the proposal.

**Acceptance Scenarios**:

1. **Given** an approved proposal, **Then** the theme's identity equals the candidate's identity and the dependent phrase's identity changes.
2. **Given** a locked note in a theme track, **Then** it is unchanged after the approved proposal.
3. **Given** a locked theme track, **Then** staging is refused and the state is unchanged.

---

### User Story 4 - Optional provider hooks (Priority: P3)

With an enabled provider, the specialist may ask for up to four hook ideas expressed as scale degrees and note
values. The request is symbolic and minimized and is a single bounded call. Ideas are validated: they must fill the
bars exactly, use degrees -7..14 and stay in range. Valid ideas are scored like offline candidates and marked with
their source. Invalid answers fall back to the offline candidates, and the reason is recorded. Provenance labels mock
providers as not real models.

### Edge Cases

- Invalid requests (range narrower than an octave or wider than four, unknown scale, bars outside 1..2 for hooks or 2..4 for arcs, more than 16 candidates) are refused with `orch.melody.bad_request`.
- A theme with fewer than two pitched notes cannot be contrasted (`orch.melody.bad_theme`).
- Rests in a theme stay rests during revision.
- When no candidate fits (for example an arc that cannot reach a single apex within the range), the result is `orch.melody.infeasible` with a reason.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Hooks, phrase arcs and contrasting themes MUST be generated as exact notes (MIDI pitch, rational length) together with MGL pitch names and durations, a motif identity (MG-153), expectancy (MG-225 model), leap recovery, apex index, range, score and rationale.
- **FR-002**: The constraints of each candidate kind (FR-001, US1) MUST be verified before a candidate is returned.
- **FR-003**: Candidates MUST be deterministic per seed, deduplicated by identity and ranked by score; at most 16 are returned.
- **FR-004**: Revision MUST keep locked positions exactly, keep the head motif, keep all lengths, keep rests, keep free notes in range and scale, respect the leap limit and apply the optional tonic ending and apex raise. Every candidate MUST be verified and must differ from the original.
- **FR-005**: Infeasible revisions MUST be refused with an explanation naming the blocking constraint.
- **FR-006**: Motif relation helpers MUST be provided: head preserved (k notes, intervals and lengths), locked positions preserved, contour correlation (-1..1).
- **FR-007**: A candidate MUST be convertible into an MG-202 transaction proposal (MGL motif replacement) authored by `melody_specialist`; the state's lock and approval rules apply.
- **FR-008**: Provider hooks MUST follow the MG-203 provider policy and be validated before use.

### Key Entities

- **Melody request**: key, meter, range, bars, number of candidates.
- **Melody candidate**: see FR-001, plus kind and source (offline, mock or model).
- **Revision constraints**: locked positions, preserved head length, tonic ending, leap limit, apex raise.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of returned candidates in the test suite satisfy their kind's constraints.
- **SC-002**: 100% of revision candidates keep the locked notes and the head motif exactly, and every infeasible case is refused with a reason.
- **SC-003**: 0 locked score notes change when a proposal is applied, and locked theme tracks refuse proposals.
- **SC-004**: Existing Debug, Release and core-only suites keep passing.

## Assumptions

- Melody generation is symbolic and works in scale degrees of the key's scale; chromatic passing notes are out of scope (MG-222/MG-225 strategies cover broader generation).
- Rhythm changes during revision are out of scope: lengths are always kept, which also preserves the theme's identity in time.
- Sources from the register: S004 and S005 (implication-realization, gap-fill), S003 and S006 (expectation). The rules and patterns are original; no melody or corpus is used.
