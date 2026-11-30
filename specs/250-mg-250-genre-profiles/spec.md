# Feature Specification: MG-250 Genre profiles

**Feature Branch**: `worktree-agent-aa44ac3a3bebcdf89` (spec directory `250-mg-250-genre-profiles`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-250 Genre profiles: Add at least 40 meaningful additional profiles including electronic, acoustic, jazz, classical, ambient and experimental styles. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: 50 total profiles with distinct documented form, groove, harmony, roles and tests; no artist cloning. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: each answer is a documented, reversible default chosen by the implementing agent, not an owner
approval. No genuine blocker found.

- Q: Does the historical preset list grow, or is there a separate catalog? → A: The historical list stays exactly the 10 MG-060 presets (it feeds the frozen round-1 baseline and fixture hashes); a new profile catalog lists the 10 historical presets first (same ids and parameters) followed by the new profiles, and lookup by id used by the song engine, CLI and AI plan validation resolves both.
- Q: How exactly are the 12 descriptor fields derived? → A: family; metre "n/d"; tempo band = floor(default BPM / 20); groove = template name plus amount rounded to the nearest 0.25; grammar name; key mode (scale name); harmonic rhythm (bars per chord); form signature = "section count x total bars"; role set (sorted role names); drum engine (or "none"); bass engine (or "none"); melodic engine (the Lead role's engine, else the first non-drum, non-bass role's engine). Hamming >= 4 of 12 required for every pair.
- Q: Two frozen historical presets (`classical`, `piano_solo`) differ in only 3 descriptor fields; must every pair reach 4? → A: No: historical presets cannot change (FR-007), so the rule applies to every pair involving a new profile; historical-only pairs are reported and the exception is pinned exactly in the test. Without `piano_solo` the remaining 51 profiles are pairwise distinct (found during implementation; reversible default).
- Q: What bounds must a generated profile song respect? → A: validation clean; bars equal to the form total and at most 2048; pitches 0..127, velocities 1..127; tempo and metre equal to the profile; each single compose under 20 s in a Debug build (measured times recorded in evidence, not invented).
- Q: Which families exist and how are historical presets classified? → A: Families electronic, acoustic, jazz, classical, ambient, experimental, popular. Historical: progressive_trance, techno, synthwave electronic; ambient ambient; classical, cinematic, piano_solo classical; jazz jazz; progressive_rock popular; experimental experimental. The per-family minimum of 4 applies to new profiles only.
- Q: Which sources back the conventions, given no network in this session? → A: Only entries already in the research register (e.g. S017 classical form, S020 groove/syncopation, S021 traditional timelines, S001 species counterpoint, S048 chorale harmonisation, S049 jazz tune forms, S052 stochastic composition, S058/S059 process music, S054 cellular automata in electronic music); everything else is labelled "general practice convention". Extending `informs` lists in sources.json is left to the lead (the Markdown register has no generator in this branch and must not be hand-edited).

## Baseline (before this feature)

Counted in the repository at the start of the feature (search of `src/`, `include/`, `docs/` for genre presets,
style profiles and form templates):

- 10 genre presets in the song engine (MG-060): progressive_trance, techno, ambient, synthwave, classical, cinematic,
  jazz, progressive_rock, piano_solo, experimental.
- No other genre or style profile registry exists (metric "style" families in analysis are descriptors, not profiles).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Choose from a broad set of documented genre profiles (Priority: P1)

A composer wants to start a song from a genre profile that matches the style they have in mind - electronic, acoustic,
jazz, classical, ambient, experimental or popular - and to see, before generating, what the profile will do: its
tempo range, metre, typical form, rhythmic feel, harmonic tendency and which instrument roles it uses.

**Why this priority**: The acceptance names 50 profiles; without the catalog nothing else in this feature exists.

**Independent Test**: List all profiles; each shows the documented parameters; the count is 50 or more with at least
40 added; every required family is present.

**Acceptance Scenarios**:

1. **Given** the profile catalog, **When** it is listed, **Then** it holds the 10 historical presets unchanged plus at least 40 new profiles, at least 50 in total.
2. **Given** any profile, **When** its documentation is read, **Then** it states tempo range (min <= default <= max, all within 40..200 BPM), metre, typical form (named sections with bar counts), rhythmic feel (groove template and amount), harmonic tendency (grammar, key/mode, harmonic rhythm), and instrument roles with their engines.
3. **Given** the families electronic, acoustic, jazz, classical, ambient and experimental, **When** new profiles are counted per family, **Then** each family has at least 4 new profiles.

### User Story 2 - Every profile generates deterministically within bounds (Priority: P1)

The composer wants every profile to actually produce a valid song, the same song again for the same seed, in the
profile's own metre and tempo, without failing or exceeding resource bounds.

**Why this priority**: A profile that cannot generate is not meaningful; determinism is a constitution requirement.

**Independent Test**: Compose every new profile with two seeds; compose one seed twice; compare.

**Acceptance Scenarios**:

1. **Given** each new profile and seeds 1 and 2, **When** a song is composed with the profile's default tempo, metre and form, **Then** composition succeeds, validation reports no errors, the bar count equals the form's bar total, the metre and tempo equal the profile's, every documented role yields a track, and every pitch and velocity is within MIDI bounds.
2. **Given** the same profile and seed composed twice, **When** the results are compared, **Then** the canonical MIDI bytes are identical.
3. **Given** seeds 1 and 2, **When** compared, **Then** the songs differ (the seed is used).

### User Story 3 - Profiles are genuinely distinct (Priority: P1)

The composer wants each profile to be a real alternative, not a renamed copy of another.

**Independent Test**: A mechanical distinctness check over all pairs of profiles.

**Acceptance Scenarios**:

1. **Given** the descriptor of each profile (12 categorical fields: family, metre, tempo band, groove, grammar, key mode, harmonic rhythm, form signature, role set, drum engine, bass engine, melodic engine), **When** every pair involving at least one new profile is compared, **Then** they differ in at least 4 of the 12 fields (Hamming distance >= 4); the closest pairs are reported. Pairs of two frozen historical presets are reported and may not be altered; the single such pair below 4 (`classical`~`piano_solo`, 3) is a documented exception, leaving 51 pairwise-distinct profiles (>= 50).
2. **Given** profile ids, names and their documentation, **Then** no two profiles share an id or a display name.

### User Story 4 - Honest, rights-safe descriptions and preserved history (Priority: P1)

**Acceptance Scenarios**:

1. **Given** every profile's name and documentation, **Then** no artist, band, composer, song or recording is named, and the text claims no stylistic authenticity or listening outcome; a test rejects a list of forbidden phrasings ("in the style of", "sounds like", "authentic", "artist").
2. **Given** the historical presets and the frozen round-1 baseline, **Then** the 10 historical presets keep their ids and parameters and existing fixture hashes and baseline fingerprints stay unchanged (historical presets list stays 10 entries).
3. **Given** an unknown profile id, **When** it is requested, **Then** the request fails with the typed error `song.unknown_preset` (unchanged behaviour).

### Edge Cases

- Profiles in non-4/4 metres (2/4, 3/4, 6/8, 9/8, 12/8, 7/8): the form and engines must still produce valid bars.
- A profile whose form has a section shorter than its harmonic rhythm: the song engine falls back to one bar per chord (existing behaviour).
- A requested tempo outside the profile's range is allowed with a note (existing behaviour); outside 40..200 BPM fails.
- Role-subset requests on a new profile behave as for historical presets (missing role needs a strategy override).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The catalog MUST expose all profiles (historical first, in their original order, then new ones) with id, name, family, description, metre, tempo range and default, default key and mode, form, harmonic grammar, harmonic rhythm (bars per chord), groove and amount, humanization, roles (role, engine, instrument, energy threshold), rhythmic-feel text and harmonic-tendency text, and a source note.
- **FR-002**: At least 40 new profiles MUST be added (at least 50 in total), with at least 4 new profiles in each of the families electronic, acoustic, jazz, classical, ambient and experimental.
- **FR-003**: Every new profile MUST be composable by the existing song engine by id (the same entry point as historical presets), in its documented metre, with existing engines only (no new generation strategies; the strategy catalog count is unchanged).
- **FR-004**: Composition of each new profile MUST be deterministic per seed and bounded (validation clean, MIDI-range pitches and velocities, bar total equal to the form, tempo and metre equal to the profile, at most 2048 bars, each compose finishing under 20 s in a Debug build).
- **FR-005**: A distinctness check MUST compute the 12-field descriptor and require Hamming distance >= 4 for every pair involving a new profile, reporting the minimum and the closest pairs; historical-only pairs are reported and the exception set is pinned exactly (`classical`~`piano_solo` at 3).
- **FR-006**: Descriptions MUST use generic stylistic conventions only: no artist or work names, no imitation claims, no authenticity or listening claims; a test enforces a forbidden-phrase list.
- **FR-007**: The 10 historical presets MUST remain unchanged in content and order in the historical list; frozen baseline fingerprints and fixture hashes MUST remain unchanged.
- **FR-008**: A user-facing document MUST list every profile with its documented parameters; a test MUST check that each profile id appears in it.
- **FR-009**: Sources informing the conventions MUST be cited from the research register (existing entries) and parameters not backed by a cited source MUST be labelled "general practice convention".

### Key Entities

- **Genre profile**: a historical or new composable preset plus family, metre, rhythmic-feel and harmonic-tendency documentation and a source note.
- **Profile descriptor**: 12 categorical fields used only for the distinctness check.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: At least 50 profiles listed (10 historical + at least 40 new); each of the six required families has at least 4 new profiles.
- **SC-002**: 100% of new profiles compose successfully for two seeds, with identical output for a repeated seed and different output across seeds.
- **SC-003**: Minimum pairwise descriptor Hamming distance >= 4 for every pair involving a new profile; at least 50 profiles are pairwise distinct under the rule.
- **SC-004**: 0 forbidden phrases or artist/work references in profile text; 0 changes to historical presets, frozen baseline fingerprints or fixture hashes.
- **SC-005**: Full native Debug, Release and Qt-free core test suites pass.

## Assumptions

- "Profile" reuses the existing preset concept of the song engine; the documented parameters are the preset fields plus family, metre, feel and harmony text.
- Profile parameters reflect widely taught general practice; they are starting points, not definitions of a genre, and no claim of stylistic authenticity is made.
- The studio genre drop-down (GUI) is out of scope for this feature (GUI code not touched); profiles are reachable through the song engine, CLI preset option and AI plan validation that already look profiles up by id.
- No network access; no new sources fetched in this session.

## Non-Goals

- No new generation strategies, no metric changes, no learned style models, no listening evaluation.
- No imitation of any artist, composer, band, song or recording; no copied melodies, lyrics or recordings.
- Not a claim that a profile is representative of, or authentic to, a real-world genre.
