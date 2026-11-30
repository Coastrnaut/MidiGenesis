# Feature Specification: MG-210 Counterpoint specialist

**Feature Branch**: `worktree-agent-a5a5dbbd49e42b48b` (spec directory `210-mg-210-counterpoint-specialist`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-210 Counterpoint specialist: Compose independent voices with controlled dissonance. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Configurable style constraints and no unintended crossings. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blocker (symbolic, offline, deterministic; provider optional and exercised only with the scripted mock).

- Q: Which voice pairs are reviewed by default? → A: Every pair of single-line tracks (at most one sounding note at any instant, at least one note) that are not drum or percussion tracks, in track order, plus every two-voice track (at most two sounding notes, at least one instant with two). Options may name tracks to restrict the review; a named track with more than two simultaneous notes yields `cp.texture`. The higher-sounding track of a pair (by mean pitch) is the upper voice.
- Q: How is a two-voice track split into voices? → A: Notes in (start, pitch) order are assigned to one of two voices. A voice is free when its last note has ended. One free voice takes the note; when both are free, an empty voice takes it only if the other voice's last pitch is more than a fifth (7 semitones) away; otherwise the nearer last pitch wins; two notes starting together are paired with the assignment of least total movement (ties: higher note to the voice with the higher last pitch). After splitting, the voice with the higher mean pitch is the upper voice. A third simultaneous note makes the track not two-voice.
- Q: What exactly are a simultaneity, a dissonance, a strong beat and a prepared suspension? → A: A simultaneity is each onset tick of either voice at which both voices sound; its interval is upper minus lower pitch (negative = crossing). Dissonant: interval class (|interval| mod 12) in {1, 2, 5, 6, 10, 11} (the perfect fourth counts as dissonant in two voices); consonant: {0, 3, 4, 7, 8, 9}. Strong: tick in bar 0, or half bar when the meter numerator is even and at least 4. A strong-beat dissonance is a prepared suspension when exactly one voice starts at the tick, the other voice's note began earlier and its next note falls by 1 or 2 semitones. A weak-beat dissonance is stepwise when each voice starting at the tick moves to and from it by at most 2 semitones (a missing neighbour counts as stepwise). Parallel perfects: between consecutive simultaneities where both voices changed pitch in the same direction and both interval classes are 0 or both are 7. Similar run: consecutive simultaneity transitions where both voices move in the same direction.
- Q: What are the style presets and their limits? → A: `species`: crossings forbidden, parallel perfects forbidden, strong-beat dissonance only as prepared suspension, weak-beat dissonance stepwise, dissonance ceiling 0.35, spacing at most 19 semitones, similar run at most 3. `free`: crossings forbidden, parallel perfects forbidden, strong-beat dissonance allowed, weak-beat dissonance unrestricted, ceiling 0.5, spacing at most 24, similar run at most 5. Every field can be overridden; ceiling must be 0..1, spacing 1..48, run 1..64. Default style `species`.
- Q: How are candidates ordered, scored and kept distinct? → A: Strategies: registered strategies of category `counterpoint` or `canon` whose roles include the track's role, in catalog order rotated by the seed (or an explicit list, each checked). Attempts pair strategies round-robin with seeds ctx.seed, ctx.seed+1, ... (at most 4 x candidates). A candidate needs a two-voice section with at least 4 simultaneities and zero style violations. score = 0.4 x contrary-motion share + 0.3 x rhythmic independence + 0.3 x (1 - dissonance share / ceiling, clamped to 0..1; 1 when the ceiling is 0). Rhythmic independence = onsets of only one voice / all distinct onsets. Ties keep attempt order. Distinct: Jaccard distance over (tick, pitch) notes at least 0.1 from the current part and from every kept candidate.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Counterpoint review of voice pairs (Priority: P1)

The producer asks the counterpoint specialist to check how the voices of a composition move against each other.
The specialist looks at voice pairs: two single-line tracks heard together, and two-voice tracks (such as a
piano or string track playing two lines at once) whose notes it separates into an upper and a lower voice. For
every pair it reports, linked to bar and track(s):

- **crossings**: moments where the upper voice sounds below the lower voice;
- **parallel perfect intervals**: both voices moving in the same direction from a fifth to a fifth or from an
  octave (or unison) to an octave;
- **dissonance treatment**: dissonances on strong beats that are not prepared suspensions, and weak-beat
  dissonances that are not entered and left by step;
- **dissonance amount**: the share of dissonant simultaneities against the style's ceiling;
- **spacing**: voices further apart than the style allows;
- **similar motion runs**: too many consecutive similar-motion steps;
- **independence**: the share of contrary motion and of onsets not shared by both voices (informational).

The rules come from a named style (strict "species" or looser "free") whose every constraint can be overridden.

**Why this priority**: This is the acceptance: "configurable style constraints and no unintended crossings".

**Independent Test**: on a hand-built two-track score, each problem kind above is reported in its bar. The same
crossing is a warning under the default style and an informational, allowed finding when crossings are enabled. A
correct hand-built note-against-note passage produces no findings.

**Acceptance Scenarios**:

1. **Given** a snapshot, **Then** every finding names its bar, its voice pair and its tracks.
2. **Given** a score with no voice pair, **Then** the review says so (`orch.cp.no_voices`).
3. **Given** a track sounding more than two notes at once, **Then** it is not split; when it is named explicitly the review reports it (`cp.texture`).

---

### User Story 2 - Compose independent two-voice passages under a style (Priority: P1)

The producer asks for counterpoint candidates for one track and section under a style. The specialist tries the
catalog counterpoint and canon strategies that suit the track, each on a private copy of the project, and keeps a
candidate only when its two voices satisfy every constraint of the style: no crossing unless the style allows it,
no parallel perfects when forbidden, dissonances treated as required and within the ceiling, spacing and similar
motion within the limits, and never more than two voices at once. Candidates are distinct, deterministic per seed,
and ranked by voice independence and controlled dissonance.

**Why this priority**: This is the generation side: "compose independent voices with controlled dissonance".

**Independent Test**: every returned candidate, re-checked by an independent oracle in the test, has zero
crossings and zero parallel perfects and a dissonance share at or below the ceiling; a stricter ceiling never
returns a candidate above it; an impossible style (ceiling 0 with mandatory dissonant strategies only) is refused
with the drop reasons.

**Acceptance Scenarios**:

1. **Given** the same seed, **Then** the candidates are identical.
2. **Given** a style override, **Then** the override changes which candidates survive exactly as the rule says.
3. **Given** an unknown style, track, section or strategy, **Then** the request is refused (`orch.cp.bad_request`).

---

### User Story 3 - Locks and proposals (Priority: P2)

A locked track or section is refused with `orch.cp.locked`. Locked notes survive every dry run and approval.
A chosen candidate becomes an MG-202 transaction proposal authored by `counterpoint_specialist`; nothing changes
before the user approves, and the approved section equals the dry run.

### User Story 4 - Optional provider commentary (Priority: P3)

As for the earlier specialists: an optional, bounded and minimized commentary over the symbolic findings. Invalid
answers fall back to the offline result, and mock providers are labelled honestly.

### Edge Cases

- A pair where the voices never sound together: no simultaneity findings, independence reported as unknown (0 simultaneities).
- A two-voice track whose voices start one after another (imitation): voices are separated by continuity, so the later entry forms its own voice.
- Candidates outside 1..8, an unknown style, a non-counterpoint strategy, a ceiling outside 0..1 or a negative limit: `orch.cp.bad_request`.
- Locked notes inside the regenerated section are kept as they are; if they make a third simultaneous voice or break a rule, the candidate is dropped with that reason.
- No candidate passes within the attempt bound: `orch.cp.infeasible`, with every drop reason.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The review MUST report crossings, parallel perfects, strong- and weak-beat dissonance treatment, dissonance share, spacing and similar-motion runs for every voice pair, each linked to bar and tracks, plus independence measures.
- **FR-002**: Styles MUST be named ("species", "free") with every constraint overridable; crossings MUST be warnings unless the style allows them, in which case they are informational and marked allowed.
- **FR-003**: Voice pairs MUST be single-line track pairs and two-voice tracks split into an upper and a lower voice by continuity; tracks with more than two simultaneous notes are not split.
- **FR-004**: Candidates MUST come only from registered counterpoint and canon strategies suiting the track, be dry-run on private copies, satisfy every style constraint with zero violations, be deterministic per seed and distinct, at most 8 returned and at most 4 x candidates attempts.
- **FR-005**: Locked tracks and sections MUST be refused and locked notes MUST survive (MG-202 lock invariant on every dry run).
- **FR-006**: Candidates MUST become MG-202 transaction proposals authored by `counterpoint_specialist`.
- **FR-007**: Provider use MUST follow the MG-203 policy (optional, bounded, minimized, mock labelled).

### Key Entities

- **Counterpoint style**: name, crossings allowed, parallel perfects forbidden, strong-beat dissonance rule, weak-beat step rule, dissonance ceiling, maximum spacing, maximum similar-motion run.
- **Voice pair**: upper and lower voice (track and part), simultaneities, measures (crossings, parallels, dissonance share, contrary share, rhythmic independence).
- **Counterpoint review**: pairs, findings, summary, provenance.
- **Counterpoint request / candidate**: track, section, style, candidates, optional strategies; candidate id, strategy, seed, measures, score, rationale, transaction.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of returned candidates in the tests have zero crossings (default style) and zero parallel perfects by an independent recount.
- **SC-002**: 100% of returned candidates have a dissonance share at or below the requested ceiling; an impossible style is refused.
- **SC-003**: Every hand-built problem kind is reported in its bar; the correct passage yields zero findings; enabling crossings turns the crossing warning into an allowed informational finding.
- **SC-004**: 0 locked notes change in any dry run or approval; existing Debug, Release and core-only suites keep passing.

## Assumptions

- Rules follow the general species-counterpoint pedagogy recorded in the register (S001 Fux; S002 Huron for voice-leading and crossing perception; S061 for voice separation of homogeneous timbres). Thresholds are original defaults, not claims about any historical style.
- Only two-voice texture is in scope; three or more voices, counter-melodies written against an existing track and fugal analysis are non-goals.
- Candidates come from the project's own catalog strategies; no exercise, melody or artist style is copied.
