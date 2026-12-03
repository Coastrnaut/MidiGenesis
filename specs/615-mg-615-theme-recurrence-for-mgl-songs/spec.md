# Feature Specification: Theme recurrence for MGL songs

**Feature Branch**: `feat/mg-615-theme-recurrence` (spec dir `615-mg-615-theme-recurrence-for-mgl-songs`)

**Created**: 2026-12-02

**Status**: Draft

**Input**: User description: "MG-615 Theme recurrence for MGL songs: Register MGL THEMEs as project motifs and tag their notes so longform.theme_recurrence measures them; report unknown, not 0, when no notes are tagged (research EP-3). Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: A compiled corpus song with a chorus hook reports theme recurrence of at least 0.3; untagged imported MIDI reports unknown; fixture hashes kept or changed explicitly. Preserve existing functionality and approved Round 4 decisions."

**Evidence**: research lab `docs/lab/engineering-plan.md` EP-3 and `docs/lab/songs/TRIAL.md` finding 5: the theme recurrence
metric reads 0 (or is missing) for every MGL song because the MGL compiler neither records themes as project motifs nor
marks the notes a theme produced, while the metric sits in the default composite weights, so written hooks are
penalized instead of rewarded.

**Predecessor divergence**: the plan names MG-614 as a conservative predecessor. This feature touches disjoint files
(MGL compile tagging path and one analysis metric) and is built before MG-614 is recorded; no dependency on its output.

## Clarifications

### Session 2026-12-02

Answered autonomously with documented, reversible defaults (Round 5 agent rule); no owner blocker found.

- Q: Which motif is "the main theme" when a plan plays several themes? → A: The recorded motif heard in the most sections; ties go to the first recorded (track order). Single-motif compositions (song engine, calibration fixture) are unaffected.
- Q: What id does a compiled theme get? → A: The plain MGL theme or phrase name (names are unique across themes and phrases); provenance carries "mgl theme|phrase NAME" and the content identity.
- Q: Are motifs and note tags persisted with the project? → A: Yes, through the existing score fields (motif list and per-note motif tag) saved in project files and workspace revisions; MIDI files never carry them.
- Q: How is the acceptance demonstrated? → A: A unit test compiles the corpus pop song (seed 1) and analyzes it (expects >= 0.3), a test analyzes a composition read from MIDI (expects unknown and composite exclusion), and the corpus MIDI hash test runs unchanged.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A written hook counts as a recurring theme (Priority: P1)

A songwriter (human, in-app Claude/Qwen, or Claude Code over MCP/CLI) writes an MGL plan with a THEME (for example a
chorus HOOK) played by a track in several sections, compiles it and analyzes it. The analysis reports how many sections
carry the theme, so a hook that returns in every chorus scores higher than one heard once.

**Why this priority**: it is the defect the research measured; without it the composite score penalizes every MGL song.

**Independent Test**: compile the corpus song `pop_bright_window` (HOOK in 3 of 10 sections) and analyze it; theme
recurrence is known and at least 0.3.

**Acceptance Scenarios**:

1. **Given** the corpus pop song with a chorus hook, **When** it is compiled and analyzed, **Then** theme recurrence is
   known (not unknown) and at least 0.3, and the explanation names the theme and the section count.
2. **Given** a plan whose THEME track plays in 2 of 2 sections, **When** analyzed, **Then** theme recurrence is 1.0.
3. **Given** a plan whose track plays a PHRASE, **When** compiled, **Then** the phrase is recorded as a motif and its
   notes are attributed to it, so recurrence is measured the same way as a theme.

---

### User Story 2 - No tagged notes means "unknown", never 0 (Priority: P1)

A user imports a MIDI file (no motif information) or compiles a plan whose tracks use only engines. The analysis reports
theme recurrence as unknown with a reason, and the composite score excludes it instead of counting it as 0.

**Why this priority**: a false 0 silently lowers composite scores and misleads AI loops that optimize them.

**Independent Test**: analyze a composition built from imported MIDI and an engine-only MGL plan; the metric is unknown.

**Acceptance Scenarios**:

1. **Given** imported MIDI with no motifs, **When** analyzed, **Then** theme recurrence is unknown and excluded from the
   composite.
2. **Given** a composition that declares motifs but has no note tagged with any of them, **When** analyzed, **Then**
   theme recurrence is unknown with the reason "no notes tagged with a motif".

---

### User Story 3 - Existing results and fixtures stay trustworthy (Priority: P2)

Maintainers rely on fixed MIDI hashes for the corpus and on stable metric values for generated songs. MIDI output does
not change; any changed project/score hash is listed with its reason.

**Independent Test**: the corpus MIDI hash tests and the existing analysis tests pass unchanged; any changed hash is
recorded in the feature evidence.

**Acceptance Scenarios**:

1. **Given** the 9 corpus songs, **When** compiled, **Then** every recorded MIDI hash is unchanged.
2. **Given** a song from the song engine (one motif, tagged notes), **When** analyzed, **Then** theme recurrence is
   unchanged.

### Edge Cases

- A THEME declared but played by no track: not registered (it never sounds), so it cannot be the main theme.
- A theme played only in a muted cell: not registered unless another cell plays it.
- Several themes: the main theme is the one heard in the most sections (ties: first registered in track order).
- A theme whose notes are all rests: registered with no pitched entries; produces no tagged notes.
- Locked base notes merged from a previous version keep their own motif tag; patches may move or delete tagged notes
  and the metric then reflects the edited score.
- A THEME on a track that also has an ENGINE is ignored by the compiler today; it is not registered.
- Theme name colliding with an existing base motif id: the base composition's motifs are not copied by compile, so the
  compiled motif list is exactly the plan's played themes and phrases.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Compiling an MGL plan MUST record every THEME or PHRASE that at least one unmuted track cell tiles as a
  project motif, once, in order of first use (track order, then section order), with the theme name as its id.
- **FR-002**: Each recorded motif MUST carry its pitched notes as scale-degree offsets in the composition key and their
  durations in ticks, plus a provenance naming the MGL theme or phrase and its content identity.
- **FR-003**: Every note the compiler produces by tiling a theme or phrase MUST be tagged with that motif's id.
- **FR-004**: Notes produced by engines MUST stay untagged (no pattern discovery or inferred motifs).
- **FR-005**: Theme recurrence MUST report unknown, with a reason, when the composition has no motifs, no sections, or
  no note tagged with any recorded motif.
- **FR-006**: Otherwise theme recurrence MUST be the share of sections containing at least one note of the main theme,
  where the main theme is the recorded motif present in the most sections (ties broken by motif order); the explanation
  MUST name the main theme. A section contains a motif when at least one note tagged with that motif's id, on any
  track, has its onset inside the section's bar range: at or after the tick where the section's first bar starts and
  before the tick where the bar after its last bar starts (note length and release do not count).
- **FR-007**: MIDI output of compiled plans MUST NOT change (motif tags are not written to MIDI).
- **FR-008**: Any changed project, score or fixture hash MUST be listed with its reason in the feature evidence; MIDI
  hashes of the corpus MUST stay identical.
- **FR-009**: The metric catalogue definition of theme recurrence MUST describe the main-theme rule and the unknown case.

### Non-functional Requirements

- **NFR-001**: The change stays in the Qt-free core (MGL compiler and analysis); no Qt, no network.
- **NFR-002**: Compilation stays deterministic: same plan and seed give identical scores, motifs and tags.
- **NFR-003**: Bounded cost: compilation adds one motif record per played theme or phrase and one tag assignment per
  produced note (linear in themes plus notes, no search or pattern discovery); the theme recurrence computation is at
  most motifs x sections x notes comparisons. Objective check: the existing compiler, analysis and corpus tests (spec
  Clarifications) pass within their unchanged CTest timeouts; no wall-clock benchmark is claimed.

### Non-goals

- Detecting themes in engine output or imported MIDI (no pattern discovery).
- Realizing THEME DEVELOPMENT or VARIATION (still reported as unrealized).
- Changing the MGL grammar, the decompiler, the composite weights or other metrics.

### Key Entities

- **Project motif**: id (theme/phrase name), scale-degree offsets, durations, provenance; owned by the composition.
- **Motif tag on a note**: the id of the motif whose tiling produced the note; owned by the note, survives saving.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The corpus pop song (chorus hook) reports theme recurrence of at least 0.3 (expected 0.3: 3 of 10 sections).
- **SC-002**: Imported MIDI without motifs reports theme recurrence as unknown in 100% of cases.
- **SC-003**: All 9 corpus MIDI hashes are unchanged; every other changed fixture hash is listed with its reason.
- **SC-004**: All 4 corpus songs that play a theme or phrase report a known theme recurrence above 0.

## Assumptions

- Motif ids use the plain theme/phrase name (MGL names are unique across themes and phrases).
- Scale degrees are computed with the composition's start key; chromatic notes map to the degree below them. Rests are
  omitted from degrees/durations (durations are the sounding note lengths); the exact rhythm stays in the MGL source.
- Decompiling a compiled score now counts motif data as lossy (already the decompiler's behaviour for any score with
  motifs); this is accepted and covered by tests.
