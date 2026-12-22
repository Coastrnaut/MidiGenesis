# Feature Specification: Vary a theme in one section, and label melody candidate scores (MG-2370)

**Feature Branch**: `feat/spec-ahead-5` (spec directory `2370-mg-2370-extends-mg-205-melody-specialist`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-2370 (R8-097), rule-8 extension of the passed MG-205 melody specialist, started under owner decisions 311
and 323 (group R7-G062, evaluation). AC-1: vary a theme in one section without forking it @ plan.themes (test
backlog.r8_097.ac01). AC-2 (research_a R-IDEA-6584): the "model estimate, not listening" labelling of melody candidates
is not asserted, and ranking is checked only as a non-increasing score, not by its expectancy and leap-recovery parts.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

Autonomous run: answers are documented reversible defaults chosen under the owner's standing instruction, not owner approvals.

- Q: What is the written form of a varied override theme? → A: `IN <section> { THEME <name> <transform>... }`, the transform words and arguments a phrase item takes (`PHRASE A { MAIN TRANSPOSE 5 }`); in MGL JSON `overrides[k].theme_transforms`, the same objects as `phrases[*].items[*].transforms`.
- Q: Does FOLLOW HARMONY (MG-620) apply to the varied material? → A: Yes, after the override transforms, as it applies to any theme cell today.
- Q: What does the motif provenance of varied notes say? → A: The base theme's motif id, as for a transformed phrase item; the cell origin is `theme:<name>` with the transform list appended in written form (for example `theme:MAIN TRANSPOSE 5`), so readers can tell the varied cell.
- Q: Where does the score basis label appear? → A: On every `MelodyCandidate` as a new field `score_basis` (constant text "model estimate, not listening"); it is not added to the proposal rationale, so stored and new proposal texts match today's.
- Q: Where do the tests live? → A: AC-1 as a core test `backlog.r8_097.ac01` (compile in code, Qt-free); AC-2 as `backlog.r8_097.ac02`, a new slot `scoreBasisAndComponents` in tests/unit/test_orch_melody.cpp run through mg_qt_tests.

## Background

A plan can play a different theme in one section (`IN CHORUS { THEME HOOK }`, MG-617), and a phrase item can carry
transforms (`PHRASE A { MAIN TRANSPOSE 5 }`, MG-153). To play the main theme varied in only one section, a writer must
today fork it: declare a new phrase or theme just for that section. The melody specialist scores its candidates with a
model (MG-225 expectancy, leap recovery and a stable ending), but nothing says on the candidate that this is a model
estimate and not a listening judgement, and no test checks that the score is made of those parts.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Vary the theme in one section (Priority: P1)

A writer adds `IN CHORUS { THEME MAIN TRANSPOSE 5 }` to the lead track. The chorus plays the main theme a fourth up;
every other section plays it as written; the plan declares no new theme or phrase.

**Why this priority**: AC-1.

**Independent Test**: compile the plan with and without the override transform: the chorus notes are the main theme's
notes moved by +5 semitones; the verse notes are unchanged; the theme and phrase lists are the same.

**Acceptance Scenarios**:

1. **Given** an override THEME with transforms (any MG-153 transform: TRANSPOSE, DIATONIC, INVERT, RETROGRADE, AUGMENT,
   DIMINISH, FRAGMENT), **When** compiled, **Then** only that section plays the transformed material.
2. **Given** the varied section, **Then** its notes keep the theme's motif provenance (the base theme's name with the
   transforms, as phrase items do), so motif metrics still find the theme there.
3. **Given** an override THEME without transforms, **Then** the result is byte-identical to today's.
4. **Given** a transform that fails on the theme (for example a FRAGMENT range past its end), **Then** the compile
   refuses with the existing transform diagnostic, located at the override path.
5. **Given** the plan formatted and parsed again (MGL text and MGL JSON), **Then** the override transforms round-trip.

### User Story 2 - Candidate scores say what they are (Priority: P1)

A developer or an agent reading a melody candidate sees that its score is a model estimate, not a listening judgement,
and a test proves the score is the stated mix of expectancy, leap recovery and stable ending.

**Why this priority**: AC-2.

**Independent Test**: for hooks, phrase arcs, contrasts and revisions, every candidate carries the label "model
estimate, not listening"; the test recomputes expectancy (mean MG-225 line expectancy of notes 2..n), leap recovery (share of
leaps over 4 semitones followed by a step of at most 2 in the opposite direction) and the stable ending (last note on
scale degree 1, 3 or 5) from the candidate's pitches alone, and the stored parts and score equal them.

**Acceptance Scenarios**:

1. **Given** any candidate, **Then** its score basis reads exactly "model estimate, not listening".
2. **Given** any candidate, **Then** score = round4(0.5 x expectancy + 0.3 x leap recovery + 0.2 x stable ending).
3. **Given** the candidates of one request, **Then** their order equals the order by the independently recomputed
   score (ties by id), and for a planted revision theme with one unrecovered leap the stored leap recovery is below 1.
4. **Given** stored proposals and existing candidate fields, **Then** they are unchanged (the label is a new field;
   the proposal rationale text is not changed).

### Edge Cases

- A candidate without pitches keeps score 0 and still carries the label.
- In MGL JSON, `theme_transforms` without `theme` in the same override is refused with the existing override validation
  code family `mgl.sem.override` ("transforms need a THEME"); MGL text cannot express it.
- A transform that fails on the theme raises the same diagnostic code a failing phrase-item transform raises today,
  with the path `/tracks/<i>/overrides/<k>/theme_transforms/<j>`.
- Override transforms on a phrase reference apply to the whole phrase, as a phrase item's transforms do.
- An override with an ENGINE in the same block: the ENGINE still wins and the THEME (with its transforms) warns
  `mgl.compile.no_effect` (MG-1401 rule unchanged).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A section override THEME MUST accept the same transform list a phrase item accepts, applied only in that
  section, without a new theme or phrase entry.
- **FR-002**: Without override transforms, parsing, formatting, compiling and every stored plan MUST be unchanged.
- **FR-003**: Every melody candidate MUST carry a score basis label "model estimate, not listening".
- **FR-004**: A test MUST assert the score composition and the ranking effect of leap recovery (US2).
- **FR-005**: No metric value, registry row or stored proposal changes; offline; Qt-free core; no provider call.

### Key Entities

- **Override transforms**: the ordered transforms of a section override THEME.
- **Score basis**: a fixed label on a melody candidate.

## Success Criteria *(mandatory)*

- **SC-001**: The chorus of the planted plan plays the main theme +5 semitones and the verse is unchanged, with no new
  theme or phrase declared.
- **SC-002**: 100% of candidates of all four kinds carry the label and the stated score.

## Assumptions

- "Without fork" means no new THEME or PHRASE declaration and no copy of the theme's notes in the plan.
- About 3 h in total; split proposed per story.
