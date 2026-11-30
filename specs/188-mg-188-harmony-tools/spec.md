# Feature Specification: MG-188 Harmony tools

**Feature Branch**: `worktree-agent-a1868057dddcdd166` (spec directory `188-mg-188-harmony-tools`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-188 Harmony tools: Expose chord generation, voicing, modulation, substitution and cadence planning. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Known examples and lock refusal. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blockers.

- Q: What are the tools, classes and capabilities? → A: Read-only (`catalog.read`): `harmony.progression`, `harmony.voicing`,
  `harmony.modulation`, `harmony.substitute`, `harmony.cadence`. Candidate write (`candidate.write`, `score.read`):
  `harmony.apply`.
- Q: Which styles and cadence names are accepted? → A: `style` enum `pop`, `classical`, `jazz`, `trance`, `ambient`, `modal`
  (the theory library's grammars; default `pop`); `cadence` enum `authentic`, `half`, `plagal`, `deceptive`, `none` (default
  `authentic`). A grammar that cannot form the requested cadence is refused (`grammar.no_cadence`). Minor grammars are used when
  the key's scale has a minor third.
- Q: How is a plan-declared lock enforced for `harmony.apply`? → A: In two layers. (1) Before building the transaction the tool
  refuses any revision whose bar lies in a `LOCK BAR(S)` range of that harmony in the plan (`mcp.harmony.locked_bar`). (2) The
  transaction engine refuses changes to chord events locked in the score (`mgl.tx.locked_chord`). Tests exercise both: a plan
  lock range, and a score chord locked in the session's open project. Whether a compiled plan lock alone makes the engine refuse
  is observed and recorded as evidence, without changing the engine.
- Q: What does the voicing tool accept? → A: `chords` (1..64; symbols or roman numerals in `key`), optional `voices` (2..6
  ranges `{low, high}`, default the theory defaults bass→soprano 48..64, 55..69, 60..74, 64..79), `forbid_crossing` (default
  true), `max_spacing` 1..24 (default 12), `require_root` (default true). Output: per chord the symbol, pitches (low→high),
  pitch-class names and movement from the previous voicing; `total_movement`.
- Q: What bounds apply? → A: progressions 1..64 bars (bars divisible by `bars_per_chord` 1..8); substitution input 1..64 romans
  with `locked` indices < length; `probability` 0..1; modulation keys must differ (`mcp.harmony.same_key`); apply 1..64
  revisions of 1..4 chords each, bars 1..10 000; every result <= 256 KiB.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Plan harmony with music-theory tools (Priority: P1)

Claude, helping a user write a song, asks for a chord progression in a key and style with a chosen ending, voices a progression
for four parts with smooth voice leading, plans a modulation from one key to another, proposes chord substitutions that leave
chosen chords untouched, and plans a cadence of a requested type. Each answer is musical data (roman numerals, chord symbols,
pitches) with the reasoning labels the theory library provides (functions, rules, cadence types), produced deterministically
from an explicit seed where randomness is involved.

**Why this priority**: These are the harmony operations named in the feature; they make the model's harmonic suggestions
grounded in the project's theory library rather than guessed.

**Independent Test**: Run each tool on textbook examples with independently known answers (C major roman numerals, a pivot
modulation C→G through the C chord, a direct modulation to a distant key, cadence types of classic chord pairs, substitutions
respecting locked chords, voicings containing exactly the chord tones).

**Acceptance Scenarios**:

1. **Given** C major and a progression request ending in an authentic cadence, **Then** the progression's chords are spelled
   correctly in C (I=C, ii=Dm, IV=F, V=G, vi=Am …) and its last two chords form an authentic cadence (dominant → tonic).
2. **Given** C major → G major, **Then** the plan is a pivot modulation through a chord common to both keys that is a
   pre-dominant in G, ending V7 → I in G (D7 → G); **given** C major → F# major, **then** the plan is direct, ending C#7 → F#.
3. **Given** a cadence plan request of type half, plagal, deceptive or authentic, **Then** the returned ending has the
   textbook shape (… → V; IV → I; V → vi; V → I) and is labelled with that type.
4. **Given** a progression and locked positions, **When** substitutions are requested, **Then** locked chords are never
   changed and every substitution names its rule.
5. **Given** chords to voice, **Then** each voicing contains only chord tones, includes the root (when required), respects the
   voice ranges and the reported total movement equals the sum of voice movements.

---

### User Story 2 - Revise a project's chords as a candidate, never over locks (Priority: P1)

Claude proposes new chords for bars of a harmony in an opened project. The change becomes a temporary candidate (MG-185) made by
the transactional change mechanism; locked chords — whether locked in the score or declared locked in the plan — and stale
revisions are refused, and nothing is written to disk.

**Why this priority**: "Lock refusal" is the acceptance; harmony edits are the most common structural change.

**Independent Test**: Revise unlocked bars (candidate created, project unchanged); revise a bar whose chord is locked in the
score; revise a bar declared locked in the plan; use a stale revision — each refusal stores no candidate.

**Acceptance Scenarios**:

1. **Given** an unlocked bar, **When** a revision is applied, **Then** a candidate holds the new chord at that bar and the
   project is unchanged.
2. **Given** a bar whose chord is locked (in the score or by a plan lock range), **Then** the revision is refused with a
   typed lock code and no candidate is stored.
3. **Given** several revisions in one request where one targets a locked bar, **Then** none is applied (all or nothing).

### Edge Cases

- Unknown genre/style, scale, chord or roman numeral: typed refusal naming the argument.
- Voicing impossible within the ranges: typed refusal (no partial voicing).
- Modulation to the same key: refused as a no-op request.
- Substitution with every chord locked: no substitutions, progression unchanged.
- Harmony revision on a bar inside a repeat group, an unknown harmony or a bar beyond the progression: transaction refusal.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A progression tool MUST generate chord progressions from a style grammar for a key, length, chord duration and
  ending cadence with an explicit seed, returning roman numerals, chord symbols in the key, pitch classes, harmonic function
  and any labelled intentional exceptions.
- **FR-002**: A voicing tool MUST voice a sequence of chords for configurable voice ranges with minimal total movement and report
  each voicing's pitches and the total movement.
- **FR-003**: A modulation tool MUST plan a modulation between two keys (pivot when a common chord exists, otherwise direct),
  returning the chords before and after the boundary in both roman numerals and symbols, the pivot chord and the method.
- **FR-004**: A substitution tool MUST propose substitutions on a roman-numeral progression with selectable rule families and
  locked positions that are never changed, reporting every substitution with its rule; seeded.
- **FR-005**: A cadence tool MUST plan an ending of a requested cadence type and report the type the ending actually forms.
- **FR-006**: A harmony revision tool MUST create a workspace candidate from one or more bar revisions of a named plan harmony
  only through the transactional change mechanism (all or nothing, base revision checked), and MUST refuse revisions of bars whose
  chords are locked in the score or declared locked in the plan.
- **FR-007**: Theory tools MUST be read-only and deterministic for identical inputs; the revision tool MUST be a candidate write;
  no tool has shell, file, network or process capability; results are bounded.

### Key Entities

- **Progression step**: roman numeral, bars, chord symbol, root, pitch classes, function, exception flag and note.
- **Voicing**: chord, pitches low to high, movement from the previous voicing.
- **Modulation plan**: method, pivot, chords before/after (roman + symbol).
- **Substitution record**: position, from, to, rule.
- **Harmony revision**: harmony name, bar (1-based over the expanded progression), chords for the bar.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of at least 12 known textbook examples (spellings, modulation methods and pivots, cadence shapes, voicing tone
  content) give the expected answers.
- **SC-002**: 100% of revisions touching a locked chord (score lock or plan lock) are refused with no candidate stored; unlocked
  revisions produce a candidate with the project unchanged.
- **SC-003**: Identical requests return identical results; all results are at most 256 KiB; existing tests stay green in Debug,
  Release and core-only builds.

## Non-goals

- No new harmony algorithms, no audio, no automatic re-voicing of existing tracks, no saving candidates to disk (MG-194), no
  changes to the MGL transaction engine.

## Assumptions

- MG-183..MG-187 exist; the theory library (grammars, voice leading, substitutions, modulation, cadence classification) and the
  MGL transaction `revise_chord` are reused unchanged.
