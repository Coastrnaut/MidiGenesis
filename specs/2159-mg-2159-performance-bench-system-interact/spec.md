# Feature Specification: Declared style picks the analysis profile

**Feature Branch**: `feat/g-originality-perf`

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-2159 (CAP-0527, performance bench, actor system: interact). Ledger AC-1: "choose analysis profile declared
style: declared style picks profile without --weights. Test backlog.cap_0527.ac01_choose_analysis_profile_declared_sty
[fail: Default profile used unless --weights given.]"

## Clarifications

### Session 2026-12-20

- Q: Which profiles may a declaration name? → A: Only the catalogue profiles (the authored genre profiles, the preset profiles and the extra catalogue profiles such as industrial); a declaration never selects a range profile (`range-...`) or the calibrated `industrial-v2` profile, which belong to the CHART work (decision 325). Such a value is treated as having no profile (FR-001a).
- Q: Is the declared value matched exactly or loosely (case, spaces)? → A: Exactly, after trimming surrounding spaces; no case folding or synonyms (Edge Cases).
- Q: Which declaration wins when style and genre name different profiles? → A: The style (the more specific declaration); the genre is used only when the style is absent or has no profile (FR-001).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A song's declared style chooses its analysis profile (Priority: P1)

A person (or an agent) analyses a song written as an MGL plan that declares its style, for example `style funk`,
without naming a weight profile. Today the composite score uses the announced default profile unless the song carries a
generator preset, so the declared style is ignored. After this feature the declared style picks the matching analysis
profile, and the report says the profile came from the declared style and which declaration it was.

**Why this priority**: it is the whole capability; without it every MGL song is scored against the wrong genre profile
unless the person remembers the weights option.

**Independent Test**: analyse a planted song that declares a style with a known profile and no preset, without the
weights option; the composite names that profile and the source "declared_style".

**Acceptance Scenarios**:

1. **Given** a song that declares a style naming a known profile and records no preset, **When** it is analysed without
   the weights option, **Then** the composite uses that profile, its source is "declared_style" and a note names the
   declaration used.
2. **Given** the same song, **When** it is analysed with an explicit weights option, **Then** the explicit profile wins
   (source "explicit"), as today.
3. **Given** a song that records a generator preset with a profile and also declares a different style, **When** it is
   analysed without the weights option, **Then** the preset's profile is used (source "project"), as today.
4. **Given** a song that declares no style but declares a genre naming a known profile, **When** it is analysed without
   the weights option, **Then** the genre's profile is used with source "declared_style" and the note names the genre
   declaration.
5. **Given** a song whose declared style and genre name no known profile, **When** it is analysed, **Then** the default
   profile is used (source "default") and the note says the declared value has no profile.

### Edge Cases

- Declared style present but empty (or only spaces): treated as not declared.
- Declared value is compared after trimming surrounding spaces; one that differs only in letter case from a profile
  name is not matched (profile names are exact, as for the weights option); the note says it has no profile.
- Declared value naming a range profile (`range-...`) or `industrial-v2`: treated as having no profile (FR-001a).
- Declared style names a profile and the declared genre names another: the style wins (the more specific declaration).
- Songs not compiled from MGL (no declarations): behaviour is unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The shared composite profile rule MUST choose, in this order: the explicit weights option; else the
  profile of the song's recorded generator preset; else the profile named by the song's declared style; else the profile
  named by the song's declared genre; else the announced default profile.
- **FR-001a**: A declaration MAY name only a catalogue profile (authored genre, preset or extra catalogue profile); a
  range profile (`range-...`) or the calibrated `industrial-v2` profile is never selected from a declaration.
- **FR-002**: A profile chosen from a declaration MUST be reported with source `declared_style`, and the report's
  profile note MUST name which declaration (style or genre) and its value. When the style has no profile and the
  genre is used, the note MUST also name the unmatched style.
- **FR-003**: When a declaration is present but names no known profile, the default profile MUST be used with source
  `default`, and the note MUST say that the declared value has no profile.
- **FR-004**: Every surface that uses the shared rule (`midigenesis analyze`, `studio analyze --composite`, the studio
  best-of-n song ranking) MUST get the same choice; no surface keeps a private rule.
- **FR-005**: The composite remains a report only: the profile choice never becomes an optimisation target, and no
  CHART-read metric or CHART profile changes (owner decision 325).
- **FR-006**: The rule stays in the Qt-free core.

### Key Entities

- **Composite profile choice**: the chosen profile name, its source (`explicit`, `project`, `declared_style`,
  `default`) and a note.
- **Declarations**: the style and genre an MGL plan states, kept with the compiled song.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For a planted song declaring a style with a known profile, 100% of analyses without the weights option
  report that profile with source `declared_style` (the AC-1 test passes; it fails when the default is used).
- **SC-002**: For songs with an explicit weights option or a preset with a profile, the chosen profile and source are
  unchanged from before (0 differences on the planted cases).
- **SC-003**: Every declared value without a profile produces a note; 0 silent fallbacks.

## Assumptions

- "Declared style" means the style an MGL plan states (kept with the compiled song since MG-1959); the declared genre
  (MG-1396) is the fallback declaration.
- A preset recorded by a generator is a stronger statement of the profile than a declaration, so the existing project
  rule keeps its place.
- Tests use planted synthetic songs only; no dataset, chart or real artist or song name.
