# Feature Specification: MG-251 Arrangement template catalog

**Feature Branch**: `worktree-agent-aa44ac3a3bebcdf89` (spec directory `251-mg-251-arrangement-template-catalog`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-251 Arrangement template catalog: Add at least 100 meaningful form templates covering 1–20 minute songs and multiple meters. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: All compile, duration validated, no duplicate aliases. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: each answer is a documented, reversible default chosen by the implementing agent, not an owner
approval. No genuine blocker found.

- Q: How exactly is a template's duration computed and validated? → A: beats = total bars x numerator x 4 / denominator (quarter-note beats); minutes = beats / nominal tempo (quarter-note BPM). The declared window [min, max] is inclusive and must satisfy 1 <= min <= max <= 20 (a 0.5-minute tolerance above 20 is not allowed). The test cross-checks with the core time map (seconds at the end bar) within 1 ms plus 2 ppm of the duration (the time map stores tempo as integer microseconds per quarter; found during implementation, largest measured difference 0.9 ms).
- Q: Which preset and roles compose templates in the compile/compose test? → A: The historical `ambient` preset (Pad, Strings, Piano, Lead, Bass; low-cost engines) with seed 1, the template's metre and nominal tempo, the template id as the form. Role letters: D Drums, B Bass, K Piano, C Chords, P Pad, S Strings, A Arpeggio, G Guitar, L Lead, W Winds, R Brass, X Percussion.
- Q: Does the distance rule apply to pairs of historical templates? → A: No; historical templates are frozen (FR-009). Pairs among them are reported only; every pair involving a new template must reach 0.10.
- Q: In which namespace must names be unique? → A: The form-name namespace: all template ids, all aliases and the 8 historical names, each matching `[a-z0-9_]+`. Genre profile ids are a separate parameter and are not compared.
- Q: What resource bound applies to composing from templates? → A: Each compose under 20 s in a Debug build and at most 2048 bars per template; measured times are recorded in evidence.

## Baseline (before this feature)

Counted at the start of the feature (search of `src/`, `include/`, `docs/` for form/arrangement templates):
8 named form templates in the song engine (MG-060): progressive_trance, pop, edm_short, classical_aba,
ambient_arc, jazz_aaba, rock, cinematic. All are 4/4-agnostic section lists (label:bars) with energies derived
from section labels; none declares a metre, tempo, duration or per-section roles; there are no aliases.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Pick a documented arrangement template (Priority: P1)

A composer wants to choose a song form by name (or a familiar alias) and see, before generating, its metre,
nominal tempo, section sequence with bar counts, energy curve, which instrument roles play in each section, and
how long it lasts.

**Why this priority**: The catalog is the deliverable; acceptance requires at least 100 templates.

**Independent Test**: List templates; check counts, fields, metre and duration coverage.

**Acceptance Scenarios**:

1. **Given** the catalog, **When** listed, **Then** it holds the 8 historical templates unchanged plus at least 100 new templates (at least 108 in total).
2. **Given** any new template, **Then** it states id, name, family, aliases, metre, nominal tempo, a declared duration window in minutes, a description, a source note, and sections each with label, bars (1..2048), energy (0..1) and at least one role.
3. **Given** the new templates, **Then** their nominal durations cover 1 to 20 minutes with at least 5 templates in each band [1,3), [3,6), [6,10), [10,15), [15,20], and at least 8 different metres are used, with at least 20 templates not in 4/4.

### User Story 2 - Every template compiles with a validated duration (Priority: P1)

**Acceptance Scenarios**:

1. **Given** every template (new and historical), **When** compiled into song sections for its metre and nominal tempo, **Then** compilation succeeds, section starts are contiguous, the bar total equals the sum of section bars, and energies equal the declared curve.
2. **Given** every new template, **When** its duration is computed from bars, metre and nominal tempo, **Then** it lies inside the template's declared window, the window lies within 1..20 minutes, and an independent time-map computation agrees within 1 ms plus 2 ppm.
3. **Given** every new template, **When** a song is composed from it (fixed light preset, seed 1, template metre and nominal tempo) twice, **Then** both succeed with validation clean and identical bytes, and every note of a track lies in a section whose role list includes that track's role.

### User Story 3 - Unambiguous names and genuinely distinct forms (Priority: P1)

**Acceptance Scenarios**:

1. **Given** all template ids, aliases and historical template names, **Then** no name is used twice (no duplicate aliases, no alias equal to any id), every name is snake_case, and lookup by an alias returns the same template as lookup by its id.
2. **Given** the structural distance between two templates (mean of four components in [0,1]: normalised edit distance of section-type sequences, capped |log2| ratio of total beats, metre mismatch, and doubled mean absolute difference of energy curves sampled at 64 points of normalised time, capped at 1), **When** every pair among the new templates and the new-versus-historical pairs is compared, **Then** the distance is at least 0.10; the minimum and closest pairs are reported.

### User Story 4 - Errors and history (Priority: P1)

1. **Given** an unknown template id, **When** resolved, **Then** it fails with `gen.unknown_form` (unchanged code); a malformed template specification fails with `gen.bad_template`.
2. **Given** the historical 8 templates and existing presets, **Then** their sections, ids and behaviour are unchanged and frozen baselines/fixture hashes are unchanged.

### Edge Cases

- Long templates (up to 20 minutes, several hundred bars) must stay within 2048 bars.
- Odd metres (5/4, 7/4, 7/8, 9/8, 11/8, 13/8, 12/8, 6/8) must compile and compose.
- A role listed in a section but not present in the composing preset simply produces nothing there; a preset role absent from every section of a template produces an empty track (allowed).
- Humanization: the role-per-section property holds for note positions before humanization; timing offsets (at most the preset's maximum offset in ticks) may move a note start across a section boundary, so the test composes with humanization off.
- Tempo override: duration validation uses the nominal tempo; other tempi scale the duration and are not validated against the window.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The catalog MUST list the 8 historical templates first (unchanged sections; marked historical) and at least 100 new templates with the fields of US1/AC2.
- **FR-002**: New templates MUST cover durations 1..20 minutes (band minimum 5 each) and at least 8 metres (at least 20 non-4/4 templates).
- **FR-003**: Every template MUST compile into contiguous song sections with explicit energies; the song engine MUST accept a new template id or alias wherever a form name is accepted.
- **FR-004**: When a song is composed from a new template, a track MUST only sound in sections whose role list includes its role (in addition to the existing energy threshold); historical templates keep current behaviour.
- **FR-005**: Duration MUST be validated against each template's declared window with an independent time-map cross-check.
- **FR-006**: Names MUST be unique across ids, aliases and historical names; aliases resolve to their template.
- **FR-007**: Structural distance >= 0.10 for every pair involving a new template, with minimum and closest pairs reported.
- **FR-008**: Typed errors: `gen.unknown_form` for unknown names, `gen.bad_template` for malformed specifications (bad bars, energy, role letter, metre, tempo, empty).
- **FR-009**: Historical templates, presets, frozen baselines and fixture hashes MUST remain unchanged.
- **FR-010**: A user document MUST list every template (id, aliases, metre, tempo, duration, sections) and a test MUST check every id and alias appears; sources are existing register entries or "general practice convention".

### Key Entities

- **Arrangement template**: id, name, family, aliases, metre, nominal tempo, duration window, sections, description, source note, historical flag.
- **Template section**: label, type (label without trailing digits), bars, energy, role set.

## Success Criteria *(mandatory)*

- **SC-001**: >= 108 templates (8 historical + >= 100 new); duration bands each >= 5; >= 8 metres; >= 20 non-4/4.
- **SC-002**: 100% of templates compile; 100% of new templates have nominal duration inside their declared window within 1..20 minutes.
- **SC-003**: 0 duplicate names; alias lookup equals id lookup for 100% of aliases.
- **SC-004**: Minimum structural distance >= 0.10 for pairs involving a new template.
- **SC-005**: 100% of new templates compose deterministically and respect section role lists; full native Debug, Release and Qt-free suites pass.

## Assumptions

- Templates describe generic, widely taught form conventions (verse/chorus, AABA, rondo, sonata, build/drop, etc.); they are not taken from any specific song or recording and make no authenticity claim.
- Nominal tempo is in quarter-note beats per minute (the project's time map convention); durations scale inversely with tempo.
- No network access in this session; no new sources fetched.
- GUI exposure is out of scope (GUI code not touched).

## Non-Goals

- No new generation strategies; no metric changes; no metre changes within a template (one metre per template).
- No copied songs, lyrics, recordings or song-specific structures; no listening evaluation.
