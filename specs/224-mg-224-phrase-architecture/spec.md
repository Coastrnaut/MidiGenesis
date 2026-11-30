# Feature Specification: MG-224 Phrase architecture

**Feature Branch**: `worktree-agent-ab447a3fe205dd9b9` (spec directory `224-mg-224-phrase-architecture`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-224 Phrase architecture: Implement sentence form, period with contrasting consequent, compound period, rounded phrase, sequence-to-cadence, antecedent expansion, elision and phrase truncation. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Eight distinguishable phrase structures with phrase-length and cadence tests. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals.

- Q: What are the exact unit layouts (u = unit bars)? → A: Sentence BI u, Rep u, Cont u, Cad u (PAC). Contrasting period BI u, CI u (HC) | new idea u, Cad u (PAC). Compound period: sentence ending HC | sentence ending PAC. Rounded A u, B u (HC), Return u (PAC). Sequence model u, seq -1 u, seq -2 u, Cad u (PAC). Antecedent expansion BI u, CI u, Ext u (HC) | BI u, Cad u (PAC). Elision BI u, Cad u-1 | elided bar starts BI u (tonic first), Cad u (PAC); phrases 2u and 2u share one bar. Truncation BI u, CI u (HC) | BI u, Cad u-1 (PAC) for u >= 2, Cad 1 for u = 1.
- Q: How is a plan tiled over a longer request? → A: Plans repeat back-to-back from the start bar with fresh material per repetition drawn from the same seeded stream; the last repetition is clipped at the span end.
- Q: How is the cadence note's octave chosen? → A: The target degree nearest to the preceding note; for authentic cadences the preceding note becomes the scale step above or below the target, whichever is nearer to its original pitch.
- Q: What does a continuation do with the basic idea? → A: It fragments the first half of the basic idea and states it twice, the second time one scale step lower.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Ask for a named phrase structure and get its plan (Priority: P1)

A composer or the planner asks for one of eight classical phrase structures with a unit size (the
length of a basic idea in bars). They receive a plan listing each unit's formal function (basic
idea, repetition, contrasting idea, continuation, sequence, extension, return, cadential), its bars,
the material it uses, the phrases with their lengths, and the cadences (half or authentic) with the
bar where each lands, including elided cadences that start the next phrase.

**Why this priority**: Phrase form is the backbone of a coherent melody; plans are also what the
LLM planner and the MGL compiler will reference.

**Independent Test**: For every structure and unit size 1-3, the plan's total length, phrase lengths,
cadence types and unit functions equal the documented table; the eight plans have pairwise
different signatures.

**Acceptance Scenarios**:

1. **Given** unit size 2, **When** plans are built, **Then** totals are sentence 8, contrasting period 8, compound period 16, rounded phrase 6, sequence-to-cadence 8, antecedent expansion 10, elision 7 (two 4-bar phrases sharing a bar), truncation 7 (4 + 3).
2. **Given** a unit size outside 1..4, **When** a plan is requested, **Then** the typed failure `phrase.bad_param` is returned.

### User Story 2 - Melodies that realise the plan with audible cadences (Priority: P1)

The plan is realised as a melody in the current key, metre and register: the material relations
hold (exact repetition in a sentence, the consequent of a compound period restarting with the basic
idea, a descending sequence, a return of the opening in the rounded phrase) and every cadence lands:
an authentic cadence is the tonic on the cadence bar's downbeat approached by step, a half cadence is
the dominant degree; non-elided cadence notes fill their bar, an elided cadence note lasts one beat
and the next phrase continues in the same bar.

**Why this priority**: Cadences define phrase boundaries; without them the structures are not
distinguishable by ear or by test.

**Independent Test**: Realise each structure (seeds 1..5, five contexts) and check every cadence
point and material relation; validate key, register and span.

**Acceptance Scenarios**:

1. **Given** the sentence plan, **When** realised, **Then** bars 3-4 repeat bars 1-2 exactly and bar 8 holds the tonic approached by step.
2. **Given** the elision plan, **When** realised, **Then** bar 4 starts with a one-beat tonic approached by step and further notes follow in bar 4.

### User Story 3 - Eight catalog strategies (Priority: P2)

Each structure is a catalog strategy that tiles its plan over the requested bars.

**Independent Test**: The eight strategies are registered, valid on fixtures, deterministic, varied
across seeds, and each structure's cadence-and-material predicate holds for its own output and fails
for the other seven and for the existing phrase-pair strategies on at least one seed.

### Edge Cases

- Requested bars shorter than the plan: the plan is clipped at the span end (no partial cadence is invented).
- Unit size 1: units of one bar; units that would have zero length are omitted (e.g. elision's first cadential approach).
- Metres 3/4 and 6/8: cadence notes still begin on the bar downbeat and fill the bar.
- No harmony: material uses tonic-triad anchors.
- Register without a tonic or dominant pitch: `phrase.infeasible`.
- A half-cadence bar directly followed by the authentic-cadence bar (rounded phrase and truncation at unit size 1): the half-cadence note is protected, so the authentic cadence arrives V-I by leap instead of by step.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST build plans for eight structures: sentence, period with contrasting consequent, compound period, rounded phrase, sequence-to-cadence, antecedent expansion, elision and phrase truncation, parameterised by unit size 1..4 bars.
- **FR-002**: Plans MUST list contiguous units (function, start bar, bars, material, transposition, cadence) and phrases (start bar, bars, cadence); elided phrases overlap by exactly one bar.
- **FR-003**: Realisation MUST place authentic cadences as the tonic on the downbeat of the cadence bar approached by a scale step, and half cadences as the dominant degree on that downbeat; non-elided cadence notes last the whole bar; elided cadence notes last one beat.
- **FR-004**: Realisation MUST honour material relations: repetition is exact, sequence units are the model transposed down one and two scale steps, the compound-period consequent restarts with the basic idea, the contrasting consequent does not, the rounded phrase returns to its opening, the expansion unit is the contrasting idea one step lower.
- **FR-005**: Eight catalog strategies (`phrase_sentence`, `phrase_contrasting_period`, `phrase_compound_period`, `phrase_rounded`, `phrase_sequence_to_cadence`, `phrase_antecedent_expansion`, `phrase_elision`, `phrase_truncation`) MUST be registered with ID, version, provenance, role, `unit_bars` parameter and seed.
- **FR-006**: Errors MUST be typed (`phrase.bad_param`, `phrase.infeasible`); the core stays Qt-free; baseline and earlier round-2 fixtures stay unchanged.

### Key Entities

- **Phrase plan**: structure, total bars, units, phrases, cadence points.
- **Unit**: formal function, start bar, bars, material id, transposition (scale steps), end cadence, elided flag.

## Success Criteria *(mandatory)*

- **SC-001**: 8 structures x 3 unit sizes: plan totals, phrase lengths and cadence sequences match the documented table (24/24).
- **SC-002**: 8 plan signatures pairwise distinct for every unit size.
- **SC-003**: 100% of cadence points and material relations hold across 8 structures x 5 seeds x 5 contexts.
- **SC-004**: Distinctness predicate matrix diagonal over the 8 new strategies plus 3 existing phrase strategies.
- **SC-005**: Catalog 137 -> 145, 0 aliases, 118/118 baseline fingerprints unchanged.

## Assumptions

- Cadences are melodic (scale-degree goals); the plan records the recommended cadence harmony (V for half, V-I for authentic) as metadata for the harmony engine, which this feature does not change.
- Provenance: Caplin, *Classical Form* (1998) and Schoenberg, *Fundamentals of Musical Composition* (1967) phrase typology; Rothstein, *Phrase Rhythm in Tonal Music* (1989) for expansion, elision and truncation. Concepts only.
- Non-goals: harmonic generation, form above phrase level (MG-247+), user-interface work.
